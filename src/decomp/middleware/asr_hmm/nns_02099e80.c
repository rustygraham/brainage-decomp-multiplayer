typedef unsigned char u8;
typedef unsigned int u32;
typedef signed int s32;

typedef struct {
    u8 pad[0x32004];
    s32 mode;
} GlobalState;

extern GlobalState *data_020e553c;
extern s32 Asri_StrLen(const signed char *input);

s32 Asri_ValidateGrammarWord(const u8 *str) {
    s32 isEmpty = 1;
    s32 len = 0;

    while (*str == ' ') {
        str++;
    }

    if (*str == '#') {
        len = Asri_StrLen((const signed char *)(str + 1));
        if (len == 0) {
            return -5;
        }
        if (len > 0x80) {
            return -4;
        }
        return 0;
    }

    while (*str != '\0') {
        if (data_020e553c->mode == 1 && (*str & 0x80)) {
            len += 2;
            isEmpty = 0;
            str += 2;
            if (len > 0x80) {
                return -4;
            }
            continue;
        } else if ((*str >= 'a' && *str <= 'z') || (*str >= 'A' && *str <= 'Z') || *str >= 0x80) {
            isEmpty = 0;
        } else if (*str != '-' && *str != ' ' && *str != '\'' && *str != '_') {
            return -5;
        }
        len++;
        str++;
        if (len > 0x80) {
            return -4;
        }
    }

    if (isEmpty) {
        return -5;
    }
    return 0;
}
