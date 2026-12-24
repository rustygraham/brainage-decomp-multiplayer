int Asri_StrCmp(const signed char *left, const signed char *right)
{
    while (*left == *right) {
        if (!*left)
            return 0;
        ++right;
        ++left;
    }
    return *left - *right;
}
