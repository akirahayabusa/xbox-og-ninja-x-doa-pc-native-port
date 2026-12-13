// Ninja Gaiden Black x2.1's input entries (games/ngb/hle_tables.cpp). Rows as BLACK's; tools/gen_aux_tables.py reads them
// after BLACK's.
    H(0x003da5d4, XInitDevices, "s s", false),
    H(0x003da5d9, XGetDevices, "s", true),
    H(0x003da598, XGetDevicesWithMasks, "s s s", true),
    H(0x003da5fb, XGetDeviceChanges, "s s s", true),
    H(0x003dad86, XGetDeviceEnumerationStatus, "", true),
    H(0x003db931, XInputOpen, "s s s s", true),
    H(0x003db987, XInputClose, "s", false),
    H(0x003db993, XInputGetCapabilities, "s s", true),
    H(0x003dbb6b, XInputGetState, "s s", true),
    H(0x003dbbde, XInputSetState, "s s", true),
    H(0x003e1269, XReadMUMetaData, "s s s s s", true), // from XONLINE (input/memunit.cpp)
