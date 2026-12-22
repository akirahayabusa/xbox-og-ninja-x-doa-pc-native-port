// The Xbox Communicator, the voice headset of Xbox Live (docs/10 of the DOA port). The game's voice library (XVOICE,
// in its own code) asks XPP which ports have a microphone and a headphone, reading the two device types' "connected"
// bits, and opens each with XVoiceCreateMediaObjectEx: an XMediaObject the library hands packets of PCM to, completed
// through its callback. The port's USB is HLE, so those bits were never set and the game saw no headset.
//
// Here: the bits of player 1's port set when the PC has a microphone (devices_ready), and the two media objects made
// of the PC's default communications microphone (WASAPI, converted by Windows to the game's format) and an XAudio2
// voice on the default speakers. One Xbox-context thread moves the audio and completes the packets as the hardware
// would: a microphone packet when it is full, a headphone packet when it has played.
#include "input/voice.h"

#include "build_profile.h"
#include "common.h"
#include "kernel/kexports.h"
#include "xthread.h"

#include <windows.h>
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <xaudio2.h>

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <deque>
#include <mutex>
#include <string>
#include <vector>

namespace {

constexpr long S_OK_ = 0, E_FAIL_ = (long)0x80004005, E_INVALIDARG_ = (long)0x80070057;
constexpr uint32_t PACKET_PENDING = 0x8000000A, PACKET_FLUSHED = 0x80004004; // XMEDIAPACKET_STATUS_* (as dsound.cpp)
constexpr uint32_t XMO_ACCEPT_INPUT = 1, XMO_ACCEPT_OUTPUT = 2;                // XMO_STATUSF_*

struct MediaPacket { // XMEDIAPACKET
    void *pvBuffer;
    uint32_t dwMaxSize;
    uint32_t *pdwCompletedSize;
    uint32_t *pdwStatus;
    void *hCompletionEventOrContext;
    int64_t *prtTimestamp;
};
struct MediaInfo { // XMEDIAINFO
    uint32_t dwFlags, dwInputSize, dwOutputSize, dwMaxLookahead;
};
using Callback = void(__stdcall *)(void *stream_context, void *packet_context, uint32_t status);

struct Object;
struct Vtbl { // XMediaObject: stdcall, `this` first
    uint32_t(__stdcall *AddRef)(Object *);
    uint32_t(__stdcall *Release)(Object *);
    long(__stdcall *GetInfo)(Object *, MediaInfo *);
    long(__stdcall *GetStatus)(Object *, uint32_t *);
    long(__stdcall *Process)(Object *, const MediaPacket *in, const MediaPacket *out);
    long(__stdcall *Discontinuity)(Object *);
    long(__stdcall *Flush)(Object *);
};

// The object as the game sees it: its vtable first; the callback and its context at +0x10 and +0x14, where XPP's
// own object keeps them (its XVoiceCreateMediaObjectEx writes them there)
struct Object {
    const Vtbl *vtbl;
    std::atomic<uint32_t> refs;
    bool mic;            // the microphone (the game takes packets out), else the headphone (it puts packets in)
    uint32_t port;
    Callback callback;   // +0x10
    void *context;       // +0x14
    uint32_t block;      // bytes of one sample frame (16-bit mono: 2)
    std::deque<MediaPacket> queue; // waiting: the microphone's to fill, the headphone's to play (under g_lock)
    std::deque<MediaPacket> playing; // the headphone's handed to XAudio2, in order
    IXAudio2SourceVoice *out = nullptr;
    bool opened = false; // its PC device opened by the worker (COM there, not on the game's thread)
};
static_assert(offsetof(Object, callback) == 0x10 && offsetof(Object, context) == 0x14, "XPP's layout");

std::mutex g_lock;
std::vector<Object *> g_objects;
WAVEFORMATEX g_fmt = {};  // the game's format (both objects use the one it gives), set at the first create
bool g_have_mic = false;  // a capture endpoint opened (devices_ready)
HANDLE g_ready = nullptr; // the worker's first check done
std::atomic<bool> g_worker{false};

struct Completion {
    const Object *o; // whose (take_over); not looked into once g_lock is left
    Callback callback;
    void *context;
    MediaPacket p;
    uint32_t status;
};
std::deque<Completion> g_done; // the worker's, not yet told (under g_lock)

template <class List> void complete(Object *o, const MediaPacket &p, uint32_t size, uint32_t status, List &out)
{
    if (p.pdwCompletedSize) *p.pdwCompletedSize = size;
    if (p.pdwStatus) *p.pdwStatus = status;
    out.push_back({o, o->callback, o->context, p, status});
}

// Under g_lock: what the worker has not told yet of an object that is flushed or released. The console's are all told when
// those calls return; told later, the callback would find its context gone
void take_over(const Object *o, std::vector<Completion> &out)
{
    for (auto it = g_done.begin(); it != g_done.end();)
        if (it->o == o) out.push_back(*it), it = g_done.erase(it);
        else ++it;
}

// Outside g_lock: the callback may hand the next packet straight back (Process)
void tell(const Completion &c)
{
    if (c.callback) {
        DeviceInterrupt in(2); // the Xbox calls these from its USB DPC
        c.callback(c.context, c.p.hCompletionEventOrContext, c.status);
    } else if (c.p.hCompletionEventOrContext) {
        ksync_set_event((HANDLE)c.p.hCompletionEventOrContext);
    }
}

void tell_done() // the worker's
{
    for (;;) {
        Completion c;
        {
            std::lock_guard<std::mutex> l(g_lock);
            if (g_done.empty()) return;
            c = g_done.front();
            g_done.pop_front();
        }
        tell(c);
    }
}

// ---- XMediaObject ----

uint32_t __stdcall obj_add_ref(Object *o) { return ++o->refs; }

uint32_t __stdcall obj_release(Object *o)
{
    uint32_t n = --o->refs;
    if (n) return n;
    std::vector<Completion> done;
    {
        std::lock_guard<std::mutex> l(g_lock);
        take_over(o, done);
        g_objects.erase(std::remove(g_objects.begin(), g_objects.end(), o), g_objects.end());
        if (o->out) o->out->DestroyVoice();
    }
    for (const Completion &c : done) tell(c);
    logf("[voice] %s on port %u released", o->mic ? "microphone" : "headphone", o->port);
    delete o; // the library flushes first: nothing of it is queued
    return 0;
}

long __stdcall obj_get_info(Object *o, MediaInfo *info)
{
    if (!info) return E_INVALIDARG_;
    info->dwFlags = 0;
    info->dwInputSize = info->dwOutputSize = o->block;
    info->dwMaxLookahead = 0;
    return S_OK_;
}

long __stdcall obj_get_status(Object *o, uint32_t *status)
{
    if (status) *status = o->mic ? XMO_ACCEPT_OUTPUT : XMO_ACCEPT_INPUT;
    return S_OK_;
}

long __stdcall obj_process(Object *o, const MediaPacket *in, const MediaPacket *out)
{
    const MediaPacket *p = o->mic ? out : in;
    if (!p || !p->pvBuffer || !p->dwMaxSize) return E_INVALIDARG_;
    if (p->pdwStatus) *p->pdwStatus = PACKET_PENDING;
    if (p->pdwCompletedSize) *p->pdwCompletedSize = 0;
    std::lock_guard<std::mutex> l(g_lock);
    o->queue.push_back(*p);
    return S_OK_;
}

long __stdcall obj_discontinuity(Object *) { return S_OK_; }

long __stdcall obj_flush(Object *o)
{
    std::vector<Completion> done;
    {
        std::lock_guard<std::mutex> l(g_lock);
        take_over(o, done);
        if (o->out) o->out->FlushSourceBuffers();
        for (const MediaPacket &p : o->playing) complete(o, p, 0, PACKET_FLUSHED, done);
        for (const MediaPacket &p : o->queue) complete(o, p, 0, PACKET_FLUSHED, done);
        o->playing.clear();
        o->queue.clear();
    }
    for (const Completion &c : done) tell(c);
    return S_OK_;
}

const Vtbl kVtbl = {obj_add_ref, obj_release, obj_get_info, obj_get_status, obj_process, obj_discontinuity, obj_flush};

// ---- the PC's audio, on the worker ----

IAudioClient *g_capture_client = nullptr;
IAudioCaptureClient *g_capture = nullptr;
IXAudio2 *g_xa = nullptr;
IXAudio2MasteringVoice *g_master = nullptr;

// The endpoint chosen in the launcher (the settings file's voice_microphone / voice_speaker, an ID) while it is there; else
// Windows' default communications endpoint for that direction
IMMDevice *endpoint(EDataFlow flow, const std::wstring &chosen)
{
    IMMDeviceEnumerator *e = nullptr;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&e)))) return nullptr;
    IMMDevice *d = nullptr;
    DWORD state = 0;
    if (!chosen.empty() && (FAILED(e->GetDevice(chosen.c_str(), &d)) || FAILED(d->GetState(&state)) || state != DEVICE_STATE_ACTIVE)) {
        if (d) d->Release();
        d = nullptr;
        logf("[voice] the chosen %s is not there: Windows' default instead", flow == eCapture ? "microphone" : "speaker");
    }
    if (!d && FAILED(e->GetDefaultAudioEndpoint(flow, eCommunications, &d))) d = nullptr;
    e->Release();
    return d;
}

