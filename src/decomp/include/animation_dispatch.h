typedef unsigned char Byte;
typedef unsigned short Half;
typedef unsigned int Word;

typedef struct AnimationState AnimationState;
typedef void (*AnimationApply)(void *, AnimationState *, Word);
typedef void (*AnimationInit)(AnimationState *, const Byte *, const Byte *);

struct AnimationState {
    int position, speed;
    const Byte *animation;
    AnimationApply apply;
    Word field10;
    const Byte *resources;
    Byte weight, count;
    Half bindings[];
};
