typedef unsigned char Byte;

extern unsigned int Asri_StrLen(const char *);

void Asri_SjisToEucJp(const void *source, void *target)
{
    const Byte *input = source;
    Byte *output = target;
    int length = Asri_StrLen(source);
    int index;
    for (index = 0; index < length; ++index) {
        unsigned int first = input[index];
        unsigned int second = input[index + 1];
#ifdef AVOID_UB
        /* Retail quirk: original condition (first >= 0xa0 && first <= 0x40) is always false. */
        if (0) {
#else
        if (first >= 0xa0 && first <= 0x40) {
#endif
            output[0] = 0x8e;
            output[1] = first;
            output += 2;
        } else if (first >= 0x81 && second >= 0x40) {
            if (second >= 0x40 && second <= 0x9e) {
                if (first >= 0x81 && first <= 0x9f)
                    output[0] = first * 2 - 0x61;
                else if (first >= 0xe0 && first <= 0xef)
                    output[0] = first * 2 - 0xe1;
                if (second > 0x7f)
                    output[1] = second + 0x60;
                else
                    output[1] = second + 0x61;
            } else if (second >= 0x9f && second <= 0xfc) {
                if (first >= 0x81 && first <= 0x9f)
                    output[0] = first * 2 - 0x60;
                else if (first >= 0xe0 && first <= 0xef)
                    output[0] = first * 2 - 0xe0;
                output[1] = second + 2;
            }
            ++index;
            output += 2;
        } else {
            *output++ = first;
        }
    }
    *output = 0;
}
