/* Existing literal/global hypothesis, C89 standalone form. */
extern int sprintf(char *, const char *, ...);
extern char g_LocaleAssetPathBuf[];
char *Locale_FormatAssetPath(const char *format, int unused)
{
    char *shared = g_LocaleAssetPathBuf;
    (void)unused;
    (void)sprintf(shared, format, 0x65);
    return shared;
}
