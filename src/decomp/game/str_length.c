/* Signed-byte hypothesis. Domain and uncertainty are inherited from the reviewed loop. */
unsigned int Str_Length(const signed char *input)
{
    unsigned int count = 0;
    signed char next = *input++;
    if (next != 0) {
        do {
            next = *input++;
            ++count;
        } while (next != 0);
    }
    return count;
}
