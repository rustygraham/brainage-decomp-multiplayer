#include "game/engine.h"
#include "game/ui_framework.h"
#include "game/doc_dialog.h"
/* Non-library padding/call discriminator; layout limited to observed offset. */
typedef struct Owner { unsigned char unknown[0x6d8]; void *member; } Owner;
void *ProfileSelect_Destroy(Owner *owner)
{
    void *member = owner->member;
    if (member) {
        if (member) {
            DocDialog_Destroy(member);
            AppHeap_FreeObj(member);
        }
        owner->member = 0;
    }
    SpriteGroup_UnloadSlot(owner, 1, 0);
    SpriteGroup_UnloadSlot(owner, 1, 1);
    TouchBtnMgr_Destroy((char *)owner + 0x290);
    SpriteGroup_Destroy(owner);
    return owner;
}
