/* HLE NitroSDK MI_* memory copy, fill, DMA, and Nintendo DS LZ77/LZ10 decompression. */

#include <stdint.h>
#include <string.h>

void MI_Copy36B(const void *src, void *dst) {
    if (src && dst) {
        memcpy(dst, src, 36);
    }
}

void MI_CpuCopy8(const void *src, void *dst, uint32_t size) {
    if (src && dst && size > 0) {
        memmove(dst, src, size);
    }
}

void MI_CpuFill8(void *dst, uint32_t data, uint32_t size) {
    if (dst && size > 0) {
        memset(dst, (int)(data & 0xFFu), size);
    }
}

void MI_DmaCopy16(uint32_t dmaNo, const void *src, void *dst, uint32_t size) {
    (void)dmaNo;
    if (src && dst && size > 0) {
        memmove(dst, src, size);
    }
}

void MI_DmaCopy32(uint32_t dmaNo, const void *src, void *dst, uint32_t size) {
    (void)dmaNo;
    if (src && dst && size > 0) {
        memmove(dst, src, size);
    }
}

void MI_DmaFill32(uint32_t dmaNo, void *dst, uint32_t val, uint32_t size) {
    uint32_t *p = (uint32_t *)dst;
    uint32_t count = size >> 2;
    uint32_t i;
    (void)dmaNo;
    if (!dst) {
        return;
    }
    for (i = 0; i < count; i++) {
        p[i] = val;
    }
}

void MIi_CpuClear32(uint32_t val, void *dst, uint32_t size) {
    uint32_t *p = (uint32_t *)dst;
    uint32_t count = size >> 2;
    uint32_t i;
    if (!dst) {
        return;
    }
    for (i = 0; i < count; i++) {
        p[i] = val;
    }
}

void MIi_CpuClearFast(uint32_t val, void *dst, uint32_t size) {
    MIi_CpuClear32(val, dst, size);
}

void MIi_CpuCopy32(const void *src, void *dst, uint32_t size) {
    if (src && dst && size > 0) {
        memmove(dst, src, size & ~3u);
    }
}

void MIi_CpuCopyFast(const void *src, void *dst, uint32_t size) {
    MIi_CpuCopy32(src, dst, size);
}

/* Nintendo DS LZ77 (0x10) decompressor:
 * Header: byte 0 = 0x10 (compression type 1 << 4), bytes 1..3 = 24-bit LE uncompressed size.
 */
void MI_UncompressLZ8(const void *srcp, void *dstp) {
    const uint8_t *src = (const uint8_t *)srcp;
    uint8_t *dst = (uint8_t *)dstp;
    uint32_t header;
    uint32_t out_size;
    uint32_t out_pos = 0;

    if (!src || !dst) {
        return;
    }

    header = (uint32_t)src[0]
           | ((uint32_t)src[1] << 8)
           | ((uint32_t)src[2] << 16)
           | ((uint32_t)src[3] << 24);
    out_size = header >> 8;
    src += 4;

    while (out_pos < out_size) {
        uint8_t flags = *src++;
        int bit;
        for (bit = 0; bit < 8 && out_pos < out_size; bit++) {
            if ((flags & 0x80u) == 0) {
                dst[out_pos++] = *src++;
            } else {
                uint8_t b0 = *src++;
                uint8_t b1 = *src++;
                uint32_t length = ((uint32_t)(b0 >> 4)) + 3u;
                uint32_t disp = (((uint32_t)(b0 & 0x0Fu) << 8) | (uint32_t)b1) + 1u;
                uint32_t j;
                for (j = 0; j < length && out_pos < out_size; j++) {
                    if (disp <= out_pos) {
                        dst[out_pos] = dst[out_pos - disp];
                    } else {
                        dst[out_pos] = 0;
                    }
                    out_pos++;
                }
            }
            flags <<= 1;
        }
    }
}
