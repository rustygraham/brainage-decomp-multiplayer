typedef unsigned char Byte;
typedef unsigned short Half;
typedef unsigned int Word;

typedef struct KeyframeApplyState {
    Word position, opaque04;
    Byte *animation;
    Word opaque0c[2];
    Byte *resources;
} KeyframeApplyState;

typedef struct KeyframeApplyOutput {
    Word opaque00[4];
    Word texture, palette;
    Word opaque18[5];
    Half width, height;
    Word scaleX, scaleY;
} KeyframeApplyOutput;

extern const Byte *NNSi_G3dGetTexPatAnmPlttNameByIdx(const Byte *, Word), *NNSi_G3dGetTexPatAnmTexNameByIdx(const Byte *, Word);
extern void NNSi_G3dSetTexPatAnmPltt(Byte *, const Byte *, KeyframeApplyOutput *);
extern void NNSi_G3dSetTexPatAnmTex(Byte *, const Byte *, KeyframeApplyOutput *);
