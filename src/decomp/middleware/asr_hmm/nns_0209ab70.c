#pragma opt_dead_assignments off

typedef unsigned char u8;
typedef unsigned int u32;
typedef int s32;

u32 Asri_ComputeXorChecksum(const void *data, s32 size) {
    s32 rem;
    s32 i;
    s32 words;
    u32 hash = 0;
    const u32 *p = (const u32 *)data;

    if (size == 0) {
        return hash;
    }

    words = size >> 2;
    rem = size & 3;

    for (i = 0; i < words; i++) {
        hash ^= *p++;
    }

    if (rem != 0) {
        const u8 *bp = (const u8 *)p;
        words = 0;
        for (i = 3; rem-- != 0; i--) {
            words += (u32)(*bp++) << (i * 8);
        }
        hash ^= (u32)words;
    }

    return hash;
}
