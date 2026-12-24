typedef struct {
    short fields[4];
} Parameters;

extern void *data_020e553c;
extern int Asri_SetMaxResultsParam(short);
extern int Asri_SetMaxSilenceParam(short);
extern int Asri_SetMaxSpeechParam(short);
extern int Asri_SetEndSilenceParam(short);

int Asri_SetRecognitionParams(Parameters *params)
{
    Parameters backup;
    int status;
    if (!data_020e553c)
        return -2;
    if (!params)
        return -1;
    backup = *params;
    status = Asri_SetMaxResultsParam(params->fields[0]);
    if (!status)
        status = Asri_SetMaxSilenceParam(params->fields[1]);
    if (!status)
        status = Asri_SetMaxSpeechParam(params->fields[2]);
    if (!status)
        status = Asri_SetEndSilenceParam(params->fields[3]);
    if (status == -1)
        *params = backup;
    return status;
}
