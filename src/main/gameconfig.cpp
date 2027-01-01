// gameSetDefaultGameConfig and gameMaybeSaveConfig (main/game), on their own.
#include "mcconfig.h"

extern float soundSfxVolume;
extern float soundMusicVolume;
extern int soundStereoEnable;
extern int padVibrationEnable;
extern int g_BloodLevel;
extern float engineBrightnessCorrection;
extern int DLG_ShowDialogText;
extern int subtitlesOn;
extern int damageDisplayOn;
extern int gameMultiPlayerMarkersOn;
extern int gameCombatCamera;
extern int gameReverseCameraYaw;
extern int chatOn;
extern float commRecord;
extern float commThresh;
extern float commPlayback;
extern int commEcho;
extern int commEnable;
extern char controlStyle;
extern int attackButton[];
extern int spellButton1[];
extern int spellButton2[];
extern int actionButton[];
extern int automapButton[];
extern int blockButton[];
extern int healthPotionButton[];
extern int energyPotionButton[];
extern int weaponToggleButton[];
extern char netNetworkMode;
void soundUpdateMusicVolume();
void MC_SaveConfig(void);

// Resets the options to their defaults (`which` -1: all of them, with the sound and display options) and the button
// bindings of the player (or of all of them) to the layout of the control style.
void gameSetDefaultGameConfig(int which)
{
    if (which == -1) {
        soundSfxVolume = MC_GameConfig.sfxVolume = 0.5f;
        soundMusicVolume = MC_GameConfig.musicVolume = 0.5f;
        soundUpdateMusicVolume();
        MC_GameConfig.dialogText = DLG_ShowDialogText = 1;
        MC_GameConfig.subtitles = subtitlesOn = 1;
        MC_GameConfig.damageDisplay = damageDisplayOn = 1;
        soundStereoEnable = MC_GameConfig.stereo = 1;
        padVibrationEnable = MC_GameConfig.vibration = 1;
        g_BloodLevel = MC_GameConfig.bloodLevel = 0;
        engineBrightnessCorrection = MC_GameConfig.brightness = 0.5f;
        gameMultiPlayerMarkersOn = MC_GameConfig.multiPlayerMarkers = 1;
        gameReverseCameraYaw = MC_GameConfig.reverseCameraYaw = 0;
        gameCombatCamera = MC_GameConfig.combatCamera = 1;
        chatOn = MC_GameConfig.chat = 1;
        MC_GameConfig.f00 = 0;
        commRecord = MC_GameConfig.commRecord = 0.8f;
        commThresh = MC_GameConfig.commThresh = 0.25f;
        commPlayback = MC_GameConfig.commPlayback = 0.5f;
        commEcho = MC_GameConfig.commEcho = 0;
        commEnable = MC_GameConfig.commEnable = 1;
    }
    for (int i = 0; i < 4; i++) {
        if (which == -1 || i == which) {
            if (controlStyle == 1) {
                MC_GameConfig.buttons[i].energyPotion = 1;
                MC_GameConfig.buttons[i].attack = 0x40;
                MC_GameConfig.buttons[i].spell1 = 0x20;
                MC_GameConfig.buttons[i].spell2 = 0x10;
                MC_GameConfig.buttons[i].action = 0x80;
                MC_GameConfig.buttons[i].automap = 0x400;
                MC_GameConfig.buttons[i].block = 8;
                MC_GameConfig.buttons[i].healthPotion = 2;
                MC_GameConfig.buttons[i].weaponToggle = 4;
            } else if (controlStyle == 0) {
                MC_GameConfig.buttons[i].energyPotion = 1;
                MC_GameConfig.buttons[i].attack = 0x20;
                MC_GameConfig.buttons[i].spell1 = 0x10;
                MC_GameConfig.buttons[i].spell2 = 0x40;
                MC_GameConfig.buttons[i].action = 0x80;
                MC_GameConfig.buttons[i].automap = 0x400;
                MC_GameConfig.buttons[i].block = 8;
                MC_GameConfig.buttons[i].healthPotion = 2;
                MC_GameConfig.buttons[i].weaponToggle = 4;
            }
        }
    }
}

