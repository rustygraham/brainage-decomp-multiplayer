typedef struct {
    int unknown;
    int outputCount;
    int capacity;
    int inputCount;
    int values[17];
} Transform;

extern void *Asri_MemSet(void *, int, unsigned int);

void Asri_InitCepstraTransform(Transform *transform, const void *unused, int inputCount)
{
    int i;
    Asri_MemSet(transform, 0, sizeof(*transform));
    transform->outputCount = 12;
    transform->inputCount = inputCount;
    transform->capacity = transform->outputCount;
    for (i = 0; i < transform->inputCount; ++i)
        transform->values[i] = 1;
}
