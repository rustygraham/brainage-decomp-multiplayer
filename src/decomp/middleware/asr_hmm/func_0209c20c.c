int Asri_JpIsVoicelessRight(int letter)
{
    switch (letter) {
    case 'c': case 'f': case 'h': case 'k': case 'p': case 'q': case 's': case 't':
        return 1;
    default:
        return 0;
    }
}
