#pragma optimization_level 3

int MwExcept_CompareCatchType(const unsigned char *throwtype, const unsigned char *catchtype, long *offset_result) {
    const unsigned char *cptr1, *cptr2;

    *offset_result = 0;
    if ((cptr2 = catchtype) == 0) {
        return 1;
    }

    if (*cptr2 == 'P') {
        cptr2++;
        if (*cptr2 == 'V') {
            cptr2++;
        }
        if (*cptr2 == 'K') {
            cptr2++;
        }
        if (*cptr2 == 'v' && (*throwtype == 'P' || *throwtype == '*')) {
            return 1;
        }
        cptr2 = catchtype;
    }

    cptr1 = throwtype;
    if (*cptr1 == '!' || *cptr1 == '*') {
        if (*cptr1++ != *cptr2++) {
            return 0;
        }
        for (;;) {
            if (*cptr1 == *cptr2++) {
                if (*cptr1++ == '!') {
                    long offset;
                    for (offset = 0; *cptr1 != '!'; ) {
                        offset = offset * 10 + *cptr1++ - '0';
                    }
                    *offset_result = offset;
                    return 1;
                }
            } else {
                while (*cptr1++ != '!') {
                }
                while (*cptr1++ != '!') {
                }
                if (*cptr1 == 0) {
                    return 0;
                }
                cptr2 = catchtype + 1;
            }
        }
    }

    while ((*cptr1 == 'P' || *cptr1 == 'R') && *cptr1 == *cptr2) {
        cptr1++;
        cptr2++;
        if (*cptr2 == 'K') {
            cptr2++;
            if (*cptr1 == 'K') {
                cptr1++;
            }
        }
        if (*cptr1 == 'K') {
            return 0;
        }
        if (*cptr2 == 'V') {
            if (*cptr1 == 'V') {
                cptr1++;
            }
            cptr2++;
        }
        if (*cptr1 == 'V') {
            return 0;
        }
    }

    for (; *cptr1 == *cptr2; cptr1++, cptr2++) {
        if (*cptr1 == 0) {
            return 1;
        }
    }

    return 0;
}
