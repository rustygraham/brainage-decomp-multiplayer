void Asri_StrRemoveCharAt(char *text, int index)
{
    if (text[index]) {
        while (text[index + 1]) {
            text[index] = text[index + 1];
            ++index;
        }
        text[index] = 0;
    }
}
