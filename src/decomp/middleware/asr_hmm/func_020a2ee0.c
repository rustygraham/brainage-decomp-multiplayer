int Asri_MemCmp(const signed char *left, const signed char *right, unsigned int count)
{
    int difference = 0;
    while (count != 0) {
        difference = *left - *right;
        if (difference != 0)
            break;
        ++right;
        ++left;
        --count;
    }
    return difference;
}
