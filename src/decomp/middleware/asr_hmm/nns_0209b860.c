typedef unsigned char u8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

typedef struct Node {
    struct Node *next;
    s32 score;
    u16 state_id;
    u16 backptr;
    u32 field_0c;
    u32 child_idx : 15;
    u32 is_last : 1;
    u32 flags_hi : 16;
} Node;

typedef struct S2 {
    u32 field_00;
    s32 num_nodes;
    s32 max_depth;
    u32 field_0c;
    Node *nodes;
    Node *dummy;
} S2;

typedef struct S3_18 {
    u16 count;
    u16 offset;
} S3_18;

typedef struct S3_2c {
    u32 field_00;
    s32 mode;
    void *data;
} S3_2c;

typedef struct S3_38 {
    u8 pad_00[0x50];
    s32 cache1[700];
    s32 cache2[2001];
    s32 tbl[768];
} S3_38;

typedef struct S3 {
    u8 pad_00[0x18];
    S3_18 *p18;
    u16 *p1c;
    s16 *p20;
    u8 pad_24[0x8];
    S3_2c s2c;
    S3_38 s38;
} S3;

typedef struct S1 {
    u8 pad_00[0x8];
    s32 threshold;
    S2 *p0c;
    S3 *p10;
    s32 count;
    Node *heads[582];
    s32 stat_930;
    s32 stat_934;
    s32 stat_938;
} S1;

void Asri_HmmViterbiStep(void *a0, S1 *s) {
    s32 emit;
    Node *cur;
    Node *prev;
    Node *nodes = s->p0c->nodes;
    Node *end_node = &nodes[s->p0c->num_nodes];
    s32 threshold = s->threshold;
    s32 max_score = -100000000;
    s32 i;
    s32 active_count = 0;

    (void)a0;

    if (nodes[0].score != -100000000) {
        Node *p = nodes + 1;
        s->heads[1] = p;
        while (!p->is_last) {
            p->next = p + 1;
            if (p->score < s->p0c->nodes[0].score) {
                p->score = nodes[0].score;
                p->backptr = nodes[0].backptr;
            }
            p++;
        }
        if (p->score < s->p0c->nodes[0].score) {
            p->score = nodes[0].score;
            p->backptr = nodes[0].backptr;
        }
        p->next = end_node;
        nodes[0].score = -100000000;
        nodes[0].backptr = 0;
    }

    s->count++;
    if (s->count > s->p0c->max_depth) {
        s->count--;
    }

    for (i = s->count - 1; i > 0; i--) {
        Node *next_head;
        Node *next_prev;

        next_head = s->heads[i + 1];
        prev = s->p0c->dummy;
        cur = s->heads[i];
        next_prev = end_node;

        while (cur != end_node) {
            if (cur->score < threshold) {
                if (cur == s->heads[i]) {
                    s->heads[i] = cur->next;
                }
                cur->score = -100000000;
                cur->backptr = 0;
                s->p0c->dummy->next = cur->next;
                cur = s->p0c->dummy;
            } else {
                S3 *p10;
                u32 state_id;
                u16 cur_backptr;
                Node *child;
                s32 cur_score;

                prev->next = cur;
                active_count++;
                prev = cur;

                p10 = s->p10;
                state_id = cur->state_id;
                {
                    S3_38 *s38 = &p10->s38;
                    emit = s38->cache1[state_id];
                    if (emit == 0) {
                        S3_18 *e = &p10->p18[state_id];
                        s32 n = e->count;
                        u16 *indices = &p10->p1c[e->offset];
                        s16 *weights = &p10->p20[e->offset];

                        emit = -100000000;
                        while (n-- > 0) {
                            u16 idx = *indices;
                            s32 val = s38->cache2[idx];
                            if (val == 0) {
                                S3_2c *p2c = &p10->s2c;
                                s32 sum;
                                if (p2c->mode == 0x100) {
                                    u8 *entry = &((u8 *)p2c->data)[idx * 3];
                                    s32 *tbl = s38->tbl;
                                    sum = *(tbl + entry[0] * 3)
                                        + (tbl + entry[1] * 3)[1];
                                    sum += (tbl + entry[2] * 3)[2];
                                } else {
                                    u16 *entry = &((u16 *)p2c->data)[idx * 3];
                                    s32 *tbl = s38->tbl;
                                    sum = *(tbl + entry[0] * 3)
                                        + (tbl + entry[1] * 3)[1];
                                    sum += (tbl + entry[2] * 3)[2];
                                }
                                val = -(sum >> 1);
                                s38->cache2[idx] = val;
                            }
                            indices++;
                            val += *weights;
                            if (emit <= val) {
                                emit = val;
                            }
                            weights++;
                        }
                        s38->cache1[state_id] = emit;
                    }
                }

                cur_score = cur->score + emit;
                cur_backptr = cur->backptr;
                cur->score = cur_score;
                if (max_score <= cur->score) {
                    max_score = cur->score;
                }

                if (cur->child_idx != 0x7fff) {
                    child = &s->p0c->nodes[cur->child_idx];
                    s->heads[i + 1] = (s->heads[i + 1] < child) ? s->heads[i + 1] : child;
                    child--;
                    do {
                        child++;
                        if (child->score < cur_score) {
                            child->score = cur_score;
                            child->backptr = cur_backptr;
                        }
                        if (max_score <= child->score) {
                            max_score = child->score;
                        }
                        if (child >= next_head) {
                            if (child == next_head) {
                                next_head = next_head->next;
                            } else {
                                Node *tmp = next_head->next;
                                next_prev->next = next_head;
                                next_prev = next_head;
                                next_head = tmp;
                                while (next_head <= child) {
                                    next_prev = next_head;
                                    next_head = next_head->next;
                                }
                                if (next_prev == child) {
                                    if (next_prev->score < cur_score) {
                                        next_prev->score = cur_score;
                                        child->backptr = cur_backptr;
                                    }
                                }
                            }
                        }
                        if (s->heads[i + 1] > child) {
                            s->heads[i + 1] = child;
                        }
                        if (max_score <= child->score) {
                            max_score = child->score;
                        }
                        next_prev->next = child;
                        next_prev = child;
                    } while (!child->is_last);
                }
            }
            cur = cur->next;
        }
        prev->next = cur;
        next_prev->next = next_head;
    }

    s->threshold = max_score - 2400;
    s->stat_930++;
    s->stat_934 += active_count;
    if (active_count > 20) {
        s->stat_938++;
    }
}
