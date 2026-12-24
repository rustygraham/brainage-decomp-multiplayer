#include "utility_cluster.h"
void *SpriteGroup_Destroy(void *object) {
    SpritePanel_Destroy((char *)object + 0x188);
    SpritePanel_Destroy((char *)object + 0xc4);
    SpritePanel_Destroy(object);
    return object;
}
