#include "range_view.h"
typedef struct GlyphMetrics { signed char left; unsigned char width; signed char advance; } GlyphMetrics;
typedef struct GlyphPair { GlyphMetrics *metrics; const RangeByte *image; } GlyphPair;
typedef struct Surface Surface;
typedef void (*GlyphDraw)(Surface *,RangeContext *,int,int,RangeWord,GlyphPair *);
typedef void (*SurfaceCallback)(void);
struct Surface { void *buffer; int width,height; RangeByte format; RangeWord unit_bytes; GlyphDraw draw; SurfaceCallback callback18,callback1c; };
typedef struct GlyphData { RangeHalf unknown0,stride; RangeWord unknown4; RangeByte data[1]; } GlyphData;
typedef struct FontView { RangeHalf unknown0,default_glyph; RangeByte unknown4[4]; GlyphData *glyphs; } FontView;
#ifndef NON_MATCHING
typedef char SurfaceSize[sizeof(Surface)==32 ? 1 : -1];
#endif
extern void NNSi_G2dCharCanvasDrawGlyph1D(Surface *,RangeContext *,int,int,RangeWord,GlyphPair *);
extern void NNSi_G2dCharCanvasClearContinuous(void);
extern void NNSi_G2dCharCanvasClearFast(void);
extern void NNSi_G2dCharCanvasClearAreaContinuous(void);
extern void NNSi_G2dCharCanvasInit(Surface *,void *,int,int,RangeWord,GlyphDraw,SurfaceCallback,SurfaceCallback,RangeWord);
extern void *NNS_G2dFontGetCharWidthsFromIndex(RangeContext *,RangeWord);
extern RangeHalf NNS_G2dFontFindGlyphIndex(RangeContext *,RangeWord);
