/* Preserve the signed shift, then retire the original parameter explicitly. */
unsigned short Util_SwapU16(int value)
{
    int shifted = value >> 8;
    int low = value & 255;
    value = shifted & 255;
    return (unsigned short)(value | (low << 8));
}
