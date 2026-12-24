void Asri_RestoreBaseCodebook(unsigned char *work)
{
    unsigned char *backup = *(unsigned char **)(work + 0x6944);
    if (backup)
        *(unsigned char **)(work + 0x43c) = backup;
}
