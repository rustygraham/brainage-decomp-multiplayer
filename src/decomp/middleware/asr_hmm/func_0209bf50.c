extern void Asri_JpInitKanaTables(void);
extern int Asri_JpCountPhonemes(void);

int Asri_JpInitTables(void)
{
    Asri_JpInitKanaTables();
    Asri_JpCountPhonemes();
    return 1;
}

