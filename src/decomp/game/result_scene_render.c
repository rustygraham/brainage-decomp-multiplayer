#include "game/scene_ids.h"
#include "sdk/nnsys.h"
#include "game/result_scene.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "sdk/hw_regs.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed int s32;



typedef struct {
    s32 v[4];
} Int4;

typedef struct {
    s32 v[3];
} Int3;

typedef struct {
    s32 v[2][4];
} Int2x4;

extern int Locale_GetLanguage(s32 arg);
extern void SpeedRankAnim_Update(void *s);
extern s32 ScoreBoard_GetEntryFormatId(void *s, s32 idx, s32 j);

extern s32 *g_SudokuPuzzleList;
extern s32 g_LastResultMistakes;
extern const Int4 data_020c7608;
extern const Int4 data_020c75f8;
extern const Int3 data_020c75e0;
extern const Int2x4 data_020c7638;
extern const Int2x4 data_020c7618;

void ResultScene_RenderSprites(ResultScene *s) {
    s32 lang = Locale_GetLanguage(-1);

    if (g_AppMode == APP_MODE_WIRELESS && g_PlayMode == PLAY_MODE_VS_CALC) {
        if (s->f_6b4 >= 1) {
            if (s->f_744 >= 0x14 || s->f_6b4 >= 2) {
                SpriteGroup_SelectSprite(s, 1, 0, s->f_6dc + 0x11);
                s->renderX = 0x100000;
                s->renderY = 0x60000;
                SpriteGroup_SubmitSprite(s);
                if (s->f_744 == 0x14 && s->f_6c4 == -1) {
                    Audio_PlaySfx(0x1b);
                }
            }
            if (s->vsRank != -1 && s->vsPlayerCount != -1) {
                if (s->f_744 >= 0x46 || s->f_6b4 >= 2) {
                    s32 l_off = lang * 6;
                    SpriteGroup_SelectSprite(s, 1, 0, s->f_700 + 0x5d + l_off);
                    s->renderX = 0x80000;
                    s->renderY = 0x60000;
                    SpriteGroup_SubmitSprite(s);
                    SpriteGroup_SelectSprite(s, 1, 0, s->f_700 + 0x60 + l_off);
                    s->renderX = 0x80000;
                    s->renderY = 0x60000;
                    SpriteGroup_SubmitSprite(s);
                    if (s->f_ea4 == 0) {
                        Audio_PlaySfx(1);
                        s->f_ea4 = 1;
                    }
                }
            }
        }
        SpriteGroup_SelectSprite(s, 1, 1, (s->vsRank != -1) ? (((s->f_6c4 == 0) ? 1 : 0) + 2) : 10);
        s->renderAnimFlag = 1;
        NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
        s->renderX = 0x100000;
        s->renderY = 0xc0000;
        SpriteGroup_SubmitSprite(s);
    } else {
        s32 x_pos = 0x80000;

        switch (s->sceneId) {
        case 0x10:
        case 0x11:
        case 0x12:
        case 0x20:
        case 0x21:
        case 0x2c:
        case 0x44:
            if (s->f_6b4 >= 1) {
                s32 spr1;
                s32 y1 = 0x60000;
                s32 spr2;
                s32 y2 = y1;
                switch (s->sceneId) {
                case 0x10:
                case 0x11:
                case 0x12:
                    spr1 = s->f_6f0 + 4;
                    break;
                default:
                    spr1 = s->f_6f0 + 6;
                    break;
                }
                spr2 = s->f_6e8 + 9;
                switch (spr1) {
                case 5:
                    switch (spr2) {
                    case 9:
                        y1 = 0x5f000;
                        y2 = y1;
                        break;
                    case 10:
                        y1 = 0x64000;
                        y2 = y1;
                        break;
                    case 11:
                        y1 = 0x70000;
                        y2 = y1;
                        break;
                    }
                    break;
                case 6:
                    switch (spr2) {
                    case 11:
                        y1 = 0x72000;
                        y2 = y1;
                        break;
                    case 12:
                        y1 = 0x74000;
                        y2 = y1;
                        break;
                    }
                    break;
                case 8:
                    switch (spr2) {
                    case 10:
                        y1 = 0x65000;
                        y2 = y1;
                        break;
                    case 11:
                        y1 = 0x70000;
                        y2 = y1;
                        break;
                    case 12:
                        y1 = 0x78000;
                        y2 = y1;
                        break;
                    }
                    break;
                case 0x9a:
                    if (spr2 == 0x9f) {
                        y2 = 0x63000;
                    }
                    break;
                case 0x9b:
                    switch (spr2) {
                    case 0x9f:
                        y1 = 0x5f000;
                        y2 = y1;
                        break;
                    case 0xa0:
                        y1 = 0x66000;
                        y2 = y1;
                        break;
                    case 0xa1:
                        y1 = 0x7a000;
                        y2 = y1;
                        break;
                    }
                    break;
                case 0x9c:
                    switch (spr2) {
                    case 0xa1:
                        y1 = 0x72000;
                        y2 = y1;
                        break;
                    case 0xa2:
                        y1 = 0x74000;
                        y2 = y1;
                        break;
                    }
                    break;
                case 0x9d:
                    if (spr2 == 0x9f) {
                        y2 = 0x65000;
                    }
                    break;
                case 0x9e:
                    switch (spr2) {
                    case 0xa0:
                        y1 = 0x65000;
                        y2 = y1;
                        break;
                    case 0xa1:
                        y1 = 0x7a000;
                        y2 = y1;
                        break;
                    case 0xa2:
                        y1 = 0x7e000;
                        y2 = y1;
                        break;
                    }
                    break;
                }

                if (s->f_744 >= 0x14 || s->f_6b4 >= 2) {
                    SpriteGroup_SelectSprite(s, 0, 0, s->f_6dc);
                    s->renderX = 0x80000;
                    s->renderY = 0x60000;
                    SpriteGroup_SubmitSprite(s);
                    if (s->f_744 == 0x14 && s->f_6c4 == -1) {
                        Audio_PlaySfx(0x1b);
                    }
                }
                if (s->f_744 >= 0x46 || s->f_6b4 >= 2) {
                    SpriteGroup_SelectSprite(s, 0, 0, spr1);
                    s->renderX = 0x80000;
                    s->renderY = y1;
                    SpriteGroup_SubmitSprite(s);
                    if (s->f_744 == 0x46 && s->f_6c4 == -1) {
                        Audio_PlaySfx(0x1b);
                    }
                }
                if (s->f_744 >= 0x78 || s->f_6b4 >= 2) {
                    SpriteGroup_SelectSprite(s, 0, 0, spr2);
                    s->renderX = 0x80000;
                    s->renderY = y2;
                    SpriteGroup_SubmitSprite(s);
                    if (s->f_744 == 0x78 && s->f_6c4 == -1) {
                        Audio_PlaySfx(0x1b);
                    }
                }
                if (s->f_744 >= 0xaa || s->f_6b4 >= 2) {
                    SpriteGroup_SelectSprite(s, 0, 0, s->f_700 + 0xd);
                    s->renderX = 0x80000;
                    s->renderY = 0x60000;
                    SpriteGroup_SubmitSprite(s);
                    if (s->f_ea4 == 0) {
                        if (s->f_748 == 1) {
                            Audio_PlaySfx(s->f_748);
                        } else {
                            Audio_PlaySeq(s->f_748);
                        }
                        s->f_ea4 = 1;
                    }
                    s->f_70c = 1;
                }
            }
            break;

        case 0x7a:
        case 0x7b: {
            s32 mode = 0;
            if (s->sceneId == 0x7a) {
                if (*g_SudokuPuzzleList != 1 || (*g_SudokuPuzzleList == 1 && g_LastResultMistakes == 5)) {
                    mode = 1;
                }
            } else {
                if (g_LastResultMistakes == 5) {
                    mode = 1;
                }
            }

            if (mode != 0) {
                if (s->f_744 >= 0x1e || s->f_6b4 >= 2) {
                    if (g_LastResultMistakes == 0) {
                        SpriteGroup_SelectSprite(s, 0, 0, s->f_700 + 0xd);
                        s->renderX = 0xc0000;
                        s->renderY = 0x60000;
                    } else {
                        SpriteGroup_SelectSprite(s, 0, 0, 0xaf);
                        s->renderX = 0x80000;
                        s->renderY = 0x60000;
                    }
                    SpriteGroup_SubmitSprite(s);
                    if (s->f_ea4 == 0) {
                        if (s->f_748 == 1) {
                            Audio_PlaySfx(s->f_748);
                        } else {
                            Audio_PlaySeq(s->f_748);
                        }
                        s->f_ea4 = 1;
                    }
                    s->f_70c = 1;
                }
                x_pos = 0xc8000;
            } else if (s->f_6b4 >= 1) {
                s32 y = 0x60000;
                switch (s->f_6f0) {
                case 0xb4:
                    switch (s->f_6e8) {
                    case 0xb5:
                        y = 0x6c000;
                        break;
                    case 0xb6:
                        y = 0x74000;
                        break;
                    case 0xb7:
                        y = 0x7c000;
                        break;
                    }
                    break;
                case 0xc4:
                    switch (s->f_6e8) {
                    case 0xc5:
                        y = 0x6e000;
                        break;
                    case 0xc6:
                        y = 0x76000;
                        break;
                    case 0xc7:
                        y = 0x7e000;
                        break;
                    }
                    break;
                }

                if (s->f_744 >= 0x14 || s->f_6b4 >= 2) {
                    SpriteGroup_SelectSprite(s, 0, 0, s->f_6dc);
                    s->renderX = 0x80000;
                    s->renderY = 0x60000;
                    SpriteGroup_SubmitSprite(s);
                    if (s->f_744 == 0x14 && s->f_6c4 == -1) {
                        Audio_PlaySfx(0x1b);
                    }
                }
                if (s->f_744 >= 0x46 || s->f_6b4 >= 2) {
                    SpriteGroup_SelectSprite(s, 0, 0, s->f_6f0);
                    s->renderX = 0x80000;
                    s->renderY = y;
                    SpriteGroup_SubmitSprite(s);
                    if (s->f_744 == 0x46 && s->f_6c4 == -1) {
                        Audio_PlaySfx(0x1b);
                    }
                }
                if (s->f_744 >= 0x78 || s->f_6b4 >= 2) {
                    SpriteGroup_SelectSprite(s, 0, 0, s->f_6e8);
                    s->renderX = 0x80000;
                    s->renderY = y;
                    SpriteGroup_SubmitSprite(s);
                    if (s->f_744 == 0x78 && s->f_6c4 == -1) {
                        Audio_PlaySfx(0x1b);
                    }
                }
                if (s->f_744 >= 0xaa || s->f_6b4 >= 2) {
                    SpriteGroup_SelectSprite(s, 0, 0, s->f_700 + 0xd);
                    s->renderX = 0x80000;
                    s->renderY = 0x60000;
                    SpriteGroup_SubmitSprite(s);
                    if (s->f_ea4 == 0) {
                        if (s->f_748 == 1) {
                            Audio_PlaySfx(s->f_748);
                        } else {
                            Audio_PlaySeq(s->f_748);
                        }
                        s->f_ea4 = 1;
                    }
                    s->f_70c = 1;
                }
            }
            break;
        }

        case 0x47:
        case 0x48: {
            s32 v = g_LastResultScore;
            if (s->f_744 >= 0x1e || s->f_6b4 == 2) {
                s32 base_spr;
                if (v == 5) {
                    base_spr = 0x1f;
                } else if (v > 0) {
                    base_spr = 0x20;
                } else {
                    base_spr = 0x21;
                }
                SpriteGroup_SelectSprite(s, 0, 0, lang * 3 + base_spr);
                s->renderX = 0x80000;
                s->renderY = 0x60000;
                SpriteGroup_SubmitSprite(s);
                if (s->f_ea4 == 0) {
                    if (s->f_748 == 1) {
                        Audio_PlaySfx(s->f_748);
                    } else {
                        Audio_PlaySeq(s->f_748);
                    }
                    s->f_ea4 = 1;
                }
                s->f_70c = 1;
            }
            x_pos = 0xc8000;
            break;
        }

        case 0x2a: {
            s32 v = g_LastResultScore;
            if (s->f_744 >= 0x1e || s->f_6b4 == 2) {
                s32 base_spr;
                if (v == 0x1e) {
                    base_spr = 0x2e;
                } else if (v >= 0xa) {
                    base_spr = 0x2f;
                } else if (v > 0) {
                    base_spr = 0x30;
                } else {
                    base_spr = 0x31;
                }
                SpriteGroup_SelectSprite(s, 0, 0, base_spr + (lang << 2));
                s->renderX = 0x80000;
                s->renderY = 0x60000;
                SpriteGroup_SubmitSprite(s);
                if (s->f_ea4 == 0) {
                    if (s->f_748 == 1) {
                        Audio_PlaySfx(s->f_748);
                    } else {
                        Audio_PlaySeq(s->f_748);
                    }
                    s->f_ea4 = 1;
                }
                s->f_70c = 1;
            }
            x_pos = 0xc8000;
            break;
        }

        case 0x13:
        case 0x1b:
        case 0x1c:
        case 0x1d:
        case 0x27:
        case 0x28:
        case 0x29:
        case 0x31:
            if (s->f_744 >= 0x1e || s->f_6b4 >= 2) {
                SpriteGroup_SelectSprite(s, 0, 0, s->f_700 + 0xd);
                s->renderX = 0xc0000;
                s->renderY = 0x60000;
                SpriteGroup_SubmitSprite(s);
                if (s->f_ea4 == 0) {
                    if (s->f_748 == 1) {
                        Audio_PlaySfx(s->f_748);
                    } else {
                        Audio_PlaySeq(s->f_748);
                    }
                    s->f_ea4 = 1;
                }
                s->f_70c = 1;
            }
            x_pos = 0xc8000;
            break;

        case 0x6e:
            if (s->f_744 >= 0x14 || s->f_6b4 >= 2) {
                SpriteGroup_SelectSprite(s, 0, 0, s->f_6dc);
                s->renderX = 0x70000;
                s->renderY = 0x60000;
                SpriteGroup_SubmitSprite(s);
                if (s->f_744 == 0x14 && s->f_6c4 == -1) {
                    Audio_PlaySfx(0x1b);
                }
            }
            if (s->f_744 >= 0x46 || s->f_6b4 >= 2) {
                s32 base_spr;
                if (g_LastResultScore / 10 >= 10) {
                    base_spr = 0;
                } else {
                    base_spr = 1;
                }
                if (lang == 2 || lang == 3) {
                    base_spr += 2;
                } else if (lang == 4) {
                    base_spr += 4;
                }
                SpriteGroup_SelectSprite(s, 0, 0, base_spr + 0x19);
                s->renderX = 0x80000;
                s->renderY = 0x60000;
                SpriteGroup_SubmitSprite(s);
                if (s->f_ea4 == 0) {
                    if (s->f_748 == 1) {
                        Audio_PlaySfx(s->f_748);
                    } else {
                        Audio_PlaySeq(s->f_748);
                    }
                    s->f_ea4 = 1;
                }
                s->f_70c = 1;
            }
            x_pos = 0xa8000;
            break;

        case 0x2d:
            if (s->f_744 >= 0x14 || s->f_6b4 >= 2) {
                SpriteGroup_SelectSprite(s, 0, 0, s->f_718 + 0x42 + lang * 3);
                s->renderX = 0x80000;
                s->renderY = 0x60000;
                SpriteGroup_SubmitSprite(s);
                if (s->f_744 == 0x14 && s->f_6c4 == -1) {
                    Audio_PlaySfx(0x1b);
                }
            }
            if (s->f_744 >= 0x46 || s->f_6b4 >= 2) {
                SpriteGroup_SelectSprite(s, 0, 0, s->f_720 + 0x51);
                s->renderX = 0x80000;
                s->renderY = 0x60000;
                SpriteGroup_SubmitSprite(s);
                if (s->f_744 == 0x46 && s->f_6c4 == -1) {
                    Audio_PlaySfx(0x1b);
                }
            }
            if (s->f_744 >= 0x78 || s->f_6b4 >= 2) {
                SpriteGroup_SelectSprite(s, 0, 0, s->f_700 + 0x53 + (lang << 1));
                s->renderX = 0x80000;
                s->renderY = 0x60000;
                SpriteGroup_SubmitSprite(s);
                if (s->f_ea4 == 0) {
                    if (s->f_748 == 1) {
                        Audio_PlaySfx(s->f_748);
                    } else {
                        Audio_PlaySeq(s->f_748);
                    }
                    s->f_ea4 = 1;
                }
                s->f_70c = 1;
            }
            break;
        }

        if (s->f_70c != 0 && g_AppMode == APP_MODE_DAILY_TRAINING && s->f_708 != 0) {
            s32 f1 = 0;
            s32 f2 = 0;
            if (s->sceneId == 0x7a) {
                if (g_LastResultMistakes < 5) {
                    switch (s->f_730) {
                    case 0:
                        f1 = 1;
                        break;
                    case 1:
                        f2 = 1;
                        break;
                    }
                }
            } else {
                if (s->scoreBoard.pages[0].placedRank == 1) {
                    f1 = 1;
                }
                f2 = (s->scoreBoard.pages[1].placedRank == 1) ? 1 : 0;
            }

            if (f1 != 0) {
                s32 idx = (s->f_6d0 / 6) % 4;
                Int4 t1 = data_020c7608;
                SpriteGroup_SelectSprite(s, 0, 0, 0x7c);
                s->renderX = x_pos;
                s->renderY = 0x60000;
                s->renderAlpha = t1.v[idx];
                SpriteGroup_SubmitSprite(s);
            } else if (f2 != 0) {
                s32 idx = (s->f_6d0 / 6) % 4;
                Int4 t2 = data_020c75f8;
                SpriteGroup_SelectSprite(s, 0, 0, 0x7b);
                s->renderX = x_pos;
                s->renderY = 0x60000;
                s->renderAlpha = t2.v[idx];
                SpriteGroup_SubmitSprite(s);
            }
        }

        if (s->showingAdvice != 0) {
            SpriteGroup_SelectSprite(s, 1, 1, (s->f_6c4 == 0) ? 3 : 2);
            s->renderX = 0x100000;
            s->renderY = 0xc0000;
            s->renderAnimFlag = 1;
            NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
            SpriteGroup_SubmitSprite(s);
            SpeedRankAnim_Update(s->sub_798);
        } else {
            SpriteGroup_SelectSprite(s, 1, 0, ((s->f_6c4 == 0) ? 1 : 0) + 0x8d);
            s->renderX = 0x100000;
            s->renderY = 0xc0000;
            s->renderAnimFlag = 1;
            NNS_G2dSetCellAnimationCurrentFrame(s->renderInst, 0x1000);
            SpriteGroup_SubmitSprite(s);

            if (s->f_70c != 0 && g_AppMode != APP_MODE_QUICK_PLAY) {
                Int3 bases = data_020c75e0;
                Int2x4 c1;
                Int2x4 c2;
                Int2x4 tbl1;
                Int2x4 tbl2;
                s32 i;
                s32 off;
                REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1300;
                tbl1 = data_020c7638;
                tbl2 = data_020c7618;

                for (i = 0, off = 0; i < 3; off += 0x3c, i++) {
                    s32 b;
                    s32 xp;
                    if (s->f_734[i] != 0) {
                        b = bases.v[i];
                        SpriteGroup_SelectSprite(s, 1, 0, b + 1 - bases.v[0]);
                        xp = (0x80 - off) << 12;
                        s->renderX = xp;
                        s->renderY = 0x60000;
                        if (s->f_70c != 0 && s->f_708 != 0 && i + 1 == s->f_728) {
                            c1 = tbl1;
                            s->renderAlpha = c1.v[(s->scoreBoard.pages[0].placedRank == 1) ? 1 : 0][(s->f_6d0 / 6) % 4];
                        }
                        SpriteGroup_SubmitSprite(s);
                        SpriteGroup_SelectSprite(s, 1, 0, b + 0x2d - bases.v[0]);
                        s->renderX = xp;
                        s->renderY = 0x60000;
                        SpriteGroup_SubmitSprite(s);
                    } else {
                        if (i < s->f_724) {
                            b = bases.v[i];
                            SpriteGroup_SelectSprite(s, 1, 0, b);
                            xp = (0x80 - off) << 12;
                            s->renderX = xp;
                            s->renderY = 0x60000;
                            if (s->f_70c != 0 && s->f_708 != 0 && i + 1 == s->f_728) {
                                c2 = tbl2;
                                s->renderAlpha = c2.v[(s->scoreBoard.pages[0].placedRank == 1) ? 1 : 0][(s->f_6d0 / 6) % 4];
                            }
                            SpriteGroup_SubmitSprite(s);
                            SpriteGroup_SelectSprite(s, 1, 0, ScoreBoard_GetEntryFormatId(&s->scoreBoard, s->f_740, i));
                            s->renderX = xp;
                            s->renderY = 0x60000;
                            SpriteGroup_SubmitSprite(s);
                        } else {
                            if (i == 0) {
                                b = 0x8a;
                            } else if (i == 1) {
                                b = 0x8b;
                            } else {
                                b = 0x8c;
                            }
                        }
                        SpriteGroup_SelectSprite(s, 1, 0, b);
                        s->renderX = (0x80 - off) << 12;
                        s->renderY = 0x60000;
                        SpriteGroup_SubmitSprite(s);
                    }
                }

                SpriteGroup_SelectSprite(s, 1, 0, (s->f_740 != 0) ? 0x92 : 0x91);
                s->renderX = 0x100000;
                s->renderY = 0;
                SpriteGroup_SubmitSprite(s);

                SpriteGroup_SelectSprite(s, 1, 0, (s->f_740 == 0) ? 0x94 : 0x93);
                s->renderX = 0x100000;
                s->renderY = 0x31000;
                SpriteGroup_SubmitSprite(s);

                if (s->f_740 == 0) {
                    SpriteGroup_SelectSprite(s, 1, 0, 0x95);
                    s->renderX = 0x80000;
                    s->renderY = 0x60000;
                    SpriteGroup_SubmitSprite(s);
                }
            }
        }
    }

    s->f_744++;
    SpriteGroup_FlushPanel(s, 0);
    SpriteGroup_FlushPanel(s, 1);
}
