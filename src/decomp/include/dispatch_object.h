#include "audio_boundaries.h"

typedef struct AudioDispatchObject AudioDispatchObject;
typedef struct AudioDispatchMethods {
    void *(*allocate)(AudioDispatchObject *, AudioWord);
    void (*release)(AudioDispatchObject *, void *);
} AudioDispatchMethods;

struct AudioDispatchObject {
    const AudioDispatchMethods *methods;
    void *heap;
    AudioWord mode;
    AudioWord reserved;
};

extern const AudioDispatchMethods data_020c7d30;
