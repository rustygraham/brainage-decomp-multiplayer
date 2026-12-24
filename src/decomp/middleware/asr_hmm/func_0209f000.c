void Asri_EnableAdaptedCodebook(unsigned char *work)
{
    unsigned char **backup = (unsigned char **)(work + 0x6944);
    if (*backup == 0) {
        unsigned char **active = (unsigned char **)(work + 0x43c);
        *(unsigned char **)(work + 0x6944) = *active;
        *active = work + 0x6ab0;
    }
}
