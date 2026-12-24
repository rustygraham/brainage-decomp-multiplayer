#ifndef BRAINAGE_WEB_MENU_PATCH_H
#define BRAINAGE_WEB_MENU_PATCH_H

/* Clean-room runtime menu modifications for Brain Age Multiplayer (V2):
 *  - Composites "Multiplayer" on SCENE_TITLE button 2 using ROM glyphs
 *    extracted at runtime from neighboring title buttons + Pal 3 remapping.
 *  - Patches Main BG2 header belt ("Download" -> "Multiplayer" / lobby title).
 *  - Patches SCENE_WIRELESS_MENU button 0 footer bar ("[DS] Download" -> "Online").
 *  - Supplies clean-room Dr. Kawashima speech bubble text for SCENE_WIRELESS_MENU.
 */

#ifdef __cplusplus
extern "C" {
#endif

void MenuPatch_PatchDownloadToMultiplayer(void);
void MenuPatch_PatchHeaderBeltText(const char *label);
void MenuPatch_PatchCalcBattleHeaderCount(int questionCount);
void MenuPatch_PatchWirelessCalcFooterOnline(void);
void MenuPatch_DrawWirelessMenu(int pressedIdx, int forceRedraw);
const char *MenuPatch_GetWirelessMenuMsg(void);

#ifdef __cplusplus
}
#endif

#endif /* BRAINAGE_WEB_MENU_PATCH_H */
