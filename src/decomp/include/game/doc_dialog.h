#ifndef BRAINAGE_GAME_DOC_DIALOG_H
#define BRAINAGE_GAME_DOC_DIALOG_H

/* Canonical Wave 7 struct layout for DocDialog (Dr. Kawashima dialogue box).
 * Merged verified byte offsets from doc_dialog.c, game_select_update.c,
 * drawing_quiz_update.c, birthday_entry_update.c, profile_select_update.c,
 * and interview_scene.c. Uses standard C built-in types to avoid clashes.
 */

#ifdef __cplusplus
extern "C" {
#endif

struct TextBox;
struct BmgFile;

typedef struct DocDialog {
    unsigned char renderGroup[0x250]; /* +0x000 */
    void *renderInst;                 /* +0x250 */
    int pad_254;                      /* +0x254 */
    int renderX;                      /* +0x258 */
    int renderY;                      /* +0x25c */
    unsigned char pad_260[8];         /* +0x260 */
    int renderAnimFlag;               /* +0x268 */
    unsigned char pad_26c[0x14];      /* +0x26c */
    int renderPal;                    /* +0x280 */
    int renderPrio;                   /* +0x284 */
    unsigned char pad_288[8];         /* +0x288 */
    unsigned char btnMgr[0x420];      /* +0x290 */
    int f6b0;                         /* +0x6b0 */
    int state;                        /* +0x6b4 */
    int f6b8;                         /* +0x6b8 */
    int f6bc;                         /* +0x6bc */
    int f6c0;                         /* +0x6c0 */
    int f6c4;                         /* +0x6c4 */
    int pad_6c8;                      /* +0x6c8 */
    int f6cc;                         /* +0x6cc */
    int msgQueue[8];                  /* +0x6d0 (0x20 bytes -> 0x6f0) */
    int f6f0;                         /* +0x6f0 */
    int f6f4;                         /* +0x6f4 */
    int f6f8;                         /* +0x6f8 */
    int f6fc;                         /* +0x6fc */
    int f700;                         /* +0x700 */
    int f704;                         /* +0x704 */
    int textState;                    /* +0x708 (0=typing, 1=wait_page, 2=fade_page, 3=fade_clear, 4=done) */
    int f70c;                         /* +0x70c */
    int f710;                         /* +0x710 */
    int f714;                         /* +0x714 */
    int f718;                         /* +0x718 */
    int f71c;                         /* +0x71c */
    int f720;                         /* +0x720 */
    int f724;                         /* +0x724 */
    int f728;                         /* +0x728 */
    int f72c;                         /* +0x72c */
    int f730;                         /* +0x730 */
    int f734;                         /* +0x734 */
    int pageIdx;                      /* +0x738 */
    int f73c;                         /* +0x73c */
    int kawashimaAnim;                /* +0x740 */
    int f744;                         /* +0x744 */
    int highlightPos;                 /* +0x748 */
    int diagramStep;                  /* +0x74c */
    const char *strArgs[9];           /* +0x750 (0x24 bytes -> 0x774) */
    char numBufs[9][16];              /* +0x774 (0x90 bytes -> 0x804) */
    int birthdayMode;                 /* +0x804 */
    int birthdayDigits[7];            /* +0x808 (0x1c bytes -> 0x824) */
    int f824;                         /* +0x824 */
    int f828;                         /* +0x828 */
    int showBubble;                   /* +0x82c */
    int showBirthdayPreview;          /* +0x830 */
    int f834;                         /* +0x834 */
    void *f838;                       /* +0x838 */
    void *f83c;                       /* +0x83c */
    int f840;                         /* +0x840 */
    int f844;                         /* +0x844 */
    int f848;                         /* +0x848 */
    int f84c;                         /* +0x84c */
    void *kawashima3D;                /* +0x850 */
    int kawashimaLight;               /* +0x854 */
    struct TextBox *textScroll;       /* +0x858 */
    struct BmgFile *bmg;              /* +0x85c */
} DocDialog; /* size: 0x860 */

/* DocDialog core API */
extern void DocDialog_Init(DocDialog *s);
extern void DocDialog_Update(DocDialog *s);
extern DocDialog *DocDialog_Destroy(DocDialog *s);
extern void DocDialog_AdvancePage(DocDialog *s);
extern void DocDialog_EnqueueMessage(DocDialog *s, int id);

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_GAME_DOC_DIALOG_H */
