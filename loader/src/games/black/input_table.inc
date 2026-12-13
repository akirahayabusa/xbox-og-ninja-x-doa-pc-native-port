// BLACK's HLE entries for input (games/black/hle_tables.cpp: H(address, replacement, parameter sources, returns a value),
// HN with a library name of its own, NATIVE = the library's own code). tools/gen_ngb_hle.py and gen_aux_tables.py
// read these rows: the replacements and their parameters for the other programs.
// BLACK NTSC-U (addresses from black-pc's notes/functions.csv).
    H(0x0027dd24, XInitDevices, "s s", false),
    H(0x0027dd29, XGetDeviceChanges, "s s s", true),
    H(0x0027dd96, XInputOpen, "s s s s", true),
    H(0x0027ddec, XInputClose, "s", false),
    H(0x0027ddf8, XInputGetState, "s s", true),
    H(0x0027de6b, XInputSetState, "s s", true),
    H(0x00000000, XInputPoll, "s", true), // not called by BLACK (bundled programs)
    H(0x00000000, XVoiceCreateMediaObjectEx, "s s s s s s s", true), // not called by BLACK (Dead or Alive Ultimate: input/voice.cpp)
    H(0x00000000, XMountMUA, "s s s", true), // not called by BLACK (Dead or Alive: input/memunit.cpp)
    H(0x00000000, XMountMURootA, "s s s", true), // not called by BLACK (the Xbox Live dashboard: input/memunit.cpp)
    H(0x00000000, MU_CreateDeviceObject, "s s s", true), // the library's own (the dashboard calls it: input/memunit.cpp)
    H(0x00000000, XUnmountMU, "s s", true), // not called by BLACK (Dead or Alive: input/memunit.cpp)
