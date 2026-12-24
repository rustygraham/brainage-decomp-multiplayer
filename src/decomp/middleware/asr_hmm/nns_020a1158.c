typedef unsigned char u8;
typedef signed char s8;
typedef short s16;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

extern s16 data_020e5578;
extern s16 data_020e558c;
extern s16 data_020e5584;
extern s16 data_020e5574;
extern s16 data_020e5568;
extern s16 data_020e5594;
extern s16 data_020e5580;
extern s16 data_020e557c;
extern s16 data_020e5588;
extern s16 data_020e5598;
extern s16 data_020e5590;
extern s16 data_020e5570;
extern s16 data_020e556c;

extern s8 data_020e5560;
extern s8 data_020e555c;
extern s8 data_020e5564;
extern s8 data_020e5558;
extern s8 data_020e5554;

extern u8 data_020e58a0[];
extern u8 data_020e5860[];
extern u8 data_020e5820[];
extern u8 data_020e57a0[];
extern u8 data_020e56e0[];
extern u8 data_020e56a0[];
extern u8 data_020e5660[];
extern u8 data_020e5720[];
extern u8 data_020e5620[];
extern u8 data_020e55e0[];
extern u8 data_020e55a0[];
extern u8 data_020e5ce0[];
extern u8 data_020e5fe0[];
extern u8 data_020e5ee0[];
extern u8 data_020e5de0[];
extern u8 data_020e5960[];
extern u8 data_020e5920[];
extern u8 data_020e5c60[];
extern u8 data_020e5be0[];
extern u8 data_020e5b60[];
extern u8 data_020e5ae0[];
extern u8 data_020e5a60[];
extern u8 data_020e59e0[];
extern u8 data_020e59a0[];
extern u8 data_020e57e0[];
extern u8 data_020e5760[];
extern u8 data_020e58e0[];

extern int Asri_MemSet(void *dst, int val, u32 size);
extern void Asri_FilterbankPushWarmupSample(u32 val);
extern void Asri_FilterbankExtractEnergies(u32 arg);

void Asri_FilterbankWarmup626(u32 *table, u32 arg1) {
    s32 i;

    data_020e5578 = -1;
    data_020e5588 = 0;
    data_020e5560 = 1;

    data_020e558c = -1;
    data_020e5598 = 0;
    data_020e555c = 1;

    data_020e5584 = -1;
    data_020e5590 = 0;
    data_020e5564 = 1;

    data_020e5574 = -1;
    data_020e5570 = 0;
    data_020e5568 = -1;
    data_020e5558 = 1;

    data_020e5594 = -1;
    data_020e556c = 0;
    data_020e5580 = -1;
    data_020e5554 = 1;

    data_020e557c = -1;

    Asri_MemSet(data_020e58a0, 0, 0x40);
    Asri_MemSet(data_020e5860, 0, 0x40);
    Asri_MemSet(data_020e5820, 0, 0x40);
    Asri_MemSet(data_020e57a0, 0, 0x40);
    Asri_MemSet(data_020e56e0, 0, 0x40);
    Asri_MemSet(data_020e56a0, 0, 0x40);
    Asri_MemSet(data_020e5660, 0, 0x40);
    Asri_MemSet(data_020e5720, 0, 0x40);
    Asri_MemSet(data_020e5620, 0, 0x40);
    Asri_MemSet(data_020e55e0, 0, 0x40);
    Asri_MemSet(data_020e55a0, 0, 0x40);
    Asri_MemSet(data_020e5ce0, 0, 0x100);
    Asri_MemSet(data_020e5fe0, 0, 0x100);
    Asri_MemSet(data_020e5ee0, 0, 0x100);
    Asri_MemSet(data_020e5de0, 0, 0x100);
    Asri_MemSet(data_020e5960, 0, 0x40);
    Asri_MemSet(data_020e5920, 0, 0x40);
    Asri_MemSet(data_020e5c60, 0, 0x80);
    Asri_MemSet(data_020e5be0, 0, 0x80);
    Asri_MemSet(data_020e5b60, 0, 0x80);
    Asri_MemSet(data_020e5ae0, 0, 0x80);
    Asri_MemSet(data_020e5a60, 0, 0x80);
    Asri_MemSet(data_020e59e0, 0, 0x80);
    Asri_MemSet(data_020e59a0, 0, 0x40);
    Asri_MemSet(data_020e57e0, 0, 0x40);
    Asri_MemSet(data_020e5760, 0, 0x40);
    Asri_MemSet(data_020e58e0, 0, 0x40);

    for (i = 0; i < 626; i++) {
        Asri_FilterbankPushWarmupSample(table[i]);
    }
    Asri_FilterbankExtractEnergies(arg1);
}
