#include "game/sudoku.h"
#include "game/engine.h"
#include "sdk/nitro.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef unsigned int u32;
typedef int s32;

extern const s8 data_020cb5ac[];
extern const s8 data_020cb5d4[];
extern const s8 data_020cb5fc[];
extern const s8 data_020cb624[];
extern SudokuRawPuzzle *g_DlSudokuSaveData;

extern void FileLoader_ReadToBuffer(const s8 *input, void *destination, u32 count, s32 offset);
extern void SudokuPuzzleList_SelectIndex(SudokuPuzzleList *p, s32 idx);
extern void SudokuPuzzleList_SetAssistMode(SudokuPuzzleList *p, u32 val);

void SudokuPuzzleList_LoadDifficulty(SudokuPuzzleList *p, s32 mode) {
    const s8 *path;
    s32 sz;
    u8 *raw;
    s32 n;
    s32 i;

    p->difficulty = mode;
    p->curMode = 0;
    p->curIdx = -1;
    MI_CpuFill8(&p->puzzleBuf, 0, sizeof(p->puzzleBuf));
    p->isResume = 0;
    p->useHints = 0;
    p->count = 0;

    switch (p->difficulty) {
    case 0:
        path = data_020cb5ac;
        break;
    case 1:
        path = data_020cb5d4;
        break;
    case 2:
        path = data_020cb5fc;
        break;
    case 3:
        path = data_020cb624;
        break;
    }

    sz = (s32)FileLoader_GetUncompressedSize(path);
    raw = (u8 *)AppHeap_AllocArray((u32)sz);
    FileLoader_ReadToBuffer(path, raw, (u32)sz, 0);

    n = sz / 92;
    for (i = 0; i < 40; i++) {
        if (i < n) {
            SudokuRawPuzzle *rp = (SudokuRawPuzzle *)(raw + i * 92);
            p->entries[p->count].id = rp->id;
            p->entries[p->count].srcType = 0;
            p->entries[p->count].dataIdx = (u16)i;
            p->entries[p->count].record = rp->field_02;
            p->entries[p->count].cleared = rp->field_04;
        } else {
            p->entries[p->count].id = 0xffff;
            p->entries[p->count].srcType = 0;
            p->entries[p->count].dataIdx = (u16)i;
            p->entries[p->count].record = 0xffff;
            p->entries[p->count].cleared = 0;
        }
        p->count++;
    }
    AppHeap_FreeArray(raw);

    if (p->difficulty == 2 || p->difficulty == 3) {
        s32 j = 0;
        SudokuRawPuzzle *extra = g_DlSudokuSaveData;
        for (; j < 16 && p->count < 48; extra++, j++) {
            if (extra->id != 0xffff && extra->diff == p->difficulty) {
                p->entries[p->count].id = extra->id;
                p->entries[p->count].srcType = 1;
                p->entries[p->count].dataIdx = (u16)j;
                p->entries[p->count].record = extra->field_02;
                p->entries[p->count].cleared = extra->field_04;
                p->count++;
            }
        }
    }

    if (p->count > 40) {
        while (p->count < 48) {
            p->entries[p->count].id = 0xffff;
            p->entries[p->count].srcType = 1;
            p->entries[p->count].dataIdx = (u16)(p->count - 40);
            p->entries[p->count].record = 0xffff;
            p->entries[p->count].cleared = 0;
            p->count++;
        }
    }

    if (p->difficulty == 0) {
        SudokuPuzzleList_SelectIndex(p, 0);
        SudokuPuzzleList_SetAssistMode(p, 1);
    }
}
