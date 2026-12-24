#ifndef BRAINAGE_GAME_ENGINE_H
#define BRAINAGE_GAME_ENGINE_H

/* Canonical core engine API and shared global state for Brain Age (USA Rev 1).
 * Consolidates the highest-frequency cross-module declarations across src/arm9/game/:
 * AppHeap, FileLoader, Locale, Audio, Fade, Scene control, DMA, and TouchState.
 * Uses standard C built-in types to avoid typedef clashes.
 */

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TouchState {
    unsigned short x;        /* +0x00 */
    unsigned short y;        /* +0x02 */
    unsigned short touch;    /* +0x04 */
    unsigned short validity; /* +0x06 */
} TouchState; /* size: 0x08 */

/* Core application / scene / fade / DMA globals */
#ifndef BRAINAGE_APP_STATE_H
extern TouchState g_TouchState;
#endif
extern int g_AppMode;
extern int g_PlayMode;
extern int g_CurSceneId;
extern int g_NextSceneId;
extern int g_LastGameSceneId;
extern int g_LastResultScore;
extern int g_LastResultFrames;
extern int g_LastResultCount;
extern int g_ReadingTextSetting;
extern int g_BrainAgeCheckStep;
extern unsigned short g_PadTriggered;
extern unsigned char g_IsLeftHanded;
extern unsigned int GXi_DmaId;
extern int g_FadeMode;
extern int g_FadeScreenMask;
extern int g_FadeDirection;
extern int g_FadeDuration;
extern int g_FadeNextMode;
extern int g_FadeTimer;

/* AppHeap allocation wrappers */
extern void *AppHeap_Alloc(unsigned int size, int alignment);
extern void AppHeap_Free(void *ptr);
extern void *AppHeap_AllocObj(unsigned int size);
extern void AppHeap_FreeObj(void *ptr);
extern void *AppHeap_AllocArray(unsigned int size);
extern void AppHeap_FreeArray(void *ptr);

/* Scene fade, GFX, math, file loader & locale helpers */
extern void Fade_SetBlank(int screens);
extern void Gfx_ResetDisplayMode(int mode);
extern void Gfx_LoadMainBg1Scr(const void *src, unsigned int offset, unsigned int size);
extern void Gfx_LoadSubBg0Scr(const void *src, unsigned int offset, unsigned int size);
extern void Gfx_LoadSubBg1Scr(const void *src, unsigned int offset, unsigned int size);
extern void Gfx_LoadSubBg2Scr(const void *src, unsigned int offset, unsigned int size);
extern void Gfx_LoadSubBg3Scr(const void *src, unsigned int offset, unsigned int size);
extern void Gfx_SetSubBg1Offset(int x, int y);
extern int Math_MinInt(int value, int ceiling);
extern int Math_MaxInt(int value, int floor);
extern int Math_ClampInt(int value, int low, int high);
extern int Math_Approach(int current, int target, int step);
extern unsigned int Rng_Next(unsigned int max);
extern void FileLoader_LoadWithCallback(const void *input, void *callback,
                                        unsigned int offset, unsigned int argument,
                                        unsigned int count);
extern unsigned int FileLoader_GetUncompressedSize(const void *input);
extern void *Locale_FormatAssetPath(const void *format, int region);
extern void Image_Decompress1bppTo4bpp(const void *compressed, void *output, int size);

/* Audio playback helpers */
extern void *Audio_PlaySfx(int id);
extern void *Audio_PlaySeq(int id);
extern void Audio_StopBgm(int duration);

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_ENGINE_H */
