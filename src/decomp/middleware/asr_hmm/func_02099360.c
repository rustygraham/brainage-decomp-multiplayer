typedef unsigned short Half;
typedef unsigned char Byte;

int Asri_G2pAppendPhonemes(const Half *config, Half *destination, const volatile Half *source)
{
    Half *cursor = destination;
    while (*source) {
        Half value = *source;
        if (value != config[8])
            *cursor++ = value;
        ++source;
    }
    return (int)((const Byte *)cursor - (const Byte *)destination) / 2;
}
