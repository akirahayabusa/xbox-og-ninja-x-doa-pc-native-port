// Memory units (input/memunit.h): the library's code for a slot with no unit in it, which is every slot here. Compared
// with the XDK 3925, 5659 and 5849 builds of the programs that have them (docs/41 §2); none of it seen running yet
// (HLE_IMPL_STATIC_ONLY in input/xinput.cpp).
#include "input/memunit.h"

#include "common.h"
#include "d3d/dispatch.h"
#include "kernel/kexports.h"

namespace {

// The library's MU_CreateDeviceObject (called by all three for a unit not mounted yet) finds no USB device in the
// port's slot and answers STATUS_DEVICE_NOT_CONNECTED; with no memory for its object it would answer
// STATUS_NO_MEMORY, but it gets that far only for a device that is there.
constexpr NTSTATUS kNoDevice = (NTSTATUS)0xC000009D; // STATUS_DEVICE_NOT_CONNECTED

constexpr uint32_t ERROR_INVALID_DRIVE_ = 15;

} // namespace

// Clears *pchDrive, then (the unit not mounted: none ever is) asks MU_CreateDeviceObject for the slot and returns its
// status as the kernel turns it into a Win32 error. The library's other branches need a mounted unit (ERROR_ALREADY_ASSIGNED
// with the drive letter) or a device object (the mapping of the drive letter), which an empty slot never reaches.
uint32_t __stdcall XMountMUA(uint32_t dwPort, uint32_t dwSlot, char *pchDrive)
{
    DTRACE("%u, %u, %p", dwPort, dwSlot, pchDrive);
    if (pchDrive) *pchDrive = 0;
    return xk::RtlNtStatusToDosError(kNoDevice);
}

// As XMountMUA (the Xbox Live dashboard's 0x1460D4, ret 0xC: the same steps, mapping the unit's root instead of the
// title's folder), for an empty slot the same result.
uint32_t __stdcall XMountMURootA(uint32_t dwPort, uint32_t dwSlot, char *pchDrive)
{
    DTRACE("%u, %u, %p", dwPort, dwSlot, pchDrive);
    if (pchDrive) *pchDrive = 0;
    return xk::RtlNtStatusToDosError(kNoDevice);
}

// A unit not mounted: ERROR_INVALID_DRIVE, before anything else (the library's first test of its mounted mask).
uint32_t __stdcall XUnmountMU(uint32_t dwPort, uint32_t dwSlot)
{
    DTRACE("%u, %u", dwPort, dwSlot);
    return ERROR_INVALID_DRIVE_;
}

// MU_CreateDeviceObject(dwPort, dwSlot, PANSI_STRING DeviceName), ret 0xC (the dashboard's 0x145EE8, called from its
// 0x66CB2 to ask whether a unit can be opened; the others call it from XMountMUA / XReadMUMetaData): at raised IRQL it
// allocates the object (none: STATUS_NO_MEMORY), then finds the slot's entry of the USB device table empty (0x145F25),
// frees the object and answers STATUS_DEVICE_NOT_CONNECTED; DeviceName is filled only past that, for a unit that is there.
NTSTATUS __stdcall MU_CreateDeviceObject(uint32_t dwPort, uint32_t dwSlot, void *pDeviceName)
{
    DTRACE("%u, %u, %p", dwPort, dwSlot, pDeviceName);
    return kNoDevice;
}

// Not mounted: the library asks MU_CreateDeviceObject for the slot, and on its failure returns the status as a Win32
// error without touching lpBuffer (the reads of the unit's geometry, partition and first 4 KB, and the 'FATX' check,
// follow a device object only).
uint32_t __stdcall XReadMUMetaData(uint32_t dwPort, uint32_t dwSlot, void *lpBuffer, uint32_t dwByteOffset,
                                   uint32_t dwNumberOfBytesToRead)
{
    DTRACE("%u, %u, %p, %u, %u", dwPort, dwSlot, lpBuffer, dwByteOffset, dwNumberOfBytesToRead);
    return xk::RtlNtStatusToDosError(kNoDevice);
}