IMMDevice *capture_endpoint() { return endpoint(eCapture, g_cfg.voice_microphone); }

// The chosen speakers as XAudio2 2.9 names a device: the endpoint's interface path. Empty: the default.
std::wstring speaker_path()
{
    std::wstring path;
    if (g_cfg.voice_speaker.empty()) return path;
    if (IMMDevice *d = endpoint(eRender, g_cfg.voice_speaker)) {
        LPWSTR id = nullptr;
        if (SUCCEEDED(d->GetId(&id)) && id) {
            path = std::wstring(L"\\\\?\\SWD#MMDEVAPI#") + id + L"#{e6327cad-dcec-4949-ae8a-991e976a79d2}";
            CoTaskMemFree(id);
        }
        d->Release();
    }
    return path;
}

// The microphone converted by Windows to the game's format (shared mode, AUTOCONVERTPCM): opened with the first
// microphone object, kept for the run
bool open_capture()
{
    if (g_capture) return true;
    IMMDevice *d = capture_endpoint();
    if (!d) return false;
    HRESULT hr = d->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void **)&g_capture_client);
    d->Release();
    if (SUCCEEDED(hr))
        hr = g_capture_client->Initialize(AUDCLNT_SHAREMODE_SHARED,
                                          AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY,
                                          2000000 /* 200 ms */, 0, &g_fmt, nullptr);
    if (SUCCEEDED(hr)) hr = g_capture_client->GetService(IID_PPV_ARGS(&g_capture));
    if (SUCCEEDED(hr)) hr = g_capture_client->Start();
    if (FAILED(hr)) {
        logf("[voice] the microphone did not open (0x%08lx): the communicator stays silent", (unsigned long)hr);
        if (g_capture) g_capture->Release();
        if (g_capture_client) g_capture_client->Release();
        g_capture = nullptr;
        g_capture_client = nullptr;
        return false;
    }
    logf("[voice] microphone open: %u Hz, %u-bit, %u channel(s)", g_fmt.nSamplesPerSec, g_fmt.wBitsPerSample, g_fmt.nChannels);
    return true;
}

