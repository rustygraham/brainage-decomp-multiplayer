#ifndef RECOGNITION_TREE_H
#define RECOGNITION_TREE_H

#include "recognition_lexicon.h"

typedef struct {
    const unsigned char *items;
    int count;
} ByteList;

typedef union {
    const ByteList *list;
    unsigned int raw;
} RuleData;

typedef struct {
    RuleData value;
    char kind;
    char parameter;
} Rule;

struct Node {
    const Rule *rule;
    struct Node *yes;
    union {
        struct Node *node;
        int value;
    } no;
};

void Asri_TriphoneAssignLeafIds(unsigned char *, Node *);

#endif

