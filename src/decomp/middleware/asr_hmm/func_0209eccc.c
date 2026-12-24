#include "recognition_tree.h"

typedef struct {
    char reserved0[0xfbd8];
    const char *cursor;
    Node nodes[1400];
    char reserved13d7c[0x13e80 - 0x13d7c];
    Node *nextNode;
    ByteList lists[100];
    Rule rules[700];
    Rule *nextRule;
    int leafCount;
    int limit;
    int consumed;
} TreeStorage;

Node *Asri_TriphoneDeserializeTree(TreeStorage *storage)
{
    Node *node = storage->nextNode;
    if (node - storage->nodes >= 1400)
        return 0;
    ++storage->nextNode;
    ++storage->consumed;
    if (storage->limit < storage->consumed)
        return 0;
    if (!*storage->cursor++) {
        if (storage->nextRule - storage->rules >= 700)
            return 0;
        node->rule = storage->nextRule;
        storage->consumed += 2;
        if (storage->limit < storage->consumed)
            return 0;
        storage->nextRule->kind = *storage->cursor++;
        storage->nextRule->parameter = *storage->cursor++;
        switch (storage->nextRule->kind) {
        case 'P':
            ++storage->consumed;
            if (storage->limit < storage->consumed)
                return 0;
            storage->nextRule->value.raw = (unsigned char)*storage->cursor++;
            break;

        case 'C':
            ++storage->consumed;
            if (storage->limit < storage->consumed)
                return 0;
            storage->nextRule->value.list = &storage->lists[(unsigned char)*storage->cursor++];
            break;

        case 'G':
        case 'M':
        case 'W':
            break;

        default:
            return 0;
        }
        ++storage->nextRule;
        node->yes = Asri_TriphoneDeserializeTree(storage);
        if (!node->yes)
            return 0;
        node->no.node = Asri_TriphoneDeserializeTree(storage);
        if (!node->no.node)
            return 0;
    }
    return node;
}