bool open_render(Object *o)
{
    if (!g_xa) {
        const std::wstring path = speaker_path();
        bool ok = SUCCEEDED(XAudio2Create(&g_xa, 0, XAUDIO2_DEFAULT_PROCESSOR));
        if (ok && !path.empty() && FAILED(g_xa->CreateMasteringVoice(&g_master, XAUDIO2_DEFAULT_CHANNELS, XAUDIO2_DEFAULT_SAMPLERATE, 0,
                                                                      path.c_str(), nullptr, AudioCategory_Communications))) {
            logf("[voice] the chosen speakers did not open: the default instead");
            g_master = nullptr;
        }
        if (ok && !g_master)
            ok = SUCCEEDED(g_xa->CreateMasteringVoice(&g_master, XAUDIO2_DEFAULT_CHANNELS, XAUDIO2_DEFAULT_SAMPLERATE, 0, nullptr,
                                                      nullptr, AudioCategory_Communications));
        if (!ok) {
            logf("[voice] no speakers for the headphone (XAudio2)");
            if (g_xa) g_xa->Release();
            g_xa = nullptr;
            return false;
        }
        logf("[voice] headphone on %s", path.empty() ? "the default speakers" : "the chosen speakers");
    }
    if (FAILED(g_xa->CreateSourceVoice(&o->out, &g_fmt))) return false;
    o->out->Start();
    return true;
}

