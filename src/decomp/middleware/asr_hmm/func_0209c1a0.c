int Asri_JpIsVoicelessLeft(int letter)
{
    switch (letter) {
    case 'f': case 'h': case 'k': case 'p': case 's': case 't':
        return 1;
    default:
        return 0;
    }
}
