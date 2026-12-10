#include <stddef.h>
#include "lz11.h"

static bool LZ11_ReadUncompressedSize(const u8 *compressed, u32 compressedSize, u32 *uncompressedSize, u32 *headerSize)
{
    if (compressedSize < 4 || compressed[0] != 0x11)
        return false;

    u32 size = ((u32)compressed[1] << 16) | ((u32)compressed[2] << 8) | compressed[3];
    *headerSize = 4;

    if (size == 0)
    {
        if (compressedSize < 8)
            return false;

        size = ((u32)compressed[4] << 24) | ((u32)compressed[5] << 16)
             | ((u32)compressed[6] << 8) | compressed[7];
        *headerSize = 8;
    }

    *uncompressedSize = size;
    return true;
}

bool LZ11_DecompressPrefix(const u8 *compressed, u32 compressedSize, u8 *output, u32 outputSize)
{
    if (compressed == NULL || (output == NULL && outputSize != 0))
        return false;

    u32 uncompressedSize;
    u32 inputOffset;
    if (!LZ11_ReadUncompressedSize(compressed, compressedSize, &uncompressedSize, &inputOffset)
        || outputSize > uncompressedSize)
        return false;

    u32 outputOffset = 0;
    while (outputOffset < outputSize)
    {
        if (inputOffset >= compressedSize)
            return false;

        u8 flags = compressed[inputOffset++];
        for (u32 bit = 0; bit < 8 && outputOffset < outputSize; bit++)
        {
            if ((flags & (0x80u >> bit)) == 0)
            {
                if (inputOffset >= compressedSize)
                    return false;

                output[outputOffset++] = compressed[inputOffset++];
                continue;
            }

            if (inputOffset >= compressedSize)
                return false;

            u8 first = compressed[inputOffset++];
            u32 length;
            u32 displacement;
            u32 code = first >> 4;

            if (code >= 2)
            {
                if (inputOffset >= compressedSize)
                    return false;

                length = code + 1;
                displacement = ((u32)(first & 0x0F) << 8) | compressed[inputOffset++];
            }
            else if (code == 0)
            {
                if (compressedSize - inputOffset < 2)
                    return false;

                u8 second = compressed[inputOffset++];
                u8 third = compressed[inputOffset++];
                length = (((u32)(first & 0x0F) << 4) | (second >> 4)) + 0x11;
                displacement = ((u32)(second & 0x0F) << 8) | third;
            }
            else
            {
                if (compressedSize - inputOffset < 3)
                    return false;

                u8 second = compressed[inputOffset++];
                u8 third = compressed[inputOffset++];
                u8 fourth = compressed[inputOffset++];
                length = (((u32)(first & 0x0F) << 12) | ((u32)second << 4) | (third >> 4)) + 0x111;
                displacement = ((u32)(third & 0x0F) << 8) | fourth;
            }

            displacement++;
            if (displacement > outputOffset)
                return false;

            for (u32 i = 0; i < length && outputOffset < outputSize; i++)
            {
                output[outputOffset] = output[outputOffset - displacement];
                outputOffset++;
            }
        }
    }

    return true;
}