std::vector<uint8_t> g_heard; // captured bytes not yet in a packet (at most 200 ms kept: no packet waiting, no build-up)
bool g_capture_failed = false;
uint32_t g_mic_packets = 0, g_phone_packets = 0; // completed (the worker's log every 30 s while they move)
int g_mic_peak = 0, g_phone_peak = 0;              // the loudest sample since the last log (no audio is logged)

int peak(const void *pcm, uint32_t bytes)
{
    int m = 0;
    for (uint32_t i = 0; i + 1 < bytes; i += 2) m = std::max(m, std::abs((int)*(const int16_t *)((const uint8_t *)pcm + i)));
    return m;
}
uint64_t g_silence_ms = 0; // the microphone that did not open: silence by the clock from here

void move_audio()
{
    {
        std::lock_guard<std::mutex> l(g_lock);
        for (Object *o : g_objects) {
            if (o->opened) continue;
            o->opened = true;
            if (o->mic) g_capture_failed = !open_capture();
            else open_render(o); // none: its packets complete at once (move_audio)
        }
    }
    if (g_capture_failed && g_fmt.nAvgBytesPerSec) {
        const uint64_t now = GetTickCount64();
        if (!g_silence_ms) g_silence_ms = now;
        g_heard.resize(g_heard.size() + (size_t)((now - g_silence_ms) * g_fmt.nAvgBytesPerSec / 1000) / 2 * 2, 0);
        g_silence_ms = now;
    }
    if (g_capture) {
        UINT32 n = 0;
        HRESULT hr;
        while (SUCCEEDED(hr = g_capture->GetNextPacketSize(&n)) && n) {
            BYTE *data = nullptr;
            UINT32 frames = 0;
            DWORD flags = 0;
            if (FAILED(g_capture->GetBuffer(&data, &frames, &flags, nullptr, nullptr))) break;
            size_t bytes = (size_t)frames * g_fmt.nBlockAlign, at = g_heard.size();
            g_heard.resize(at + bytes);
            if (flags & AUDCLNT_BUFFERFLAGS_SILENT) memset(&g_heard[at], 0, bytes);
            else memcpy(&g_heard[at], data, bytes);
            g_capture->ReleaseBuffer(frames);
        }
        if (FAILED(hr)) { // unplugged, or its format changed: silence from here, or the game's packets would never be full
            logf("[voice] the microphone is gone (0x%08lx): the communicator stays silent", (unsigned long)hr);
            g_capture->Release();
            g_capture_client->Release();
            g_capture = nullptr;
            g_capture_client = nullptr;
            g_capture_failed = true;
        }
        const size_t keep = g_fmt.nAvgBytesPerSec / 5;
        if (g_heard.size() > keep) g_heard.erase(g_heard.begin(), g_heard.end() - keep);
    }
    std::lock_guard<std::mutex> l(g_lock);
    for (Object *o : g_objects) {
        if (o->mic) {
            while (!o->queue.empty() && g_heard.size() >= o->queue.front().dwMaxSize) {
                MediaPacket p = o->queue.front();
                o->queue.pop_front();
                memcpy(p.pvBuffer, g_heard.data(), p.dwMaxSize);
                g_heard.erase(g_heard.begin(), g_heard.begin() + p.dwMaxSize);
                complete(o, p, p.dwMaxSize, 0, g_done);
                g_mic_packets++;
                g_mic_peak = std::max(g_mic_peak, peak(p.pvBuffer, p.dwMaxSize));
            }
            continue;
        }
        if (!o->out) { // no speakers: played at once, as a headphone that is not there
            for (const MediaPacket &p : o->queue) complete(o, p, p.dwMaxSize, 0, g_done);
            o->queue.clear();
            continue;
        }
        while (!o->queue.empty()) { // XAudio2 reads the game's packet memory until the packet completes
            MediaPacket p = o->queue.front();
            o->queue.pop_front();
            g_phone_peak = std::max(g_phone_peak, peak(p.pvBuffer, p.dwMaxSize));
            XAUDIO2_BUFFER b = {};
            b.AudioBytes = p.dwMaxSize;
            b.pAudioData = (const BYTE *)p.pvBuffer;
            if (FAILED(o->out->SubmitSourceBuffer(&b))) {
                complete(o, p, 0, 0x80004005, g_done);
                continue;
            }
            o->playing.push_back(p);
        }
        XAUDIO2_VOICE_STATE st;
        o->out->GetState(&st, XAUDIO2_VOICE_NOSAMPLESPLAYED);
        while (o->playing.size() > st.BuffersQueued) { // played: completed in order
            complete(o, o->playing.front(), o->playing.front().dwMaxSize, 0, g_done);
            o->playing.pop_front();
            g_phone_packets++;
        }
    }
}

