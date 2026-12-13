// Memory units (XAPI's XMountMUA, XMountMURootA, XUnmountMU, XReadMUMetaData, and its MU_CreateDeviceObject, which the
// Xbox Live dashboard calls from its own code): the port models no memory unit in any controller's two slots, as
// XGetDevices tells the games (input/xinput.cpp: none of that type). Their results are the library's for an empty
// slot, every XDK these games have (docs/41 §2).
#pragma once

#include "common.h"

#include <cstdint>

uint32_t __stdcall XMountMUA(uint32_t dwPort, uint32_t dwSlot, char *pchDrive);
uint32_t __stdcall XMountMURootA(uint32_t dwPort, uint32_t dwSlot, char *pchDrive);
uint32_t __stdcall XUnmountMU(uint32_t dwPort, uint32_t dwSlot);
NTSTATUS __stdcall MU_CreateDeviceObject(uint32_t dwPort, uint32_t dwSlot, void *pDeviceName);
uint32_t __stdcall XReadMUMetaData(uint32_t dwPort, uint32_t dwSlot, void *lpBuffer, uint32_t dwByteOffset,
                                   uint32_t dwNumberOfBytesToRead);
