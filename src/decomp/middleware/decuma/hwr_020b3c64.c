typedef unsigned short u16;

u16 DecumaWord_ToUpperCharU16(u16 c) {
    if (c >= 0x61 && c <= 0x7a) {
        return c + (u16)('A' - 'a');
    }
    if (c >= 0xe0 && c <= 0xf6) {
        return c - 0x20;
    }
    if (c >= 0xf8 && c <= 0xfe) {
        return c - 0x20;
    }
    if (c == 0x5f) {
        return 0x2d;
    }
    if (c == 0x2c) {
        return 0x27;
    }
    if (c == 0xff) {
        return 0x178;
    }
    if (c >= 0x100 && c <= 0x137 && (c % 2) == 1) {
        if (c == 0x131) {
            return 0x49;
        }
        return c - 1;
    }
    if (c >= 0x139 && c <= 0x148 && (c % 2) == 0) {
        return c - 1;
    }
    if (c >= 0x14a && c <= 0x177 && (c % 2) == 1) {
        return c - 1;
    }
    if (c >= 0x179 && c <= 0x17e && (c % 2) == 0) {
        return c - 1;
    }
    if (c >= 0x200 && c <= 0x21b && (c % 2) == 1) {
        return c - 1;
    }
    if (c >= 0x3041 && c <= 0x30fe) {
        if (c == 0x30ab) {
            return 0x30f5;
        }
        if (c == 0x30b1) {
            return 0x30f6;
        }
        return c - 1;
    }
    return c;
}
