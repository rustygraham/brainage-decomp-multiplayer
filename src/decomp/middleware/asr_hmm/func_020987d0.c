int Asri_G2pToLowerChar(int value)
{
    if ((value > 0x40 && value < 0x5b) || (value > 0xbf && value < 0xdf))
        value += 0x20;
    return value;
}
