typedef unsigned char u8;
typedef int s32;

typedef struct RecogInfo {
    u8 pad[0x18];
    u8 depth;
} RecogInfo;

typedef struct RecogNode {
    struct RecogNode *children[3];
    RecogInfo *info;
    u8 pad[0x16];
    u8 count;
    u8 bestIdx;
} RecogNode;

extern void DecumaWord_FreeNodeSubtree(void *ctx, RecogNode *node);

void DecumaWord_PruneShorterBranches(void *ctx, RecogNode *node) {
    s32 bestIdx;
    s32 bestDepth;
    s32 removed;
    s32 i;
    s32 newCount;
    s32 j;

    if (node->count == 0) {
        return;
    }

    bestIdx = node->bestIdx;
    bestDepth = node->children[bestIdx]->info->depth;
    if (node->children[bestIdx]->count == 0) {
        return;
    }

    if (bestDepth > 1) {
        removed = 0;
        for (i = 0; i < node->count; i++) {
            if (node->children[i]->info->depth < bestDepth) {
                DecumaWord_FreeNodeSubtree(ctx, node->children[i]);
                node->children[i] = 0;
                removed = 1;
            }
        }

        if (removed != 0) {
            newCount = 0;
            for (i = 0; i < node->count; i++) {
                if (node->children[i] == 0) {
                    for (j = i + 1; j < node->count; j++) {
                        if (node->children[j] != 0) {
                            node->children[newCount] = node->children[j];
                            node->children[j] = 0;
                            if (j == bestIdx) {
                                bestIdx = newCount;
                            }
                            newCount++;
                            break;
                        }
                    }
                } else {
                    newCount++;
                }
            }
            node->count = newCount;
            node->bestIdx = bestIdx;
        }
    }

    if (node->children[bestIdx]->count != 0) {
        DecumaWord_PruneShorterBranches(ctx, node->children[bestIdx]);
    }
}
