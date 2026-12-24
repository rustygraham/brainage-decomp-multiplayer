#include "recognition_tree.h"

void Asri_TriphoneAssignLeafIds(unsigned char *work, Node *node)
{
    if (node->yes) {
        Asri_TriphoneAssignLeafIds(work, node->yes);
        Asri_TriphoneAssignLeafIds(work, node->no.node);
    } else {
        node->no.value = *(int *)(work + 0x15788);
        ++*(int *)(work + 0x15788);
    }
}

