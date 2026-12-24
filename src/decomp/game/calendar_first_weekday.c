#pragma opt_propagation off
typedef int s32;

s32 Calendar_GetFirstDayOfWeek(void *self, s32 year, s32 month) {
    s32 a, b, c;
    (void)self;
    if (month < 3) {
        year--;
        month += 12;
    }
    a = year + year / 4 - year / 100 + year / 400;
    b = (13 * month + 8) / 5 + 1;
    c = a + b;
    return c % 7;
}
