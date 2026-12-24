typedef unsigned int RangeWord;
typedef unsigned short RangeHalf;
typedef unsigned char RangeByte;
typedef struct TransferRecord { RangeWord unknown[9],handle,source,size; } TransferRecord;
extern TransferRecord *data_020e0d48;
extern TransferRecord *NNSi_G2dGetCellTransferState(RangeWord);
typedef struct Range1 { RangeHalf first,last; struct Range1 *next; RangeByte data[1]; } Range1;
typedef struct Range2 { RangeHalf first,last,kind,pad; struct Range2 *next; RangeHalf payload[1]; } Range2;
typedef struct RangeHeader { RangeWord prefix; RangeByte fallback[8]; Range1 *ranges; Range2 *remaps; } RangeHeader;
typedef struct RangeContext { RangeHeader *header; RangeWord unknown04; RangeHalf unknown08,stride; } RangeContext;
typedef struct RangePair { RangeHalf key,value; } RangePair;
static inline RangeHalf *payload(Range2 *range) { return range->payload; }
#ifndef NON_MATCHING
typedef char TransferRecordSize[sizeof(TransferRecord)==48 ? 1 : -1];
typedef char RangePairSize[sizeof(RangePair)==4 ? 1 : -1];
#endif
extern RangeHalf NNSi_G2dFontFindGlyphIndexFromMap(Range2 *, RangeWord);
