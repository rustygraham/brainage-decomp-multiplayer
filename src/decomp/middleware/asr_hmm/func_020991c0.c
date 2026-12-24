typedef unsigned char Byte;
typedef unsigned short Half;
typedef unsigned int Word;

typedef struct {
    Word unknown0;
    const Word *rules;
    Word unknown8;
} CharacterRule;

typedef struct {
    const CharacterRule *characters;
    Word unknown[5];
    const Byte *const *classes;
    Byte boundary;
} CharacterConfig;

extern int Asri_G2pGetCharIndex(const CharacterConfig *, Word);
extern int Asri_G2pStrLen(const Half *);
extern const Byte *Asri_StrChr(const Byte *, int);

const Word *Asri_G2pEvalCharRules(const CharacterConfig *config, const Half *text, int position,
                         Word unused0, const void *unused1, Word unused2, Word *matched)
{
    const Word *rules;
    int character;
    *matched = 0;
    character = Asri_G2pGetCharIndex(config, text[position]);
    if (character == -1)
        return 0;
    rules = config->characters[character].rules;
    if (*rules & 0x80000000) {

        int zero = 0;
        int one = 1;
        do {
            Word type;
            int rule;
            int offset, skip;
            Word key;
            int accepted;
            rule = (int)*rules;
            type = (rule >> 28) & 7;
            if (type <= 1) {
                offset = (rule >> 24) & 7;
                if (rule & 0x08000000)
                    offset = -offset;
            } else {
                offset = (rule >> 24) & 15;
            }
            skip = (short)rule;
            key = (rule >> 16) & 255;
            switch (type) {
            case 0: {
                int index = position + offset;
                Word candidate;
                if (index >= 0 && index < Asri_G2pStrLen(text))
                    candidate = (Byte)Asri_G2pGetCharIndex(config, *(text + offset + position));
                else
                    candidate = config->boundary;
                accepted = key == candidate ? one : zero;
                break;
            }
            case 1: {
                int index = position + offset;
                Word candidate;
                if (index >= 0 && index < Asri_G2pStrLen(text))
                    candidate = (Byte)Asri_G2pGetCharIndex(config, (text + position)[offset]);
                else
                    candidate = config->boundary;
                accepted = Asri_StrChr(config->classes[key], candidate) ? one : zero;
                break;
            }
            default:
                accepted = one;
                break;
            }
            ++rules;
            if (!accepted)
                rules += skip;
        } while (*rules & 0x80000000);
    }
    return rules;
}
