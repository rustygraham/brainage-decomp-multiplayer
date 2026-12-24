#include "recognition_lexicon.h"

int Asri_TriphoneFindInClass(unsigned int value, const unsigned char *list, int count)
{
    int i;
    for (i = 0; i < count; ++i) {
        if (*list++ == value)
            return i;
    }
    return -1;
}