// Compares the options in force with MC_GameConfig (the card's copy) and counts how many differ; with `noSave` clear the changed ones are copied into
// the config and the card is written when anything changed or `force` is set. The buttons go the other way: they are taken from the config, so a changed
// binding that was not in the config yet is lost here. Returns the number of differing options.
int gameMaybeSaveConfig(int force, int noSave)
{
    int changed = 0;
    if (MC_GameConfig.sfxVolume != soundSfxVolume)
        changed++;
    if (MC_GameConfig.musicVolume != soundMusicVolume)
        changed++;
    if (MC_GameConfig.stereo != soundStereoEnable)
        changed++;
    if (MC_GameConfig.bloodLevel != g_BloodLevel)
        changed++;
    if (MC_GameConfig.brightness != engineBrightnessCorrection)
        changed++;
    if (MC_GameConfig.vibration != padVibrationEnable)
        changed++;
    if (MC_GameConfig.dialogText != DLG_ShowDialogText)
        changed++;
    if (MC_GameConfig.subtitles != subtitlesOn)
        changed++;
    if (MC_GameConfig.damageDisplay != damageDisplayOn)
        changed++;
    if (MC_GameConfig.multiPlayerMarkers != gameMultiPlayerMarkersOn)
        changed++;
    if (MC_GameConfig.combatCamera != gameCombatCamera)
        changed++;
    if (MC_GameConfig.reverseCameraYaw != gameReverseCameraYaw)
        changed++;
    if (MC_GameConfig.chat != chatOn)
        changed++;
    if (MC_GameConfig.commRecord != commRecord)
        changed++;
    if (MC_GameConfig.commThresh != commThresh)
        changed++;
    if (MC_GameConfig.commPlayback != commPlayback)
        changed++;
    if (MC_GameConfig.commEcho != commEcho)
        changed++;
    if (MC_GameConfig.commEnable != commEnable)
        changed++;
    if (!netNetworkMode) {
        for (int i = 0; i < 4; i++) {
            if (attackButton[i] != MC_GameConfig.buttons[i].attack)
                changed++;
            if (spellButton1[i] != MC_GameConfig.buttons[i].spell1)
                changed++;
            if (spellButton2[i] != MC_GameConfig.buttons[i].spell2)
                changed++;
            if (actionButton[i] != MC_GameConfig.buttons[i].action)
                changed++;
            if (automapButton[i] != MC_GameConfig.buttons[i].automap)
                changed++;
            if (blockButton[i] != MC_GameConfig.buttons[i].block)
                changed++;
            if (healthPotionButton[i] != MC_GameConfig.buttons[i].healthPotion)
                changed++;
            if (energyPotionButton[i] != MC_GameConfig.buttons[i].energyPotion)
                changed++;
            if (weaponToggleButton[i] != MC_GameConfig.buttons[i].weaponToggle)
                changed++;
        }
    }
    if (noSave)
        return changed;
    if (changed) {
        MC_GameConfig.sfxVolume = soundSfxVolume;
        MC_GameConfig.musicVolume = soundMusicVolume;
        MC_GameConfig.stereo = soundStereoEnable;
        MC_GameConfig.bloodLevel = g_BloodLevel;
        MC_GameConfig.brightness = engineBrightnessCorrection;
        MC_GameConfig.vibration = padVibrationEnable;
        MC_GameConfig.dialogText = DLG_ShowDialogText;
        MC_GameConfig.subtitles = subtitlesOn;
        MC_GameConfig.damageDisplay = damageDisplayOn;
        MC_GameConfig.multiPlayerMarkers = gameMultiPlayerMarkersOn;
        MC_GameConfig.combatCamera = gameCombatCamera;
        MC_GameConfig.reverseCameraYaw = gameReverseCameraYaw;
        MC_GameConfig.chat = chatOn;
        MC_GameConfig.commRecord = commRecord;
        MC_GameConfig.commThresh = commThresh;
        MC_GameConfig.commPlayback = commPlayback;
        MC_GameConfig.commEcho = commEcho;
        MC_GameConfig.commEnable = commEnable;
        for (int i = 0; i < 4; i++) {
            attackButton[i] = MC_GameConfig.buttons[i].attack;
            spellButton1[i] = MC_GameConfig.buttons[i].spell1;
            spellButton2[i] = MC_GameConfig.buttons[i].spell2;
            actionButton[i] = MC_GameConfig.buttons[i].action;
            automapButton[i] = MC_GameConfig.buttons[i].automap;
            blockButton[i] = MC_GameConfig.buttons[i].block;
            healthPotionButton[i] = MC_GameConfig.buttons[i].healthPotion;
            energyPotionButton[i] = MC_GameConfig.buttons[i].energyPotion;
            weaponToggleButton[i] = MC_GameConfig.buttons[i].weaponToggle;
        }
    }
    if (changed || force)
        MC_SaveConfig();
    return changed;
}
