typedef unsigned char u8;
typedef unsigned int u32;

u8 *DecumaIso_UserDictGetMainDict(const u8 *p) {
    return (u8 *)p + *(const u32 *)(p + 0xc);
}
