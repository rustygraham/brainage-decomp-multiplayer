int Asri_StrNCmp(const signed char *left, const signed char *right, unsigned int count)
{
    if (count) {
        do {
            if (*left != *right || !*left)
                break;
            ++left;
            ++right;
        } while (--count);
    }
    if (!*left || !count)
        return 0;
    return *left - *right;
}
