/* The classifier's dispatch table selects a fixed center in a 16-slot ring. */
#define TAP(offset) ring[((center) + (offset)) & 15]
#define FILTER(name, slot)                                                     \
    void name(const unsigned int *ring, int *low, int *high)                    \
    {                                                                           \
        enum { center = slot };                                                 \
        unsigned int value = (TAP(1) + TAP(-1)) * 80 + TAP(0) * 128              \
                             - (TAP(3) + TAP(-3)) * 24                           \
                             + (TAP(5) + TAP(-5)) * 11                           \
                             - (TAP(7) + TAP(-7)) * 5;                           \
        *low = (int)value >> 8;                                                 \
        *high = (int)(TAP(0) - (unsigned int)*low);                              \
    }

/* CodeWarrior emits these definitions in reverse order. */
FILTER(Asri_QmfSplitSlot09, 9)
FILTER(Asri_QmfSplitSlot10, 10)
FILTER(Asri_QmfSplitSlot11, 11)
FILTER(Asri_QmfSplitSlot12, 12)
FILTER(Asri_QmfSplitSlot13, 13)
FILTER(Asri_QmfSplitSlot14, 14)
FILTER(Asri_QmfSplitSlot15, 15)
FILTER(Asri_QmfSplitSlot00, 0)
FILTER(Asri_QmfSplitSlot01, 1)
FILTER(Asri_QmfSplitSlot02, 2)
FILTER(Asri_QmfSplitSlot03, 3)
FILTER(Asri_QmfSplitSlot04, 4)
FILTER(Asri_QmfSplitSlot05, 5)
FILTER(Asri_QmfSplitSlot06, 6)
FILTER(Asri_QmfSplitSlot07, 7)
FILTER(Asri_QmfSplitSlot08, 8)

#undef FILTER
#undef TAP
