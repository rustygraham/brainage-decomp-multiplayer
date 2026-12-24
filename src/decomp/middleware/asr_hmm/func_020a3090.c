#include "portable_types.h"
extern unsigned int data_020e60fc, data_020e6100;
extern short data_020e60ec;
extern unsigned char data_020e6108[], data_020e62bc[];

extern unsigned int MIC_GetLastSamplingAddress(void);
extern void OS_LockMutex(void *mutex), OS_UnlockMutex(void *mutex);
extern void DC_InvalidateRange(void *address, unsigned int size);
extern void MI_CpuCopy8(const void *source, void *target, unsigned int size);

int Asri_MicReadChunk(void)
{
    unsigned int next = data_020e60fc + 0x100;
    unsigned int producer = MIC_GetLastSamplingAddress();
    unsigned short *start = (void *)(uptr)data_020e6100;
    unsigned short *end = start + 0x3200;
    int copied;

    OS_LockMutex(data_020e6108);
    if (!data_020e60ec) {
        if (next > producer + 2) {
            copied = 0;
            goto done;
        }
        DC_InvalidateRange((void *)(uptr)data_020e60fc, 0x100);
        MI_CpuCopy8((void *)(uptr)data_020e60fc, data_020e62bc, 0x100);
        data_020e60fc = next;
        copied = 1;
    } else if (next <= (unsigned int)(uptr)end) {
        DC_InvalidateRange((void *)(uptr)data_020e60fc, 0x100);
        MI_CpuCopy8((void *)(uptr)data_020e60fc, data_020e62bc, 0x100);
        data_020e60fc = next;
        copied = 1;
    } else {
        next = (unsigned int)(uptr)start + ((int)(next - (unsigned int)(uptr)end) / 2) * 2;
        if (next <= producer + 2) {
            unsigned int tail = (unsigned int)(uptr)end - data_020e60fc;
            unsigned char *destination;
            unsigned int head;
            if (tail) {
                DC_InvalidateRange((void *)(uptr)data_020e60fc, tail);
                MI_CpuCopy8((void *)(uptr)data_020e60fc, data_020e62bc, tail);
            }
            destination = data_020e62bc + tail;
            head = next - (unsigned int)(uptr)start;
            if (head) {
                DC_InvalidateRange((void *)start, head);
                MI_CpuCopy8((void *)start, destination, head);
            }
            data_020e60ec = 0;
            data_020e60fc = next;
            copied = 1;
        } else {
            copied = 0;
        }
    }
done:
    OS_UnlockMutex(data_020e6108);
    return copied;
}
