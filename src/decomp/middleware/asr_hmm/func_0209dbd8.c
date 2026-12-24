#include "recognition_tree.h"

int Asri_TriphoneEvalDecisionTree(const LoadedLexicon *lexicon, const unsigned char *key, int position, const Node *node)
{
    do {
        const Rule *rule;
        int take;
        if (!node->yes)
            continue;
        rule = node->rule;
        switch (rule->kind) {
        case 'C': {
            int index = rule->parameter + 1;
            int found;
            if (index < 0 || index >= 3)
                found = Asri_TriphoneFindInClass((unsigned char)lexicon->defaultId, rule->value.list->items, rule->value.list->count);
            else
                found = Asri_TriphoneFindInClass(key[index], rule->value.list->items, rule->value.list->count);
            take = found >= 0;
            break;
        }
        case 'P': {
            int index = rule->parameter + 1;
            int found;
            if (index < 0 || index >= 3)
                found = -((unsigned char)rule->value.raw != lexicon->defaultId);
            else
                found = -((unsigned char)rule->value.raw != key[index]);
            take = found >= 0;
            break;
        }
        case 'M': take = position < rule->parameter; break;
        case 'G': take = rule->parameter == 1; break;
        case 'W': {
            int isDefault = key[0] == lexicon->defaultId || key[2] == lexicon->defaultId;
            take = rule->parameter == (isDefault != 0);
            break;
        }
        case 'E':
        default:
            return -1;
        }
        if (take)
            node = node->yes;
        else
            node = node->no.node;
    } while (node->yes);
    return node->no.value;
}
