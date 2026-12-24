#include "game/scene_ids.h"
#include "sdk/nnsys.h"
#include "game/engine.h"
#include "game/ui_framework.h"
#include "sdk/hw_regs.h"
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef signed int s32;

typedef struct {
    u8 pad0[0x708];
    s32 f708;
} Sub6E8;

typedef struct {
    u8 pad0[0x250];
    void *f250;
    s32 f254;
    s32 f258;
    s32 f25c;
    s32 f260;
    s32 f264;
    s32 f268;
    u8 pad26c[0x284 - 0x26c];
    s32 f284;
    u8 pad288[0x6b4 - 0x288];
    s32 f6b4;
    s32 f6b8;
    s32 f6bc;
    s32 f6c0;
    s32 f6c4;
    u8 pad6c8[0x6d0 - 0x6c8];
    s32 f6d0;
    s32 f6d4;
    s32 f6d8;
    u8 pad6dc[0x6e8 - 0x6dc];
    Sub6E8 *f6e8;
    s32 f6ec;
    s32 f6f0;
    s32 f6f4;
    s32 f6f8;
    u8 pad6fc[0x708 - 0x6fc];
    s32 f708;
    s32 f70c;
    s32 f710;
    u8 pad714[0x71c - 0x714];
    s32 f71c;
    u8 pad720[0x77c - 0x720];
    s32 f77c;
    s32 f780;
    s32 f784;
    s32 f788;
    const u8 *f78c;
    u8 pad790[0xe9c - 0x790];
    void *fe9c;
    s32 fea0;
} GameScene5AFEC;

extern int Locale_GetLanguage(int a);
extern void KawashimaScene_BlitLargeDigit(int digit, const u8 *src, u8 *dst, int blankZero);
extern void ResultGraph_RenderSprites(void *s);
extern void SpeedRankAnim_Update(void *s);
extern void MenuPatch_DrawWirelessMenu(int pressedIdx, int forceRedraw);

static inline void Scene_SetActive(GameScene5AFEC *self, int active) {
    self->f268 = active;
    if (active) {
        NNS_G2dSetCellAnimationCurrentFrame(self->f250, 0x1000);
    }
}

typedef struct {
    s32 a[4];
} Arr4;

typedef struct {
    s32 a[5][2];
} Arr5x2;

extern s32 g_KawashimaHostSpecialFlag;
extern const Arr4 data_020c6c94;
extern s32 g_CheckSessionStateFlag;
extern const Arr5x2 data_020c6d64;
extern const Arr5x2 data_020c6d3c;

