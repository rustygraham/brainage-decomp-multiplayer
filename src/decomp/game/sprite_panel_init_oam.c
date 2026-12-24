#include "app_state.h"
extern void NNS_G2dGetNewOamManagerInstance(AppWord, int, int, int, int, AppWord);
void SpritePanel_InitOamManager(void *unused, AppWord argument, AppWord final_argument)
{
    NNS_G2dGetNewOamManagerInstance(argument, 0, 127, 0, 31, final_argument);
}
