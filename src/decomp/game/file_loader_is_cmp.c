extern unsigned int Str_Length(const signed char *input);
unsigned int FileLoader_IsCmpExtension(const signed char *input)
{
    unsigned int count = Str_Length(input);
    return input[count - 3] == 0x63 &&
           input[count - 2] == 0x6d &&
           input[count - 1] == 0x70;
}
