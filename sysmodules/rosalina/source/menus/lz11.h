#pragma once

#include <3ds/types.h>

// Decode the first outputSize bytes of a standard LZ11 stream (0x11 header).
bool LZ11_DecompressPrefix(const u8 *compressed, u32 compressedSize, u8 *output, u32 outputSize);
