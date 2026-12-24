#include "bit_buffer.h"

int Asri_HuffEncodeFindCode(const BitBuffer *state, Word key, const BitRecord **result)
{
    int status = (int)0x80070057u;
    int start = 0;
    int end = (int)state->recordCount - 1;
    if (end >= 0) {
        const BitRecord *records = state->records;
        do {
            int index = (start + end) / 2;
            Word current = records[index].key;
            if (current < key)
                start = index + 1;
            else if (current > key)
                end = index - 1;
            else {
                *result = records + index;
                status = 0;
                break;
            }
        } while (start <= end);
    }
    return status;
}