void __stdcall worker(void *)
{
    device_interrupt_thread();
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (IMMDevice *d = capture_endpoint()) {
        g_have_mic = true;
        d->Release();
    }
    SetEvent(g_ready);
    uint64_t next_log = GetTickCount64() + 30000;
    uint32_t logged_mic = 0, logged_phone = 0;
    for (;;) {
        Sleep(5);
        move_audio();
        tell_done();
        if (GetTickCount64() >= next_log) {
            next_log += 30000;
            if (g_mic_packets != logged_mic || g_phone_packets != logged_phone)
                logf("[voice] packets: %u from the microphone (peak %d), %u played on the headphone (peak %d)", g_mic_packets,
                     g_mic_peak, g_phone_packets, g_phone_peak);
            g_mic_peak = g_phone_peak = 0;
            logged_mic = g_mic_packets, logged_phone = g_phone_packets;
        }
    }
}

} // namespace

namespace voice {

void devices_ready()
{
    const BuildProfile *p = g_cfg.profile;
    if (!p || !p->voice) return;
    if (!g_cfg.voice) {
        logf("[voice] off (voice = 0): no communicator");
        return;
    }
    if (!g_worker.exchange(true)) {
        g_ready = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        kthread_create(nullptr, nullptr, 0, 0, (uint32_t)(uintptr_t)&worker, 0, 0, false, "voice");
        WaitForSingleObject(g_ready, 2000);
    }
    if (!g_have_mic) {
        logf("[voice] no microphone on this PC: no communicator");
        return;
    }
    // XPP's device types: {connected, changed, previously connected} port bits; player 1's port (0) has one
    for (uint32_t t : {p->voice->microphone, p->voice->headphone}) *(volatile uint32_t *)(uintptr_t)t |= 1;
    logf("[voice] a communicator on port 0 (the PC's microphone and speakers)");
}

} // namespace voice

long __stdcall XVoiceCreateMediaObjectEx(void *device_type, uint32_t port, uint32_t max_attached, const void *wave_format,
                                         void *callback, void *context, void **media_object)
{
    const BuildProfile *p = g_cfg.profile;
    const uint32_t t = (uint32_t)(uintptr_t)device_type;
    const bool mic = p && p->voice && t == p->voice->microphone, phone = p && p->voice && t == p->voice->headphone;
    const WAVEFORMATEX *f = (const WAVEFORMATEX *)wave_format;
    if (f)
        logf("[voice] create %s, port %u, %u packets, format tag %u %u Hz %u-bit %u ch", mic ? "microphone" : phone ? "headphone" : "?",
             port, max_attached, f->wFormatTag, f->nSamplesPerSec, f->wBitsPerSample, f->nChannels);
    if (!media_object || (!mic && !phone) || !f || f->wFormatTag != WAVE_FORMAT_PCM || f->wBitsPerSample != 16 || f->nChannels != 1 ||
        port != 0 || !g_have_mic) {
        if (media_object) *media_object = nullptr;
        return E_FAIL_;
    }
    std::lock_guard<std::mutex> l(g_lock);
    if (!g_fmt.nSamplesPerSec) {
        g_fmt = {WAVE_FORMAT_PCM, 1, f->nSamplesPerSec, f->nSamplesPerSec * 2, 2, 16, 0};
    } else if (g_fmt.nSamplesPerSec != f->nSamplesPerSec) {
        return E_FAIL_; // one format for both
    }
    Object *o = new Object{&kVtbl, {1}, mic, port, (Callback)callback, context, 2};
    g_objects.push_back(o); // its device opens on the worker
    *media_object = o;
    return S_OK_;
}
