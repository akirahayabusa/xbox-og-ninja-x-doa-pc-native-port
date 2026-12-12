// BLACK's HLE entries for draw (games/black/hle_tables.cpp: H(address, replacement, parameter sources, returns a value),
// HN with a library name of its own, NATIVE = the library's own code). tools/gen_ngb_hle.py and gen_aux_tables.py
// read these rows: the replacements and their parameters for the other programs.
    H(0x00269c90, D3DDevice_DrawVerticesUP, "s s s s", false),
    H(0x00000000, D3DDevice_DrawIndexedVerticesUP, "s s s s s", false), // not called by BLACK (Tenchu 3: d3d/draw.cpp)
    H(0x00269e40, D3DDevice_DrawVertices, "s s s", false),
    H(0x00269f10, D3DDevice_DrawIndexedVertices, "s s s", false),