void KawashimaScene_RenderSprites(GameScene5AFEC *self) {
    u32 var_00;
    s32 var_04;
    s32 var_08;
    s32 var_0c;
    s32 var_10;
    s32 flag_r7;
    s32 var_14;
    s32 var_18;
    s32 arr_38[4];
    s32 arr_48[4];
    s32 arr_58[4];
    s32 lang;
    s32 i;
    s32 k;

    var_04 = self->f6c4;
    flag_r7 = 0;
    var_00 = 5;
    var_14 = 0;
    var_18 = 0;
    lang = Locale_GetLanguage(-1);

    switch (self->fea0) {
    case 3:
        arr_58[0] = 0xad;
        arr_58[1] = 0xdc;
        arr_58[2] = 0x2f;
        arr_58[3] = 0x6e;
        var_10 = 4;
        flag_r7 = 1;
        break;
    case 4:
        var_08 = 0xe4;
        var_0c = 0x4a;
        var_10 = 3;
        var_00 = 4;
        break;
    case 9:
        /* V2-M3: Native DS Online Lobby owns Sub BG2/BG3; skip dead Download Play sprites */
        var_10 = 0;
        break;
    case 12:
        if (self->f6bc == 3) {
            REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1100;
        } else {
            REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | 0x1300;
            SpriteGroup_SelectSprite(self, 1, 0, 0x10);
            self->f258 = 0x80000;
            self->f25c = 0x60000;
            self->f284 = 1;
            SpriteGroup_SubmitSprite(self);
        }
        var_10 = 0;
        break;
    case 10:
    case 11:
    case 13:
    case 0x41:
    case 0x57:
    case 0x5a:
    case 0x62:
    case 0x63:
    case 0x64:
    case 0x67:
    case 0x78:
    case 0x7e:
    case 0x89:
    case 0x8a:
    case 0x8b:
        var_10 = 0;
        break;
    case 0x42:
    case 0x5b:
    case 0x5c:
    case 0x65:
    case 0x80:
    case 0x81:
    case 0x82:
    case 0x83:
    case 0x84:
        if (self->f6bc == 1) {
            if (self->fea0 == 0x42) {
                SpriteGroup_SelectSprite(self, 1, 0, self->f6c4 == 0 ? (self->f6d4 != 0 ? 0x1e : 0x1f) : 0x1d);
            } else if (self->fea0 == 0x80 || self->fea0 == 0x81) {
                SpriteGroup_SelectSprite(self, 1, 0, self->f6c4 == 0 ? (self->f6d4 != 0 ? 1 : 0) : 0);
            } else if (self->fea0 == 0x82 || self->fea0 == 0x83) {
                SpriteGroup_SelectSprite(self, 1, 0, self->f6c4 == 0 ? (self->f6d4 != 0 ? 5 : 4) : 4);
            } else if (self->fea0 == 0x84) {
                SpriteGroup_SelectSprite(self, 1, 0, self->f6c4 == 0 ? (self->f6d4 != 0 ? 10 : 9) : 9);
            } else {
                SpriteGroup_SelectSprite(self, 1, 0, self->f6c4 == 0 ? (self->f6d4 != 0 ? 0x18 : 0x19) : 0x17);
            }
            self->f258 = 0x90000;
            self->f25c = 0x60000;
            Scene_SetActive(self, self->f6c4 == 0);
            SpriteGroup_SubmitSprite(self);
            if (self->fea0 == 0x42) {
                SpriteGroup_SelectSprite(self, 1, 0, self->f6c4 == 1 ? (self->f6d4 != 0 ? 0x21 : 0x22) : 0x20);
            } else if (self->fea0 == 0x80 || self->fea0 == 0x81) {
                SpriteGroup_SelectSprite(self, 1, 0, self->f6c4 == 1 ? (self->f6d4 != 0 ? 3 : 2) : 2);
            } else if (self->fea0 == 0x82 || self->fea0 == 0x83) {
                SpriteGroup_SelectSprite(self, 1, 0, self->f6c4 == 1 ? (self->f6d4 != 0 ? 7 : 6) : 6);
            } else if (self->fea0 == 0x84) {
                SpriteGroup_SelectSprite(self, 1, 0, self->f6c4 == 1 ? (self->f6d4 != 0 ? 13 : 12) : 12);
            } else {
                SpriteGroup_SelectSprite(self, 1, 0, self->f6c4 == 1 ? (self->f6d4 != 0 ? 0x1b : 0x1c) : 0x1a);
            }
            self->f258 = 0x50000;
            self->f25c = 0x60000;
            Scene_SetActive(self, self->f6c4 == 1);
            SpriteGroup_SubmitSprite(self);
        }
        var_10 = 0;
        break;
    case 0x5d:
        if (self->f6bc > 0) {
            SpriteGroup_SelectSprite(self, 1, 0, self->f6c4 == 0 ? (self->f6d4 != 0 ? 0x15 : 0x16) : 0x14);
            self->f258 = 0x80000;
            self->f25c = 0x60000;
            Scene_SetActive(self, self->f6c4 == 0);
            SpriteGroup_SubmitSprite(self);
        }
        var_10 = 0;
        break;
    case 0x69:
        if (self->f6bc > 0) {
            SpriteGroup_SelectSprite(self, 1, 0, self->f6c4 == 0 ? (self->f6d4 != 0 ? 0x13 : 0x14) : 0x12);
            self->f258 = 0x80000;
            self->f25c = 0x60000;
            Scene_SetActive(self, self->f6c4 == 0);
            SpriteGroup_SubmitSprite(self);
        }
        var_10 = 0;
        break;
    case 0x4f:
        ResultGraph_RenderSprites(self->fe9c);
        var_10 = 0;
        break;
    case 0x50:
        var_10 = 0;
        break;
    case 0x66:
    case 0x6a:
        var_10 = 0;
        break;
    case 0x51:
    case 0x52:
    case 0x53:
    case 0x54:
    case 0x55:
    case 0x56:
        SpeedRankAnim_Update((u8 *)self + 0x794);
        var_10 = 0;
        break;
    case 5:
    case 7:
        switch (self->fea0) {
        case 5:
            SpriteGroup_SelectSprite(self, 1, 0, self->f6c4 == 0 ? (self->f6d4 != 0 ? 4 : 5) : 3);
            break;
        case 7:
            SpriteGroup_SelectSprite(self, 1, 0, self->f6c4 == 0 ? (self->f6d4 != 0 ? 7 : 8) : 6);
            break;
        }
        self->f258 = 0x80000;
        self->f25c = 0x60000;
        Scene_SetActive(self, self->f6c4 == 0);
        SpriteGroup_SubmitSprite(self);
        var_10 = 0;
        break;
    case 0x68:
        if (self->f6f4 != 0 && self->f710 > 0) {
            SpriteGroup_SelectSprite(self, 1, 0, 0x29);
            self->f258 = 0x100000;
            self->f25c = 0xc0000;
            self->f268 = 1;
            NNS_G2dSetCellAnimationCurrentFrame(self->f250, 0x1000);
            SpriteGroup_SubmitSprite(self);
            SpriteGroup_SelectSprite(self, 1, 0, 0x2a);
            self->f258 = 0x80000;
            self->f25c = 0x60000;
            self->f268 = 1;
            NNS_G2dSetCellAnimationCurrentFrame(self->f250, 0x1000);
            SpriteGroup_SubmitSprite(self);
        }
        var_10 = 0;
        break;
    case 14:
    case 15:
        if ((self->fea0 == 14 && self->f6f0 == 0) || (self->fea0 == 15 && self->f6bc <= 1)) {
            s32 base = lang << 2;
            s32 off = (self->fea0 == 14) ? 0 : 1;
            SpriteGroup_SelectSprite(self, 1, 0, base + off);
            self->f258 = 0x80000;
            self->f25c = 0x60000;
            SpriteGroup_SubmitSprite(self);
            if (self->f6f8 != 0 && (self->f6d0 >= 80 || self->f6b4 >= 2)) {
                SpriteGroup_SelectSprite(self, 1, 0, base + 2 + off);
                self->f258 = 0x80000;
                self->f25c = 0x60000;
                SpriteGroup_SubmitSprite(self);
                if (self->f71c == 0) {
                    Audio_PlaySfx(0x11);
                    self->f71c = 1;
                }
            }
        } else if (self->fea0 == 14) {
            ResultGraph_RenderSprites(self->fe9c);
        }
        if (self->fea0 == 15 && self->f6f4 != 0 && self->f710 > 0) {
            SpriteGroup_SelectSprite(self, 1, 2, 0x29);
            self->f258 = 0x100000;
            self->f25c = 0xc0000;
            self->f268 = 1;
            NNS_G2dSetCellAnimationCurrentFrame(self->f250, 0x1000);
            SpriteGroup_SubmitSprite(self);
            SpriteGroup_SelectSprite(self, 1, 2, 0x2a);
            self->f258 = 0x80000;
            self->f25c = 0x60000;
            self->f268 = 1;
            NNS_G2dSetCellAnimationCurrentFrame(self->f250, 0x1000);
            SpriteGroup_SubmitSprite(self);
        }
        var_10 = 0;
        break;
    case 8:
        /* V2-M4.5: Suppress legacy OAM card; render clean 2-line title + 3 uniform buttons on Sub BG3 */
        var_10 = 0;
        MenuPatch_DrawWirelessMenu(var_04, 0);
        break;
    }

    i = 0;
    k = 0;
    if (var_10 > 0) {
        Arr4 arr_68 = data_020c6c94;
        for (; i < var_10; i++) {
            s32 idx = (self->fea0 == 3) ? arr_68.a[i] : i;
            arr_48[idx] = 0;
            if (var_04 == idx) {
                if (var_00 == 4) {
                    arr_38[idx] = 0;
                } else if (self->f6d4 != 0) {
                    arr_38[idx] = 0;
                } else {
                    arr_38[idx] = 1;
                }
            } else {
                arr_38[idx] = 0;
                if (var_04 != -1 && var_04 != self->f708 && self->f6d8 != 0) {
                    arr_48[idx] = Math_MaxInt((self->f6d8 - ((1 - k) << 5)) << 12, 0);
                    k++;
                }
            }
        }
    }

    {
        s32 i2;
        for (i2 = 0; i2 < var_10; i2++) {
            s32 xPos = (var_08 - i2 * var_0c) << 12;
            s32 yPos = flag_r7 ? (arr_48[i2] + 0x60000) : 0x60000;
            if (flag_r7) {
                xPos = arr_58[i2] << 12;
            }
            if (var_04 == i2) {
                SpriteGroup_SelectSprite(self, 1, 0, var_00 * i2 + 3 + arr_38[i2]);
                self->f258 = xPos;
                self->f25c = yPos;
                self->f268 = 1;
                NNS_G2dSetCellAnimationCurrentFrame(self->f250, 0x1000);
                SpriteGroup_SubmitSprite(self);
            } else {
                s32 j;
                s32 tile = var_00 * i2;
                for (j = 0; j < 3; j++) {
                    if (!flag_r7 || (flag_r7 && arr_48[i2] < ((3 - j) << 18))) {
                        SpriteGroup_SelectSprite(self, 1, 0, tile);
                        self->f258 = xPos;
                        self->f25c = yPos;
                        SpriteGroup_SubmitSprite(self);
                    }
                    tile++;
                }
            }
        }
    }

    switch (self->fea0) {
    case 4:
    case 8:
        if (self->f70c != -1) {
            var_14 = 1;
        }
        SpriteGroup_SelectSprite(self, 1, 1, self->f6c4 == self->f708 ? 7 : 6);
        self->f258 = 0x100000;
        self->f25c = 0;
        SpriteGroup_SubmitSprite(self);
        break;
    case 5:
    case 7:
    case 11:
    case 13:
        SpriteGroup_SelectSprite(self, 1, 1, self->f6c4 == self->f708 ? 1 : 0);
        self->f258 = 0x100000;
        self->f25c = 0;
        SpriteGroup_SubmitSprite(self);
        break;
    case 9:
    case 12:
        if (self->f6bc >= 2) {
            var_18 = 1;
        } else {
            var_14 = 1;
        }
        SpriteGroup_SelectSprite(self, 1, 1, self->f6c4 == self->f708 ? 1 : 0);
        self->f258 = 0x100000;
        self->f25c = 0;
        SpriteGroup_SubmitSprite(self);
        break;
    case 14:
    case 0x66:
    case 0x67:
    case 0x6a:
        if (self->f6f0 == 0) {
            switch ((s32)(self->f6e8->f708 == 4)) {
            default:
                var_18 = 1;
                break;
            case 0:
                var_14 = 1;
                break;
            }
            if (self->fea0 == 0x67) {
                SpriteGroup_SelectSprite(self, 1, 1, self->f6c4 == self->f708 ? 1 : 0);
                self->f258 = 0x100000;
                self->f25c = 0;
                SpriteGroup_SubmitSprite(self);
            }
        }
        break;
    case 0x62:
        switch ((s32)(self->f6e8->f708 == 4)) {
        default:
            var_18 = 1;
            break;
        case 0:
            var_14 = 1;
            break;
        }
        break;
    case 15:
    case 0x68:
        if (self->fea0 == 15 && self->f6bc <= 1) {
            switch ((s32)(self->f6e8->f708 == 4)) {
            default:
                var_18 = 1;
                break;
            case 0:
                var_14 = 1;
                break;
            }
        } else {
            switch ((s32)(self->f6e8->f708 == 4)) {
            default:
                SpriteGroup_SelectSprite(self, 1, 1, self->f6c4 == self->f70c ? 7 : 6);
                self->f258 = 0x100000;
                self->f25c = 0x78000;
                self->f268 = 1;
                NNS_G2dSetCellAnimationCurrentFrame(self->f250, 0x1000);
                SpriteGroup_SubmitSprite(self);
                break;
            case 0:
                var_14 = 1;
                break;
            }
        }
        break;
    case 0x50:
    case 0x57:
    case 0x78:
    case 0x89:
    case 0x8a:
    case 0x8b:
        switch ((s32)(self->f6e8->f708 == 4)) {
        default:
            var_18 = 1;
            break;
        case 0:
            var_14 = 1;
            break;
        }
        switch (self->fea0) {
        case 0x50:
        case 0x89:
        case 0x8a:
        case 0x8b:
            break;
        default:
            SpriteGroup_SelectSprite(self, 1, 1, self->f6c4 == self->f708 ? 1 : 0);
            self->f258 = 0x100000;
            self->f25c = 0;
            SpriteGroup_SubmitSprite(self);
            break;
        }
        break;
    case 0x42:
    case 0x5a:
    case 0x5b:
    case 0x5c:
    case 0x5d:
    case 0x64:
    case 0x65:
    case 0x69:
    case 0x7e:
    case 0x80:
    case 0x81:
    case 0x82:
    case 0x83:
    case 0x84: {
        s32 v3 = -1;
        s32 v4 = -1;
        switch (self->fea0) {
        case 0x5a:
        case 0x64:
        case 0x7e:
            v4 = self->f708;
            v3 = 0;
            break;
        case 0x5b:
        case 0x5c:
        case 0x65:
        case 0x80:
            v4 = self->f708;
            v3 = 2;
            break;
        case 0x42:
        case 0x81:
        case 0x82:
        case 0x83:
        case 0x84:
            v4 = self->f708;
            v3 = -1;
            break;
        case 0x5d:
            v3 = 1;
            break;
        case 0x69:
            v4 = 2;
            if (lang != 4) {
                v3 = self->f70c;
            }
            break;
        }
        if (v3 != -1) {
            switch ((s32)(self->f6e8->f708 == 1)) {
            case 0:
                if (self->f6c0 == 0) {
                    goto v3_not_1;
                }
                /* fallthrough */
            default:
                SpriteGroup_SelectSprite(self, 1, 1, self->f6c4 == v3 ? 5 : 4);
                break;
            v3_not_1:
                if (self->fea0 == 0x64) {
                    switch ((s32)(self->f6e8->f708 == 4)) {
                    default:
                        SpriteGroup_SelectSprite(self, 1, 1, self->f6c4 == v3 ? 3 : 2);
                        break;
                    case 0:
                        SpriteGroup_SelectSprite(self, 1, 1, 11);
                        break;
                    }
                } else {
                    SpriteGroup_SelectSprite(self, 1, 1, 11);
                }
                break;
            }
            self->f268 = 1;
            NNS_G2dSetCellAnimationCurrentFrame(self->f250, 0x1000);
            self->f258 = 0x100000;
            self->f25c = 0xc0000;
            SpriteGroup_SubmitSprite(self);
        }
        if (v4 != -1) {
            if (self->fea0 == 0x5a) {
                SpriteGroup_SelectSprite(self, 1, 1, self->f6c4 == v4 ? 7 : 6);
            } else {
                SpriteGroup_SelectSprite(self, 1, 1, self->f6c4 == v4 ? 1 : 0);
            }
            self->f258 = 0x100000;
            self->f25c = 0;
            SpriteGroup_SubmitSprite(self);
        }
        break;
    }
    case 0x41:
        if (self->f6f4 != 0) {
            SpriteGroup_SelectSprite(self, 1, 0, 0x17);
            self->f258 = 0x100000;
            self->f25c = 0xc0000;
            self->f268 = 1;
            NNS_G2dSetCellAnimationCurrentFrame(self->f250, 0x1000);
            SpriteGroup_SubmitSprite(self);
            SpriteGroup_SelectSprite(self, 1, 0, 0x18);
            self->f258 = 0x80000;
            self->f25c = 0x60000;
            self->f268 = 1;
            NNS_G2dSetCellAnimationCurrentFrame(self->f250, 0x1000);
            self->f284 = 1;
            SpriteGroup_SubmitSprite(self);
        } else if (self->f6bc < 2 && self->f710 > 0) {
            SpriteGroup_SelectSprite(self, 1, 0, 0x29);
            self->f258 = 0x100000;
            self->f25c = 0xc0000;
            self->f268 = 1;
            NNS_G2dSetCellAnimationCurrentFrame(self->f250, 0x1000);
            SpriteGroup_SubmitSprite(self);
            SpriteGroup_SelectSprite(self, 1, 0, 0x2a);
            self->f258 = 0x80000;
            self->f25c = 0x60000;
            self->f268 = 1;
            NNS_G2dSetCellAnimationCurrentFrame(self->f250, 0x1000);
            SpriteGroup_SubmitSprite(self);
        }
        switch ((s32)(self->f6e8->f708 == 4)) {
        default:
            SpriteGroup_SelectSprite(
                self, 1, 1,
                (self->f6bc == 2 || self->f6bc == 3)
                    ? ((self->f6c0 != 0 && self->f6c4 == self->f70c) ? 3 : 10)
                    : (self->f6c4 == self->f70c ? 3 : 2));
            self->f268 = 1;
            NNS_G2dSetCellAnimationCurrentFrame(self->f250, 0x1000);
            self->f258 = 0x100000;
            self->f25c = 0xc0000;
            SpriteGroup_SubmitSprite(self);
            break;
        case 0:
            var_14 = 1;
            break;
        }
        if (g_AppMode == APP_MODE_DAILY_TRAINING && g_PlayMode == PLAY_MODE_BRAIN_AGE_CHECK && g_BrainAgeCheckStep >= 1 && g_CheckSessionStateFlag == 0) {
            SpriteGroup_SelectSprite(self, 1, 1, self->f6c4 == self->f708 ? 7 : 6);
        } else {
            SpriteGroup_SelectSprite(self, 1, 1, self->f6c4 == self->f708 ? 1 : 0);
        }
        self->f258 = 0x100000;
        self->f25c = 0;
        SpriteGroup_SubmitSprite(self);
        if (self->f6bc == 2) {
            if (g_PlayMode == PLAY_MODE_TRAINING || g_PlayMode == PLAY_MODE_QUICK_CALC) {
                SpriteGroup_SelectSprite(self, 1, 0, (self->f6c4 == 2 || self->f6c4 == 200) ? (self->f6d4 != 0 ? 0x13 : 0x14) : 0x12);
            } else if (g_PlayMode == PLAY_MODE_FIRST_CHECK) {
                SpriteGroup_SelectSprite(self, 1, 0, self->f6c4 == 2 ? (self->f6d4 != 0 ? 0x28 : 0x16) : 0x27);
            } else {
                SpriteGroup_SelectSprite(self, 1, 0, self->f6c4 == 2 ? (self->f6d4 != 0 ? 0x16 : 0x17) : 0x15);
            }
            self->f258 = 0x80000;
            self->f25c = 0x60000;
            Scene_SetActive(self, self->f6c4 == 2 || self->f6c4 == 200);
            SpriteGroup_SubmitSprite(self);
        } else if (self->f6bc == 3) {
            SpriteGroup_SelectSprite(self, 1, 2, (self->f6c4 == 2 && self->f6d4 != 0) ? 1 : 0);
            self->f258 = 0x90000;
            self->f25c = 0x60000;
            self->f268 = 1;
            NNS_G2dSetCellAnimationCurrentFrame(self->f250, 0x1000);
            SpriteGroup_SubmitSprite(self);
            SpriteGroup_SelectSprite(self, 1, 2, (self->f6c4 == 3 && self->f6d4 != 0) ? 3 : 2);
            self->f258 = 0x50000;
            self->f25c = 0x60000;
            self->f268 = 1;
            NNS_G2dSetCellAnimationCurrentFrame(self->f250, 0x1000);
            SpriteGroup_SubmitSprite(self);
        }
        break;
    case 0x63:
        break;
    }

    if (var_14 != 0) {
        switch ((s32)(self->f6e8->f708 == 1)) {
        case 0:
            if (self->f6c0 == 0) {
                goto var14_not_1;
            }
            /* fallthrough */
        default:
            SpriteGroup_SelectSprite(self, 1, 1, self->f6c4 == self->f70c ? 5 : 4);
            break;
        var14_not_1:
            SpriteGroup_SelectSprite(self, 1, 1, 11);
            break;
        }
        self->f268 = 1;
        NNS_G2dSetCellAnimationCurrentFrame(self->f250, 0x1000);
        self->f258 = 0x100000;
        self->f25c = 0xc0000;
        SpriteGroup_SubmitSprite(self);
    }

    if (var_18 != 0) {
        SpriteGroup_SelectSprite(self, 1, 1, self->f6c4 == self->f70c ? 3 : 2);
        self->f258 = 0x100000;
        self->f25c = 0xc0000;
        self->f268 = 1;
        NNS_G2dSetCellAnimationCurrentFrame(self->f250, 0x1000);
        SpriteGroup_SubmitSprite(self);
    }

    if (self->fea0 == 0x41 && self->f6f4 == 0 && self->f6bc < 2) {
        s32 v3 = 1;
        s32 v4 = 1;
        switch (g_LastGameSceneId) {
        case 0x10:
            break;
        case 0x47:
            v3 = 5;
            break;
        case 0x6e:
            v3 = 2;
            break;
        case 0x2c:
            v3 = 3;
            break;
        case 0x2d:
            v3 = (self->f6bc == 0) ? 6 : 7;
            break;
        case 0x44:
            v3 = 4;
            break;
        case 0x13:
            v3 = 8;
            break;
        case 0x20:
        case 0x21:
            SpriteGroup_SelectSprite(self, v3, 0, 0x10);
            {
                Arr5x2 arr_78 = data_020c6d64;
                self->f258 = self->f780 + arr_78.a[lang][0];
                self->f25c = arr_78.a[lang][1];
                self->f284 = v4;
                SpriteGroup_SubmitSprite(self);
                v3 = 9;
            }
            break;
        case 0x2a:
            v3 = (self->f6bc <= 0) ? 10 : 11;
            break;
        case 0x1b:
        case 0x1c:
        case 0x1d:
            if (self->f6bc <= 0) {
                v3 = 12;
            } else {
                v4 = 0;
                v3 = -1;
            }
            break;
        case 0x28:
        case 0x29:
            SpriteGroup_SelectSprite(self, v3, 0, 0x11);
            {
                Arr5x2 arr_a0 = data_020c6d3c;
                self->f258 = self->f77c + arr_a0.a[lang][0];
                self->f25c = arr_a0.a[lang][1];
                self->f284 = v4;
                SpriteGroup_SubmitSprite(self);
                v3 = 14;
            }
            break;
        case 0x27:
            v3 = 13;
            break;
        case 0x31:
            v3 = 15;
            break;
        }
        if (v3 >= 0) {
            if (g_IsLeftHanded != 0) {
                v3 += 0x17;
            }
            SpriteGroup_SelectSprite(self, 1, 0, v3);
            self->f258 = 0x80000;
            self->f25c = 0x60000;
            self->f284 = 1;
            SpriteGroup_SubmitSprite(self);
        }
        if (v4 != 0) {
            switch (g_LastGameSceneId) {
            case 0x13:
            case 0x1c:
            case 0x1d:
                SpriteGroup_SelectSprite(self, 1, 0, g_IsLeftHanded != 0 ? 0x2c : 0x2b);
                break;
            default:
                SpriteGroup_SelectSprite(self, 1, 0, 0);
                break;
            }
            self->f258 = 0x80000;
            self->f25c = 0x60000;
            self->f284 = 1;
            SpriteGroup_SubmitSprite(self);
        }
    }

    if (self->f6f0 == 0) {
        SpriteGroup_FlushPanel(self, 1);
    }
}