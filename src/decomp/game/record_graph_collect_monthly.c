typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

typedef struct {
    u16 vals[10];
    u8 year;
    u8 month;
    u8 day;
    u8 pad_17[9];
} Entry_02036fac;

typedef struct {
    u8 pad_00[0x6e0];
    s32 mode_6e0;
    u8 pad_6e4[0xc];
    u32 max_date_6f0;
    u16 results_6f4[62];
    u8 year_770[2];
    u8 month_772[2];
    u8 pad_774[0xfc];
    s32 idx_870;
} Work_02036fac;

#pragma opt_propagation off
s32 RecordGraph_CollectMonthlyScores(Work_02036fac *work, s32 count, const Entry_02036fac *entries) {
    u32 date;
    u32 max_date;
    s32 total;
    s32 second_count;
    s32 i;
    s32 limit;

    total = 0;
    max_date = ((u32)work->year_770[1] << 16) | ((u32)work->month_772[1] << 8) | 0x1f;
    if (max_date > work->max_date_6f0) {
        max_date = work->max_date_6f0;
    }

    second_count = total;
    limit = (work->mode_6e0 < 2) ? 31 : 62;
    i = total;

    if (count > 0) {
        do {
            if (entries->vals[work->idx_870] != 0) {
                date = ((u32)entries->year << 16) | ((u32)entries->month << 8) | entries->day;

                if (entries->year == work->year_770[0] && entries->month == work->month_772[0]) {
                    if (date <= max_date) {
                        work->results_6f4[entries->day - 1] = entries->vals[work->idx_870];
                        total++;
                    }
                } else if (entries->year == work->year_770[1] && entries->month == work->month_772[1]) {
                    if (date <= max_date) {
                        work->results_6f4[entries->day + 30] = entries->vals[work->idx_870];
                        second_count++;
                        total++;
                    }
                }
            }
            if (total >= limit) {
                break;
            }
            i++;
            entries++;
        } while (i < count);
    }

    return second_count;
}
