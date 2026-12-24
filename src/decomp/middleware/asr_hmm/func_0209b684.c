unsigned int Asri_Sum4Bands(const unsigned int *values)
{
    unsigned int sum;
    int i = 4;
    sum = 0;
    --i;
    do {
        sum += values[i];
    } while (i--);
    return sum;
}
