#include "utility_cluster.h"
void *SpriteGroup_Construct(void *object) {
    SpritePanel_Construct(object);
    SpritePanel_Construct((char *)object + 0xc4);
    SpritePanel_Construct((char *)object + 0x188);
    return object;
}
