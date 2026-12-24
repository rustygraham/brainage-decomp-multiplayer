typedef struct {
    int firstCount;
    int secondCount;
    const char **first;
    const char **second;
} RecognitionTables;

extern RecognitionTables data_020e5544;
extern const char *data_020c80cc[];
extern const char *data_020c7fcc[];
extern void Asri_JpInitTablesStub(void);

void Asri_JpInitKanaTables(void)
{
    int count;
    Asri_JpInitTablesStub();
    data_020e5544.first = data_020c80cc;
    for (count = 0; *data_020e5544.first[count]; ++count) {}
    data_020e5544.firstCount = count;
    data_020e5544.second = data_020c7fcc;
    for (count = 0; *data_020e5544.second[count]; ++count) {}
    data_020e5544.secondCount = count;
}


