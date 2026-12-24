#include "stdafx.h"

#include "MainMenu.hpp"

#include "AsciiManager.hpp"
#include "ReplayManager.hpp"
#include "ScreenEffect.hpp"

#include <direct.h>

namespace th06
{
enum MenuState
{
    STATE_TITLE_SCREEN_INIT,
    STATE_TITLE_SCREEN,
    STATE_MAIN_MENU,
    STATE_OPTIONS,
    STATE_QUIT,
    STATE_KEY_CONFIG,
    STATE_DIFFICULTY_SELECT_INIT,
    STATE_DIFFICULTY_SELECT,
    STATE_CHARACTER_SELECT_EXIT,
    STATE_CHARACTER_SELECT,
    STATE_RESULTS,
    STATE_SHOT_SELECT,
    STATE_REPLAY_SELECT_INIT,
    STATE_REPLAY_SELECT_CHOOSE_REPLAY,
    STATE_REPLAY_SELECT_EXIT,
    STATE_REPLAY_SELECT_CHOOSE_STAGE,
    STATE_MUSIC_ROOM,
    STATE_PRACTICE_STAGE_SELECT,
};

enum CursorMovement
{
    CURSOR_MOVE_UP = -1,
    CURSOR_DONT_MOVE = 0,
    CURSOR_MOVE_DOWN = 1,
};
#define CURSOR_MOVING_UP(dir) ((dir) < 0)
#define CURSOR_MOVING_DOWN(dir) ((dir) > 0)

enum MainMenuChoices
{
    MAIN_MENU_CURSOR_START,
    MAIN_MENU_CURSOR_EXTRA_START,
    MAIN_MENU_CURSOR_PRACTICE_START,
    MAIN_MENU_CURSOR_REPLAY,
    MAIN_MENU_CURSOR_RESULTS,
    MAIN_MENU_CURSOR_MUSIC_ROOM,
    MAIN_MENU_CURSOR_OPTION,
    MAIN_MENU_CURSOR_QUIT,
    ENUM_VALUE_COUNT_DECLARE(MainMenuChoices)
};

enum OptionsChoices
{
    OPTIONS_CURSOR_LIFE_COUNT,
    OPTIONS_CURSOR_BOMB_COUNT,
    OPTIONS_CURSOR_COLOR_MODE,
    OPTIONS_CURSOR_MUSIC_MODE,
    OPTIONS_CURSOR_PLAY_SOUNDS,
    OPTIONS_CURSOR_WINDOW_MODE,
    OPTIONS_CURSOR_SET_DEFAULT,
    OPTIONS_CURSOR_KEY_CONFIG,
    OPTIONS_CURSOR_EXIT,
    ENUM_VALUE_COUNT_DECLARE(OptionsChoices)
};

#define DIGITS_PER_KEYBIND 2

enum KeyConfigChoices
{
    KEY_CONFIG_CURSOR_SHOOT,
    KEY_CONFIG_CURSOR_BOMB,
    KEY_CONFIG_CURSOR_FOCUS,
    KEY_CONFIG_CURSOR_MENU,
    KEY_CONFIG_CURSOR_UP,
    KEY_CONFIG_CURSOR_DOWN,
    KEY_CONFIG_CURSOR_LEFT,
    KEY_CONFIG_CURSOR_RIGHT,
#if BUILT_SINCE(102)
    KEY_CONFIG_CURSOR_SKIP,
#endif
    KEY_CONFIG_CURSOR_SET_DEFAULT,
    KEY_CONFIG_CURSOR_EXIT,
    ENUM_VALUE_COUNT_DECLARE(KeyConfigChoices)
};

ZunResult LoadTitleAnm(MainMenu *menu);
ZunResult LoadReplayMenu(MainMenu *menu);
ZunResult LoadDiffCharSelect(MainMenu *s);

static CursorMovement MoveCursor(MainMenu *menu, i32 menuLength);
static void SwapMapping(MainMenu *menu, ControllerButton newMapping, ControllerButton oldMapping, BOOL isBindShotSlow);
static void DrawMenuItem(AnmVm *vm, i32 itemNumber, i32 cursor, D3DCOLOR activeItemColor, D3DCOLOR inactiveItemColor,
                         i32 sprite);

MainMenu g_MainMenu;

#if BUILT_SINCE(102)
#define MENU_VMS_SCREEN_MODE 72
#define MENU_VMS_TITLE_COUNT 80
#define MENU_VMS_DIFFICULTY_SELECT 81
#define MENU_VMS_CHARACTER_SELECT 86
#define MENU_VMS_SHOTTYPE_SELECT 92
#define MENU_VMS_REPLAY 96
#define MENU_KEY_CONFIG_HIGHLIGHT_OFFSET 115
#else
#define MENU_VMS_SCREEN_MODE 68
#define MENU_VMS_TITLE_COUNT 76
#define MENU_VMS_DIFFICULTY_SELECT 77
#define MENU_VMS_CHARACTER_SELECT 82
#define MENU_VMS_SHOTTYPE_SELECT 88
#define MENU_VMS_REPLAY 92
#define MENU_KEY_CONFIG_HIGHLIGHT_OFFSET 111
#endif

#define TITLE_SCREEN_DEMO_DELAY 720

#pragma var_order(i, vmList)
ChainCallbackResult MainMenu_OnUpdate(MainMenu *menu)
{
    i32 i;
    AnmVm *vmList;

#pragma var_order(time, deltaTime)
    if (menu->refreshRateSampleCount < ARRAY_SIZE_SIGNED(menu->refreshRateSamples))
    {
        timeBeginPeriod(1);
        if (menu->lastFrameTime == 0)
        {
            menu->lastFrameTime = timeGetTime();
        }
        DWORD time = timeGetTime();
        timeEndPeriod(1);
        menu->frameCountForRefreshRateCalc++;
        i32 deltaTime = time - menu->lastFrameTime;
        if (deltaTime >= 700)
        {
            menu->lastFrameTime = time;
            menu->frameCountForRefreshRateCalc = 0;
        }
        else
        {
#pragma var_order(deltaTimeAsFrames, deltaTimeAsMs)
            if (deltaTime >= 500)
            {
                f32 deltaTimeAsMs = deltaTime / 1000.0f;
                f32 deltaTimeAsFrames = menu->frameCountForRefreshRateCalc * 1000.0f / deltaTime;
                if (deltaTimeAsFrames >= 57.0f)
                {
                    menu->refreshRateSamples[menu->refreshRateSampleCount] = deltaTimeAsFrames;
                    menu->refreshRateSampleCount++;
                }
                menu->lastFrameTime = time;
                menu->frameCountForRefreshRateCalc = 0;
            }
        }
    }

#pragma var_order(mapping, idx)
    switch (menu->menuState)
    {
        ControllerButton mapping;
#if BUILT_BEFORE(102)
        ControllerButton idx;
#endif

    case STATE_TITLE_SCREEN_INIT: {
        ZunResult titleScreenLoaded = menu->LoadTitleScreen();
        if (titleScreenLoaded == ZUN_ERROR)
        {
            return CHAIN_CALLBACK_RESULT_CONTINUE_AND_REMOVE_JOB;
        }
    }
        // fallthrough
    case STATE_TITLE_SCREEN:
#if !TRIALBUILD
        menu->idleFrames++;
        if (IS_PRESSED(TH_BUTTON_ANY))
        {
            menu->idleFrames = 0;
        }
        if (menu->idleFrames >= TITLE_SCREEN_DEMO_DELAY)
        {
#if BUILT_SINCE(102g)
            goto load_demo_replay;
#else
            g_GameManager.isInReplay = true;
            g_GameManager.demoMode = true;
            g_GameManager.demoFrames = 0;
            g_Supervisor.framerateMultiplier = 1.0f;
            strcpy(g_GameManager.replayPath, "data/demo/demo00.rpy");
            g_GameManager.currentStage = STAGE_INDEX(Stage4);
            g_GameManager.difficulty = LUNATIC;
            g_Supervisor.curState = SUPERVISOR_STATE_GAMEMANAGER;
            return CHAIN_CALLBACK_RESULT_CONTINUE_AND_REMOVE_JOB;
#endif
        }
#endif
        if (menu->OnUpdateTitleScreen())
        {
            break;
        }
        menu->idleFrames = 0;
        // fallthrough
    case STATE_MAIN_MENU:
        menu->OnUpdateMainMenu();
#if !TRIALBUILD
        if (IS_PRESSED(TH_BUTTON_ANY))
        {
            menu->idleFrames = 0;
        }
        if (++menu->idleFrames >= TITLE_SCREEN_DEMO_DELAY)
        {
#if BUILT_SINCE(102g)
        load_demo_replay:
#endif
            g_GameManager.isInReplay = true;
            g_GameManager.demoMode = true;
            g_GameManager.demoFrames = 0;
            g_Supervisor.framerateMultiplier = 1.0f;
            strcpy(g_GameManager.replayPath, "data/demo/demo00.rpy");
            g_GameManager.currentStage = STAGE_INDEX(Stage4);
            g_GameManager.difficulty = LUNATIC;
            g_Supervisor.curState = SUPERVISOR_STATE_GAMEMANAGER;
            return CHAIN_CALLBACK_RESULT_CONTINUE_AND_REMOVE_JOB;
        }
#endif
        break;

    case STATE_REPLAY_SELECT_INIT:
    case STATE_REPLAY_SELECT_CHOOSE_REPLAY:
    case STATE_REPLAY_SELECT_EXIT:
    case STATE_REPLAY_SELECT_CHOOSE_STAGE:
        if (menu->OnUpdateReplaySelect())
        {
            return CHAIN_CALLBACK_RESULT_CONTINUE_AND_REMOVE_JOB;
        }
        break;

    case STATE_OPTIONS:
        if (menu->OnUpdateOptionsMenu())
        {
            return CHAIN_CALLBACK_RESULT_CONTINUE_AND_REMOVE_JOB;
        }
        break;

    case STATE_KEY_CONFIG:
        MoveCursor(menu, ENUM_VALUE_COUNT(KeyConfigChoices));
        vmList = &menu->vms[34];
        for (i = 0; i < ENUM_VALUE_COUNT(KeyConfigChoices); i++, vmList++)
        {
            DrawMenuItem(vmList, i, menu->cursor, menu->selectedColor, menu->unselectedColor,
                         MENU_KEY_CONFIG_HIGHLIGHT_OFFSET);
        }
        for (i = 0; i < ENUM_VALUE_COUNT(ButtonIndex); i++, vmList++)
        {
            if (IS_INVALID_BUTTON(((ControllerButton *)&menu->controlMapping)[i]))
            {
                vmList->flags.isVisibleOverride = false;
                continue;
            }
            vmList->flags.isVisibleOverride = true;
            DrawMenuItem(vmList, i, menu->cursor, menu->selectedColor, menu->unselectedColor,
                         MENU_KEY_CONFIG_HIGHLIGHT_OFFSET);
        }
        for (i = 0; i < ENUM_VALUE_COUNT(ButtonIndex) * DIGITS_PER_KEYBIND; i++, vmList++)
        {
            if (IS_INVALID_BUTTON(((ControllerButton *)&menu->controlMapping)[i / DIGITS_PER_KEYBIND]))
            {
                vmList->flags.isVisibleOverride = false;
                continue;
            }
            vmList->flags.isVisibleOverride = true;

#if BUILT_SINCE(102)
            mapping = ((ControllerButton *)&menu->controlMapping)[i / DIGITS_PER_KEYBIND];
#else
            idx = ((ControllerButton *)&menu->controlMapping)[i / DIGITS_PER_KEYBIND];
            mapping = 0;
            while (!(idx & 1))
            {
                mapping++;
                idx >>= 1;
            }
            mapping++;
#endif
            if (i % DIGITS_PER_KEYBIND == 0)
            {
                g_AnmManager->SetSprite(vmList, mapping / 10 + ANM_SPRITE_TITLE01_START);
            }
            else
            {
                g_AnmManager->SetSprite(vmList, mapping % 10 + ANM_SPRITE_TITLE01_START);
            }
            vmList->baseSpriteId = vmList->spriteId;
            DrawMenuItem(vmList, i / DIGITS_PER_KEYBIND, menu->cursor, menu->selectedColor, menu->unselectedColor,
                         ARRAY_SIZE_SIGNED(menu->vms));
        }

#pragma var_order(idx, controllerData)
        if (menu->stateTimer >= 32)
        {
#if BUILT_SINCE(102)
            static ControllerButton g_LastJoystickInput = 32; // 32: impossible index, no button held

            u8 *controllerData = Controller::GetControllerState();
            ControllerButton idx;
            for (idx = 0; idx < 32; idx++)
            {
                if (controllerData[idx] & 0x80)
                    break;
            }
            if (idx < 32 && g_LastJoystickInput != idx)
            {
#else
            static ControllerButton g_LastJoystickInput;
            JOYINFOEX joyinfo;
            joyinfo.dwSize = sizeof(JOYINFOEX);
            joyinfo.dwFlags = JOY_RETURNALL;
            if (joyGetPosEx(JOYSTICKID1, &joyinfo) == JOYERR_NOERROR)
            {
                idx = g_LastJoystickInput ^ joyinfo.dwButtons;
                if (idx != 0)
                {
                    mapping = 0;
                    while (!(idx & 1))
                    {
                        mapping++;
                        idx >>= 1;
                    }
                    idx = 1 << mapping;
#endif
                g_SoundPlayer.PlaySoundId(SOUND_MENU_SELECT);
                switch (menu->cursor)
                {
                case KEY_CONFIG_CURSOR_SHOOT:
                    SwapMapping(menu, idx, menu->controlMapping.shootButton, true);
                    menu->controlMapping.shootButton = idx;
                    break;
                case KEY_CONFIG_CURSOR_BOMB:
                    SwapMapping(menu, idx, menu->controlMapping.bombButton, false);
                    menu->controlMapping.bombButton = idx;
                    break;
                case KEY_CONFIG_CURSOR_FOCUS:
                    SwapMapping(menu, idx, menu->controlMapping.focusButton, true);
                    menu->controlMapping.focusButton = idx;
                    break;
                case KEY_CONFIG_CURSOR_MENU:
                    SwapMapping(menu, idx, menu->controlMapping.menuButton, false);
                    menu->controlMapping.menuButton = idx;
                    break;
                case KEY_CONFIG_CURSOR_UP:
                    SwapMapping(menu, idx, menu->controlMapping.upButton, false);
                    menu->controlMapping.upButton = idx;
                    break;
                case KEY_CONFIG_CURSOR_DOWN:
                    SwapMapping(menu, idx, menu->controlMapping.downButton, false);
                    menu->controlMapping.downButton = idx;
                    break;
                case KEY_CONFIG_CURSOR_LEFT:
                    SwapMapping(menu, idx, menu->controlMapping.leftButton, false);
                    menu->controlMapping.leftButton = idx;
                    break;
                case KEY_CONFIG_CURSOR_RIGHT:
                    SwapMapping(menu, idx, menu->controlMapping.rightButton, false);
                    menu->controlMapping.rightButton = idx;
                    break;
#if BUILT_SINCE(102)
                case KEY_CONFIG_CURSOR_SKIP:
                    SwapMapping(menu, idx, menu->controlMapping.skipButton, false);
                    menu->controlMapping.skipButton = idx;
                    break;
#endif
                }
            }
#if BUILT_SINCE(102)
            g_LastJoystickInput = idx;
#else
                g_LastJoystickInput = joyinfo.dwButtons;
            }
#endif
            if (WAS_PRESSED(TH_BUTTON_SELECTMENU))
            {
                switch (menu->cursor)
                {
                case KEY_CONFIG_CURSOR_SET_DEFAULT: {
                    ControllerMapping mappingData;
                    mappingData.shootButton = CONTROLLER_BUTTON(0);
                    mappingData.bombButton = CONTROLLER_BUTTON(1);
                    mappingData.focusButton = CONTROLLER_BUTTON(0);
                    mappingData.menuButton = INVALID_BUTTON;
                    mappingData.upButton = INVALID_BUTTON;
                    mappingData.downButton = INVALID_BUTTON;
                    mappingData.leftButton = INVALID_BUTTON;
                    mappingData.rightButton = INVALID_BUTTON;
#if BUILT_SINCE(102)
                    mappingData.skipButton = INVALID_BUTTON;
#endif
                    menu->controlMapping = mappingData;
                    break;
                }
                case KEY_CONFIG_CURSOR_EXIT:
                    menu->menuState = STATE_OPTIONS;
                    menu->stateTimer = 0;
#if BUILT_SINCE(102)
                    for (idx = 0; idx < ARRAY_SIZE_SIGNED(menu->vms); idx++)
                    {
                        menu->vms[idx].pendingInterrupt = 3;
                    }
                    menu->cursor = OPTIONS_CURSOR_KEY_CONFIG;
#else
                    for (i = 0; i < ARRAY_SIZE_SIGNED(menu->vms); i++)
                    {
                        menu->vms[i].pendingInterrupt = 3;
                    }
                    // Before 1.02 leaving key config puts the cursor on the screen mode option.
                    menu->cursor = OPTIONS_CURSOR_WINDOW_MODE;
#endif
                    g_SoundPlayer.PlaySoundId(SOUND_MENU_CANCEL);
                    g_ControllerMapping = menu->controlMapping;
                    g_Supervisor.cfg.controllerMapping = menu->controlMapping;
                    break;
                }
            }
        }
        break;

    case STATE_DIFFICULTY_SELECT_INIT:
        if (menu->stateTimer == 60)
        {
            if (LoadDiffCharSelect(menu) != ZUN_SUCCESS)
            {
                g_GameErrorContext.Log(TH_ERR_MAINMENU_LOAD_SELECT_SCREEN_FAILED);
                g_Supervisor.curState = SUPERVISOR_STATE_EXITSUCCESS;
                return CHAIN_CALLBACK_RESULT_CONTINUE_AND_REMOVE_JOB;
            }
            menu->menuState = STATE_DIFFICULTY_SELECT;
            menu->minimumOpacity = 0;
            menu->framesInactive = menu->framesActive;
            menu->framesActive = 0;
            if (g_GameManager.difficulty < EXTRA)
            {
                for (i = 0; i < ARRAY_SIZE_SIGNED(menu->vms); i++)
                {
                    menu->vms[i].pendingInterrupt = 6;
                }
                menu->cursor = g_Supervisor.cfg.lastSelectedDifficulty;
            }
            else
            {
                for (i = 0; i < ARRAY_SIZE_SIGNED(menu->vms); i++)
                {
                    menu->vms[i].pendingInterrupt = 18;
                }
                menu->cursor = 0;
            }
        }
        else
        {
            break;
        }
        // fallthrough
    case STATE_CHARACTER_SELECT_EXIT:
        if (menu->stateTimer == 36)
        {
            menu->menuState = STATE_TITLE_SCREEN_INIT;
            menu->stateTimer = 0;
        }
        break;

    case STATE_DIFFICULTY_SELECT:
        vmList = &menu->vms[MENU_VMS_DIFFICULTY_SELECT];
        if (g_GameManager.difficulty < EXTRA)
        {
            MoveCursor(menu, MAIN_GAME_DIFFICULTY_COUNT);
            for (i = 0; i < MAIN_GAME_DIFFICULTY_COUNT; i++, vmList++)
            {
                if (i != menu->cursor)
                {
                    if (!g_Supervisor.IsHardwareBlendingDisabled())
                    {
                        vmList->color = COLOR_SET_ALPHA(COLOR_BLACK, 0x60);
                    }
                    else
                    {
                        vmList->color = COLOR_SET_ALPHA(COLOR_WHITE, 0x60);
                    }
                    vmList->offset = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
                    vmList->colorInterpDuration = 0;
                }
                else
                {
                    if (!g_Supervisor.IsHardwareBlendingDisabled())
                    {
                        vmList->color = COLOR_BLACK;
                    }
                    else
                    {
                        vmList->color = COLOR_WHITE;
                    }
                    vmList->offset = D3DXVECTOR3(-6.0f, -6.0f, 0.0f);
                }
            }
            vmList->flags.isVisibleOverride = false;
        }
        else
        {
            for (i = 0; i < MAIN_GAME_DIFFICULTY_COUNT; i++, vmList++)
            {
                vmList->flags.isVisibleOverride = false;
            }
            for (i = MAIN_GAME_DIFFICULTY_COUNT; i < DIFFICULTY_COUNT; i++, vmList++)
            {
                if (!g_Supervisor.IsHardwareBlendingDisabled())
                {
                    vmList->color = COLOR_BLACK;
                }
                else
                {
                    vmList->color = COLOR_WHITE;
                }
                vmList->offset = D3DXVECTOR3(-6.0f, -6.0f, 0.0f);
            }
        }
        if (WAS_PRESSED(TH_BUTTON_RETURNMENU))
        {
            menu->menuState = STATE_CHARACTER_SELECT_EXIT;
            menu->stateTimer = 0;
            for (i = 0; i < ARRAY_SIZE_SIGNED(menu->vms); i++)
            {
                menu->vms[i].pendingInterrupt = 4;
            }
            g_SoundPlayer.PlaySoundId(SOUND_MENU_CANCEL);
            if (g_GameManager.difficulty < EXTRA)
            {
                g_Supervisor.cfg.lastSelectedDifficulty = menu->cursor;
                if (!g_GameManager.isInPracticeMode)
                {
                    menu->cursor = MAIN_MENU_CURSOR_START;
                }
                else
                {
                    menu->cursor = MAIN_MENU_CURSOR_PRACTICE_START;
                }
            }
            else
            {
                menu->cursor = MAIN_MENU_CURSOR_EXTRA_START;
            }
            break;
        }
        else if (WAS_PRESSED(TH_BUTTON_SELECTMENU))
        {
            menu->menuState = STATE_CHARACTER_SELECT;
            menu->stateTimer = 0;
            for (i = 0; i < ARRAY_SIZE_SIGNED(menu->vms); i++)
            {
                menu->vms[i].pendingInterrupt = 7;
            }
            g_SoundPlayer.PlaySoundId(SOUND_MENU_SELECT);
            if (g_GameManager.difficulty < EXTRA)
            {
                vmList = &menu->vms[MENU_VMS_DIFFICULTY_SELECT + menu->cursor];
                vmList->pendingInterrupt = 8;
                g_GameManager.difficulty = menu->cursor;
                menu->cursor = g_GameManager.character;
            }
            else
            {
                vmList = &menu->vms[MENU_VMS_DIFFICULTY_SELECT + EXTRA];
                vmList->pendingInterrupt = 8;
                g_GameManager.difficulty = EXTRA;
                if (g_GameManager.HasExtraUnlocked(g_GameManager.character, SHOT_TYPE_A) ||
                    g_GameManager.HasExtraUnlocked(g_GameManager.character, SHOT_TYPE_B))
                {
                    menu->cursor = g_GameManager.character;
                }
                else
                {
                    menu->cursor = 1 - g_GameManager.character;
                }
            }
            g_Supervisor.cfg.lastSelectedDifficulty = g_GameManager.difficulty;
            vmList = &menu->vms[MENU_VMS_CHARACTER_SELECT];
            for (i = 0; i < CHARACTER_COUNT; i++, vmList += 2)
            {
                if (i != menu->cursor)
                {
                    vmList[0].pendingInterrupt = 0;
                    vmList[1].pendingInterrupt = 0;
                }
            }
            break;
        }
        break;

    case STATE_CHARACTER_SELECT:
        if (menu->stateTimer < 30)
        {
            break;
        }
        if (WAS_PRESSED_REPEATING(TH_BUTTON_LEFT))
        {
            if (++menu->cursor >= CHARACTER_COUNT)
            {
                menu->cursor -= CHARACTER_COUNT;
            }
            if (g_GameManager.difficulty == EXTRA && !g_GameManager.HasExtraUnlocked(menu->cursor, SHOT_TYPE_A) &&
                !g_GameManager.HasExtraUnlocked(menu->cursor, SHOT_TYPE_B))
            {
                if (--menu->cursor < 0)
                {
                    menu->cursor += CHARACTER_COUNT;
                }
                goto extra_not_unlocked_for_character;
            }
            g_SoundPlayer.PlaySoundId(SOUND_MOVE_CURSOR);
            vmList = &menu->vms[MENU_VMS_CHARACTER_SELECT];
            for (i = 0; i < CHARACTER_COUNT; i++, vmList++)
            {
                if (i == menu->cursor)
                {
                    vmList->pendingInterrupt = 9;
                    vmList++;
                    vmList->pendingInterrupt = 9;
                }
                else
                {
                    vmList->pendingInterrupt = 12;
                    vmList++;
                    vmList->pendingInterrupt = 12;
                }
            }
        }
        if (WAS_PRESSED_REPEATING(TH_BUTTON_RIGHT))
        {
            if (--menu->cursor < 0)
            {
                menu->cursor += CHARACTER_COUNT;
            }
            if (g_GameManager.difficulty == EXTRA && !g_GameManager.HasExtraUnlocked(menu->cursor, SHOT_TYPE_A) &&
                !g_GameManager.HasExtraUnlocked(menu->cursor, SHOT_TYPE_B))
            {
                if (++menu->cursor >= CHARACTER_COUNT)
                {
                    menu->cursor -= CHARACTER_COUNT;
                }
                goto extra_not_unlocked_for_character;
            }
            g_SoundPlayer.PlaySoundId(SOUND_MOVE_CURSOR);
            vmList = &menu->vms[MENU_VMS_CHARACTER_SELECT];
            for (i = 0; i < CHARACTER_COUNT; i++, vmList++)
            {
                if (i == menu->cursor)
                {
                    vmList->pendingInterrupt = 10;
                    vmList++;
                    vmList->pendingInterrupt = 10;
                }
                else
                {
                    vmList->pendingInterrupt = 11;
                    vmList++;
                    vmList->pendingInterrupt = 11;
                }
            }
        }
    extra_not_unlocked_for_character:
        if (WAS_PRESSED(TH_BUTTON_RETURNMENU))
        {
            menu->menuState = STATE_DIFFICULTY_SELECT;
            menu->stateTimer = 0;
            if (g_GameManager.difficulty < EXTRA)
            {
                for (i = 0; i < ARRAY_SIZE_SIGNED(menu->vms); i++)
                {
                    menu->vms[i].pendingInterrupt = 6;
                }
                menu->cursor = g_Supervisor.cfg.lastSelectedDifficulty;
            }
            else
            {
                for (i = 0; i < ARRAY_SIZE_SIGNED(menu->vms); i++)
                {
                    menu->vms[i].pendingInterrupt = 18;
                }
                menu->cursor = 0;
            }
            g_SoundPlayer.PlaySoundId(SOUND_MENU_CANCEL);
            break;
        }
        if (WAS_PRESSED(TH_BUTTON_SELECTMENU))
        {
            menu->menuState = STATE_SHOT_SELECT;
            menu->stateTimer = 0;
            for (i = 0; i < ARRAY_SIZE_SIGNED(menu->vms); i++)
            {
                menu->vms[i].pendingInterrupt = 13;
            }
            vmList = &menu->vms[g_GameManager.difficulty + MENU_VMS_DIFFICULTY_SELECT];
            vmList->pendingInterrupt = 0;
            vmList = &menu->vms[MENU_VMS_CHARACTER_SELECT];
            for (i = 0; i < CHARACTER_COUNT; i++, vmList += 2)
            {
                if (i != menu->cursor)
                {
                    vmList[0].pendingInterrupt = 0;
                    vmList[1].pendingInterrupt = 0;
                }
            }
            vmList = &menu->vms[MENU_VMS_SHOTTYPE_SELECT];
            for (i = 0; i < SHOTTYPES_PER_CHARACTER; i++, vmList += 2)
            {
                if (i != menu->cursor)
                {
                    vmList[0].pendingInterrupt = 0;
                    vmList[1].pendingInterrupt = 0;
                }
            }
            g_GameManager.character = menu->cursor;
            if (g_GameManager.difficulty < EXTRA)
            {
                menu->cursor = g_GameManager.shotType;
            }
            else
            {
                if (g_GameManager.HasExtraUnlocked(g_GameManager.character, g_GameManager.shotType))
                {
                    menu->cursor = g_GameManager.shotType;
                }
                else
                {
                    menu->cursor = 1 - g_GameManager.shotType;
                }
            }
            g_SoundPlayer.PlaySoundId(SOUND_MENU_SELECT);
        }
        break;

    case STATE_SHOT_SELECT:
        MoveCursor(menu, SHOTTYPES_PER_CHARACTER);
        if (g_GameManager.difficulty == EXTRA && !g_GameManager.HasExtraUnlocked(g_GameManager.character, menu->cursor))
        {
            menu->cursor = 1 - menu->cursor;
        }
        vmList = &menu->vms[MENU_VMS_SHOTTYPE_SELECT];
        for (i = 0; i < SHOTTYPES_PER_CHARACTER; i++, vmList += 2)
        {
            vmList[1].flags.colorOp = AnmColorOp_Add;
        }
        vmList = &menu->vms[MENU_VMS_SHOTTYPE_SELECT + g_GameManager.character * SHOTTYPES_PER_CHARACTER];
        for (i = 0; i < SHOTTYPES_PER_CHARACTER; i++, vmList++)
        {
            vmList->flags.colorOp = AnmColorOp_Add;
            vmList->flags.isVisible = true;
            if (i != menu->cursor)
            {
                if (!g_Supervisor.IsHardwareBlendingDisabled())
                {
                    vmList->color = COLOR_SET_ALPHA(COLOR_BLACK, 0xa0);
                }
                else
                {
                    vmList->color = 0xa0d0d0d0;
                }
                vmList->offset = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
            }
            else
            {
                if (!g_Supervisor.IsHardwareBlendingDisabled())
                {
                    vmList->color = 0xff202020;
                }
                else
                {
                    vmList->color = COLOR_WHITE;
                }
                vmList->offset = D3DXVECTOR3(-6.0f, -6.0f, 0.0f);
            }
        }
        if (menu->stateTimer < 30)
        {
            break;
        }
        if (WAS_PRESSED(TH_BUTTON_RETURNMENU))
        {
            menu->menuState = STATE_CHARACTER_SELECT;
            menu->stateTimer = 0;
            for (i = 0; i < ARRAY_SIZE_SIGNED(menu->vms); i++)
            {
                menu->vms[i].pendingInterrupt = 7;
            }
            vmList = &menu->vms[MENU_VMS_SHOTTYPE_SELECT];
            for (i = 0; i < SHOTTYPES_PER_CHARACTER; i++, vmList += 2)
            {
                if (i != g_GameManager.character)
                {
                    vmList[0].pendingInterrupt = 0;
                    vmList[1].pendingInterrupt = 0;
                }
            }
            vmList = &menu->vms[MENU_VMS_DIFFICULTY_SELECT + g_GameManager.difficulty];
            vmList->pendingInterrupt = 0;
            g_SoundPlayer.PlaySoundId(SOUND_MENU_CANCEL);
            g_GameManager.shotType = menu->cursor;
            menu->cursor = g_GameManager.character;
            vmList = &menu->vms[MENU_VMS_CHARACTER_SELECT];
            for (i = 0; i < CHARACTER_COUNT; i++, vmList += 2)
            {
                if (i != menu->cursor)
                {
                    vmList[0].pendingInterrupt = 0;
                    vmList[1].pendingInterrupt = 0;
                }
            }
            break;
        }
        else if (WAS_PRESSED(TH_BUTTON_SELECTMENU))
        {
            g_GameManager.shotType = menu->cursor;

#pragma var_order(refreshRate, averageRefreshRate)
            if (!g_GameManager.isInPracticeMode)
            {
                if (g_GameManager.difficulty < EXTRA)
                {
                    g_GameManager.currentStage = STAGE_INDEX(Stage1);
                }
                else
                {
                    g_GameManager.currentStage = STAGE_INDEX(ExtraStage);
                }
            start_game:
                g_GameManager.livesRemaining = g_Supervisor.cfg.lifeCount;
                g_GameManager.bombsRemaining = g_Supervisor.cfg.bombCount;
                if (g_GameManager.difficulty == EXTRA || g_GameManager.isInPracticeMode)
                {
                    g_GameManager.livesRemaining = DEFAULT_LIFE_COUNT;
                    g_GameManager.bombsRemaining = DEFAULT_BOMB_COUNT;
                }
                g_Supervisor.curState = SUPERVISOR_STATE_GAMEMANAGER;
                g_SoundPlayer.PlaySoundId(SOUND_MENU_SELECT);
                g_GameManager.isInReplay = false;
                
                f32 averageRefreshRate = 0.0f;
                if (menu->refreshRateSampleCount >= 2)
                {
                    for (i = 0; i < menu->refreshRateSampleCount; i++)
                    {
                        averageRefreshRate += menu->refreshRateSamples[i];
                    }
                    averageRefreshRate /= i;
                }
                else
                {
                    averageRefreshRate = 60.0f;
                }

                f32 refreshRate;
                if (averageRefreshRate >= 155.0f)
                    refreshRate = 60.0f / 160.0f;
                else if (averageRefreshRate >= 135.0f)
                    refreshRate = 60.0f / 150.0f;
                else if (averageRefreshRate >= 110.0f)
                    refreshRate = 60.0f / 120.0f;
                else if (averageRefreshRate >= 95.0f)
                    refreshRate = 60.0f / 100.0f;
                else if (averageRefreshRate >= 87.5f)
                    refreshRate = 60.0f / 90.0f;
                else if (averageRefreshRate >= 82.5f)
                    refreshRate = 60.0f / 85.0f;
                else if (averageRefreshRate >= 77.5f)
                    refreshRate = 60.0f / 80.0f;
                else if (averageRefreshRate >= 73.5f)
                    refreshRate = 60.0f / 75.0f;
                else if (averageRefreshRate >= 68.0f)
                    refreshRate = 60.0f / 70.0f;
                else
                    refreshRate = 1.0f;
                DebugPrint("Reflesh Rate = %f\n", 60.0f / refreshRate);
                g_Supervisor.framerateMultiplier = refreshRate;
                g_Supervisor.StopAudio();
                return CHAIN_CALLBACK_RESULT_CONTINUE_AND_REMOVE_JOB;
            }
            menu->menuState = STATE_PRACTICE_STAGE_SELECT;
            menu->stateTimer = 0;
            for (i = 0; i < ARRAY_SIZE_SIGNED(menu->vms); i++)
            {
                menu->vms[i].pendingInterrupt = 19;
            }
            vmList = &menu->vms[MENU_VMS_DIFFICULTY_SELECT + g_GameManager.difficulty];
            vmList->pendingInterrupt = 0;
            vmList = &menu->vms[MENU_VMS_CHARACTER_SELECT];
            for (i = 0; i < CHARACTER_COUNT; i++, vmList += 2)
            {
                if (i != g_GameManager.character)
                {
                    vmList[0].pendingInterrupt = 0;
                    vmList[1].pendingInterrupt = 0;
                }
            }
            vmList = &menu->vms[MENU_VMS_SHOTTYPE_SELECT];
            for (i = 0; i < SHOTTYPES_PER_CHARACTER; i++, vmList += 2)
            {
                if (i != g_GameManager.character)
                {
                    vmList[0].pendingInterrupt = 0;
                    vmList[1].pendingInterrupt = 0;
                }
            }
            menu->cursor = g_GameManager.menuCursorBackup;

#if BUILT_SINCE(102)
            {
                // Before 1.02 the restored cursor is not clamped to the stages cleared.
                i32 stagesCleared =
                    ZUN_MIN(g_GameManager.clrd[CURRENT_SHOTTYPE()].stagesCleared[g_GameManager.difficulty], 6);
                if (g_GameManager.difficulty == EASY && stagesCleared == 6)
                {
                    stagesCleared = 5;
                }
                if (menu->cursor >= stagesCleared)
                {
                    menu->cursor = 0;
                }
            }
#endif
        }
        break;

    case STATE_PRACTICE_STAGE_SELECT: {
        u32 chosenStage = ZUN_MIN(g_GameManager.clrd[CURRENT_SHOTTYPE()].stagesCleared[g_GameManager.difficulty], 6);
        if (g_GameManager.difficulty == EASY && chosenStage == 6)
        {
            chosenStage = 5;
        }
        MoveCursor(menu, chosenStage);
        if (menu->stateTimer < 30)
        {
            break;
        }
        if (WAS_PRESSED(TH_BUTTON_RETURNMENU))
        {
            menu->menuState = STATE_SHOT_SELECT;
            menu->stateTimer = 0;
            for (i = 0; i < ARRAY_SIZE_SIGNED(menu->vms); i++)
            {
                menu->vms[i].pendingInterrupt = 13;
            }
            vmList = &menu->vms[MENU_VMS_DIFFICULTY_SELECT + g_GameManager.difficulty];
            vmList->pendingInterrupt = 0;
            vmList = &menu->vms[MENU_VMS_CHARACTER_SELECT];
            for (i = 0; i < CHARACTER_COUNT; i++, vmList += 2)
            {
                if (i != g_GameManager.character)
                {
                    vmList[0].pendingInterrupt = 0;
                    vmList[1].pendingInterrupt = 0;
                }
            }
            vmList = &menu->vms[MENU_VMS_SHOTTYPE_SELECT];
            for (i = 0; i < SHOTTYPES_PER_CHARACTER; i++, vmList += 2)
            {
                if (i != g_GameManager.character)
                {
                    vmList[0].pendingInterrupt = 0;
                    vmList[1].pendingInterrupt = 0;
                }
            }
            menu->cursor = g_GameManager.shotType;
            g_SoundPlayer.PlaySoundId(SOUND_MENU_SELECT);
            break;
        }
        else if (WAS_PRESSED(TH_BUTTON_SELECTMENU))
        {
            g_GameManager.currentStage = menu->cursor;
            g_GameManager.menuCursorBackup = menu->cursor;
            goto start_game;
        }
        break;
    }

    case STATE_QUIT:
        if (menu->stateTimer >= 60)
        {
            g_Supervisor.curState = SUPERVISOR_STATE_EXITSUCCESS;
            return CHAIN_CALLBACK_RESULT_CONTINUE_AND_REMOVE_JOB;
        }
        break;

    case STATE_RESULTS:
        if (menu->stateTimer >= 60)
        {
            g_Supervisor.curState = SUPERVISOR_STATE_RESULTSCREEN;
            return CHAIN_CALLBACK_RESULT_CONTINUE_AND_REMOVE_JOB;
        }
        break;

    case STATE_MUSIC_ROOM:
        if (menu->stateTimer >= 60)
        {
            g_Supervisor.curState = SUPERVISOR_STATE_MUSICROOM;
            return CHAIN_CALLBACK_RESULT_CONTINUE_AND_REMOVE_JOB;
        }
        break;
    }
    menu->stateTimer++;
    for (i = 0; i < ARRAY_SIZE_SIGNED(menu->vms); i++)
    {
        if (g_AnmManager->ShouldDraw(&menu->vms[i]))
        {
            g_AnmManager->RunAnm(&menu->vms[i]);
        }
    }
    return CHAIN_CALLBACK_RESULT_CONTINUE;
}

static CursorMovement MoveCursor(MainMenu *menu, i32 menuLength)
{
    if (WAS_PRESSED_REPEATING(TH_BUTTON_UP))
    {
        menu->cursor--;
        g_SoundPlayer.PlaySoundId(SOUND_MOVE_CURSOR);
        if (menu->cursor < 0)
        {
            menu->cursor = menuLength - 1;
        }
        if (menu->cursor >= menuLength)
        {
            menu->cursor = 0;
        }
        return CURSOR_MOVE_UP;
    }

    if (WAS_PRESSED_REPEATING(TH_BUTTON_DOWN))
    {
        menu->cursor++;
        g_SoundPlayer.PlaySoundId(SOUND_MOVE_CURSOR);
        if (menu->cursor < 0)
        {
            menu->cursor = menuLength - 1;
        }
        if (menu->cursor >= menuLength)
        {
            menu->cursor = 0;
        }
        return CURSOR_MOVE_DOWN;
    }

    return CURSOR_DONT_MOVE;
}

// Exchanges new binds with old ones unless setting either Shoot or Slow
// because binding them to the same button is used for ShotSlow effect
static void SwapMapping(MainMenu *menu, ControllerButton newMapping, ControllerButton oldMapping, BOOL isBindShotSlow)
{
    if (!isBindShotSlow && menu->controlMapping.shootButton == newMapping)
    {
        menu->controlMapping.shootButton = oldMapping;
    }
    if (menu->controlMapping.bombButton == newMapping)
    {
        menu->controlMapping.bombButton = oldMapping;
    }
    if (!isBindShotSlow && menu->controlMapping.focusButton == newMapping)
    {
        menu->controlMapping.focusButton = oldMapping;
    }
    if (menu->controlMapping.upButton == newMapping)
    {
        menu->controlMapping.upButton = oldMapping;
    }
    if (menu->controlMapping.downButton == newMapping)
    {
        menu->controlMapping.downButton = oldMapping;
    }
    if (menu->controlMapping.leftButton == newMapping)
    {
        menu->controlMapping.leftButton = oldMapping;
    }
    if (menu->controlMapping.rightButton == newMapping)
    {
        menu->controlMapping.rightButton = oldMapping;
    }
    if (menu->controlMapping.menuButton == newMapping)
    {
        menu->controlMapping.menuButton = oldMapping;
    }
#if BUILT_SINCE(102)
    if (menu->controlMapping.skipButton == newMapping)
    {
        menu->controlMapping.skipButton = oldMapping;
    }
#endif
}

static void DrawMenuItem(AnmVm *vm, i32 itemNumber, i32 cursor, D3DCOLOR currentItemColor, D3DCOLOR otherItemColor,
                         i32 sprite)
{
    if (itemNumber == cursor)
    {
        if (!g_Supervisor.IsSoftwareTexturing())
        {
            vm->color = currentItemColor;
        }
        else
        {
            g_AnmManager->SetSprite(vm, vm->baseSpriteId + sprite);
            vm->color = COLOR_COMBINE_ALPHA(COLOR_WHITE, currentItemColor);
        }
        vm->offset = D3DXVECTOR3(-4.0f, -4.0f, 0.0f);
    }
    else
    {
        if (!g_Supervisor.IsSoftwareTexturing())
        {
            vm->color = otherItemColor;
        }
        else
        {
            g_AnmManager->SetSprite(vm, vm->baseSpriteId);
            vm->color = COLOR_COMBINE_ALPHA(COLOR_WHITE, otherItemColor);
        }
        vm->offset = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    }
}

ZunResult MainMenu::LoadTitleScreen()
{
    if (LoadTitleAnm(this) != ZUN_SUCCESS)
    {
        g_Supervisor.curState = SUPERVISOR_STATE_EXITSUCCESS;
        return ZUN_ERROR;
    }
    if (g_Supervisor.startupTimeBeforeMenuMusic > 0)
    {
        DWORD time = timeGetTime();
        while (time - g_Supervisor.startupTimeBeforeMenuMusic >= 0 &&
               time - g_Supervisor.startupTimeBeforeMenuMusic < 3000)
        {
            time = timeGetTime();
        }
        g_Supervisor.startupTimeBeforeMenuMusic = 0;
        g_Supervisor.PlayAudio("bgm/th06_01.mid");
    }
    for (i32 i = 0; i < ARRAY_SIZE_SIGNED(this->vms); i++)
    {
        this->vms[i].pendingInterrupt = 1;
        this->vms[i].flags.colorOp = AnmColorOp_Add;
        if (!g_Supervisor.IsHardwareBlendingDisabled())
        {
            this->vms[i].color = COLOR_BLACK;
        }
        else
        {
            this->vms[i].color = COLOR_WHITE;
        }
        this->vms[i].offset = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    }
    this->menuState = STATE_TITLE_SCREEN;
    return ZUN_SUCCESS;
}

BOOL MainMenu::OnUpdateTitleScreen()
{
    if (this->stateTimer < 30)
    {
        return true;
    }

    // Wait for a key press
    if (!WAS_PRESSED_REPEATING(TH_BUTTON_SELECTMENU | TH_BUTTON_RETURNMENU | TH_BUTTON_Q | TH_BUTTON_S))
    {
        return true;
    }

    this->stateTimer = 0;
    this->menuState = STATE_MAIN_MENU;
    for (i32 i = 0; i < ARRAY_SIZE_SIGNED(this->vms); i++)
    {
        this->vms[i].pendingInterrupt = 2;
    }
    if (!g_Supervisor.IsHardwareBlendingDisabled())
    {
        this->vms[this->cursor].color = COLOR_RED;
    }
    else
    {
        this->vms[this->cursor].color = COLOR_PALE_PINK;
    }
    this->vms[this->cursor].offset = D3DXVECTOR3(-6.0f, -6.0f, 0.0f);

    this->minimumOpacity = 0;
    this->menuTextColor = COLOR_MENU_ACTIVE_BACKGROUND;
    this->numFramesSinceActive = 0;
    this->framesActive = 60;
    return false;
}

#pragma var_order(i, vm)
ZunResult MainMenu::OnUpdateMainMenu()
{
    i32 i = MoveCursor(this, 8);
#if TRIALBUILD
    for (;;)
    {
#endif
        if (this->cursor == MAIN_MENU_CURSOR_EXTRA_START && !g_GameManager.HasExtraUnlocked(REIMU, SHOT_TYPE_A) &&
            !g_GameManager.HasExtraUnlocked(REIMU, SHOT_TYPE_B) &&
            !g_GameManager.HasExtraUnlocked(MARISA, SHOT_TYPE_A) &&
            !g_GameManager.HasExtraUnlocked(MARISA, SHOT_TYPE_B))
        {
            this->cursor += i;
        }
#if TRIALBUILD
        // Practice is unavailable in the trial.
        if (this->cursor != MAIN_MENU_CURSOR_PRACTICE_START)
        {
            break;
        }
        this->cursor += i;
    }
#endif
    AnmVm *vm = this->vms;
    for (i = 0; i < 8; i++, vm++)
    {
        DrawMenuItem(vm, i, this->cursor, COLOR_RED, COLOR_START_MENU_ITEM_INACTIVE, ARRAY_SIZE_SIGNED(this->vms));
    }
    if (this->stateTimer >= 20)
    {
        if (WAS_PRESSED(TH_BUTTON_SELECTMENU))
        {
            switch (this->cursor)
            {
            case MAIN_MENU_CURSOR_START:
                for (i = 0; i < ARRAY_SIZE_SIGNED(this->vms); i++)
                {
                    this->vms[i].pendingInterrupt = 4;
                }
                this->menuState = STATE_DIFFICULTY_SELECT_INIT;
                g_GameManager.isInPracticeMode = false;
                if (g_GameManager.difficulty >= EXTRA)
                {
                    g_GameManager.difficulty = NORMAL;
                }
                if (g_Supervisor.cfg.lastSelectedDifficulty >= EXTRA)
                {
                    g_Supervisor.cfg.lastSelectedDifficulty = NORMAL;
                }
                this->stateTimer = 0;
                this->minimumOpacity = 0x40000000;
                this->menuTextColor = COLOR_BLACK;
                this->numFramesSinceActive = 0;
                this->framesActive = 60;
                g_SoundPlayer.PlaySoundId(SOUND_MENU_SELECT);
                break;

#if !TRIALBUILD
            case MAIN_MENU_CURSOR_EXTRA_START:
                if (g_GameManager.HasExtraUnlocked(REIMU, SHOT_TYPE_A) ||
                    g_GameManager.HasExtraUnlocked(REIMU, SHOT_TYPE_B) ||
                    g_GameManager.HasExtraUnlocked(MARISA, SHOT_TYPE_A) ||
                    g_GameManager.HasExtraUnlocked(MARISA, SHOT_TYPE_B))
                {
                    for (i = 0; i < ARRAY_SIZE_SIGNED(this->vms); i++)
                    {
                        this->vms[i].pendingInterrupt = 4;
                    }
                    this->menuState = STATE_DIFFICULTY_SELECT_INIT;
                    g_GameManager.isInPracticeMode = false;
                    g_GameManager.difficulty = EXTRA;
                    this->stateTimer = 0;
                    this->minimumOpacity = 0x40000000;
                    this->menuTextColor = COLOR_BLACK;
                    this->numFramesSinceActive = 0;
                    this->framesActive = 60;
                    g_SoundPlayer.PlaySoundId(SOUND_MENU_SELECT);
                }
                else
                {
                    g_SoundPlayer.PlaySoundId(SOUND_MENU_CANCEL);
                }
                break;
#endif

            case MAIN_MENU_CURSOR_PRACTICE_START:
                g_GameManager.isInPracticeMode = true;
                for (i = 0; i < ARRAY_SIZE_SIGNED(this->vms); i++)
                {
                    this->vms[i].pendingInterrupt = 4;
                }
                this->menuState = STATE_DIFFICULTY_SELECT_INIT;
                if (g_GameManager.difficulty >= EXTRA)
                {
                    g_GameManager.difficulty = NORMAL;
                }
                if (g_Supervisor.cfg.lastSelectedDifficulty >= EXTRA)
                {
                    g_Supervisor.cfg.lastSelectedDifficulty = NORMAL;
                }
                this->stateTimer = 0;
                this->minimumOpacity = 0x40000000;
                this->menuTextColor = COLOR_BLACK;
                this->numFramesSinceActive = 0;
                this->framesActive = 60;
                g_SoundPlayer.PlaySoundId(SOUND_MENU_SELECT);
                break;

            case MAIN_MENU_CURSOR_REPLAY:
                for (i = 0; i < ARRAY_SIZE_SIGNED(this->vms); i++)
                {
                    this->vms[i].pendingInterrupt = 4;
                }
                this->menuState = STATE_REPLAY_SELECT_INIT;
                g_GameManager.isInPracticeMode = false;
                this->stateTimer = 0;
                this->minimumOpacity = 0x40000000;
                this->menuTextColor = COLOR_BLACK;
                this->numFramesSinceActive = 0;
                this->framesActive = 60;
                g_SoundPlayer.PlaySoundId(SOUND_MENU_SELECT);
                break;

            case MAIN_MENU_CURSOR_RESULTS:
                for (i = 0; i < ARRAY_SIZE_SIGNED(this->vms); i++)
                {
                    this->vms[i].pendingInterrupt = 4;
                }
                this->menuState = STATE_RESULTS;
                this->stateTimer = 0;
                this->minimumOpacity = 0x40000000;
                this->menuTextColor = COLOR_BLACK;
                this->numFramesSinceActive = 0;
                this->framesActive = 60;
                g_SoundPlayer.PlaySoundId(SOUND_MENU_SELECT);
                break;

            case MAIN_MENU_CURSOR_MUSIC_ROOM:
                this->menuState = STATE_MUSIC_ROOM;
                this->stateTimer = 0;
                for (i = 0; i < ARRAY_SIZE_SIGNED(this->vms); i++)
                {
                    this->vms[i].pendingInterrupt = 4;
                }
                g_SoundPlayer.PlaySoundId(SOUND_MENU_SELECT);
                break;

            case MAIN_MENU_CURSOR_OPTION:
                this->menuState = STATE_OPTIONS;
                this->stateTimer = 0;
                for (i = 0; i < ARRAY_SIZE_SIGNED(this->vms); i++)
                {
                    this->vms[i].pendingInterrupt = 3;
                }
                this->cursor = OPTIONS_CURSOR_LIFE_COUNT;
                this->prevColorMode = g_Supervisor.cfg.colorMode;
                this->newWindowMode = g_Supervisor.cfg.windowMode;
                this->newFrameskipConfig = g_Supervisor.cfg.frameskipConfig;
                g_SoundPlayer.PlaySoundId(SOUND_MENU_SELECT);
                break;

            case MAIN_MENU_CURSOR_QUIT:
                this->menuState = STATE_QUIT;
                this->stateTimer = 0;
                for (i = 0; i < ARRAY_SIZE_SIGNED(this->vms); i++)
                {
                    this->vms[i].pendingInterrupt = 4;
                }
                g_SoundPlayer.PlaySoundId(SOUND_MENU_CANCEL);
                break;
            }
        }
        if (WAS_PRESSED(TH_BUTTON_Q))
        {
            this->menuState = STATE_QUIT;
            this->stateTimer = 0;
            for (i = 0; i < ARRAY_SIZE_SIGNED(this->vms); i++)
            {
                this->vms[i].pendingInterrupt = 4;
            }
            g_SoundPlayer.PlaySoundId(SOUND_MENU_CANCEL);
        }
        if (WAS_PRESSED(TH_BUTTON_RETURNMENU))
        {
            this->cursor = MAIN_MENU_CURSOR_QUIT;
            g_SoundPlayer.PlaySoundId(SOUND_MENU_CANCEL);
        }
    }
    return ZUN_SUCCESS;
}

#pragma var_order(anmVm, i, replayFileHandle, replayFileIdx, replayData, replayFilePath, replayFileInfo)
BOOL MainMenu::OnUpdateReplaySelect()
{
    AnmVm *anmVm;
    i32 i;
    HANDLE replayFileHandle;
    u32 replayFileIdx;
    ReplayData *replayData;
    char replayFilePath[64];
    WIN32_FIND_DATA replayFileInfo;

    switch (this->menuState)
    {
    case STATE_REPLAY_SELECT_INIT:
        if (this->stateTimer == 60)
        {
            if (LoadReplayMenu(this) != ZUN_SUCCESS)
            {
                g_GameErrorContext.Log(TH_ERR_MAINMENU_LOAD_SELECT_SCREEN_FAILED);
                g_Supervisor.curState = SUPERVISOR_STATE_EXITSUCCESS;
                return false;
            }
            else
            {
                replayFileIdx = 0;
                for (i = 0; i < REPLAYS_PER_PAGE; i++)
                {
                    sprintf(replayFilePath, "./replay/th6_%.2d.rpy", i + 1);
#if BUILT_SINCE(100)
                    replayData = (ReplayData *)FileSystem::OpenPath(replayFilePath, EXTERNAL_FILE);
#else
                    replayData = (ReplayData *)FileSystem::OpenPath(replayFilePath);
#endif
                    if (replayData == NULL)
                    {
                        continue;
                    }
                    if (ValidateReplayData(replayData, g_ReadFileSize) == ZUN_SUCCESS)
                    {
                        this->replayFileData[replayFileIdx] = *replayData;
                        strcpy(this->replayFilePaths[replayFileIdx], replayFilePath);
                        sprintf(this->replayNames[replayFileIdx], "No.%.2d", i + 1);
                        replayFileIdx++;
                    }
                    ZUN_FREE(replayData);
                }
                _mkdir("./replay");
                _chdir("./replay");
                replayFileHandle = FindFirstFile("th6_ud????.rpy", &replayFileInfo);
                if (replayFileHandle != INVALID_HANDLE_VALUE)
                {
                    for (i = 0; i < USER_REPLAY_COUNT; i++)
                    {
#if BUILT_SINCE(100)
                        replayData = (ReplayData *)FileSystem::OpenPath(replayFileInfo.cFileName, EXTERNAL_FILE);
#else
                        replayData = (ReplayData *)FileSystem::OpenPath(replayFileInfo.cFileName);
#endif
                        if (replayData == NULL)
                        {
                            continue;
                        }
                        if (ValidateReplayData(replayData, g_ReadFileSize) == ZUN_SUCCESS)
                        {
                            this->replayFileData[replayFileIdx] = *replayData;
                            sprintf(this->replayFilePaths[replayFileIdx], "./replay/%s", replayFileInfo.cFileName);
                            sprintf(this->replayNames[replayFileIdx], "User ");
                            replayFileIdx++;
                        }
                        ZUN_FREE(replayData);
                        if (!FindNextFile(replayFileHandle, &replayFileInfo))
                        {
                            break;
                        }
                    }
                }
                FindClose(replayFileHandle);
                _chdir("../");
                this->replayFilesNum = replayFileIdx;
                this->minimumOpacity = 0;
                this->framesInactive = this->framesActive;
                this->framesActive = 0;
                this->menuState = STATE_REPLAY_SELECT_CHOOSE_REPLAY;
                anmVm = this->vms;
                for (i = 0; i < ARRAY_SIZE_SIGNED(this->vms); i++, anmVm++)
                {
                    anmVm->pendingInterrupt = 15;
                }
                this->cursor = 0;
            }
            break;
        }
        break;

    case STATE_REPLAY_SELECT_EXIT:
        if (this->stateTimer == 36)
        {
            this->menuState = STATE_TITLE_SCREEN_INIT;
            this->stateTimer = 0;
        }
        break;

    case STATE_REPLAY_SELECT_CHOOSE_REPLAY:
        if (this->stateTimer < 40)
        {
            break;
        }
        if (this->replayFilesNum != NULL)
        {
            MoveCursor(this, this->replayFilesNum);
            this->chosenReplay = this->cursor;
            if (WAS_PRESSED(TH_BUTTON_SELECTMENU))
            {
                this->menuState = STATE_REPLAY_SELECT_CHOOSE_STAGE;
                anmVm = &(this->vms[MENU_VMS_REPLAY + 1]);
                for (i = 0; i < 25; i++, anmVm++)
                {
                    anmVm->pendingInterrupt = 17;
                }
                anmVm = &this->vms[(MENU_VMS_REPLAY + 3) + this->chosenReplay];
                anmVm->pendingInterrupt = 16;
                this->stateTimer = 0;
                this->cursor = 0;
                g_SoundPlayer.PlaySoundId(SOUND_MENU_SELECT);
                this->currentReplay =
#if BUILT_SINCE(100)
                    (ReplayData *)FileSystem::OpenPath(this->replayFilePaths[this->chosenReplay], EXTERNAL_FILE);
#else
                    (ReplayData *)FileSystem::OpenPath(this->replayFilePaths[this->chosenReplay]);
#endif
                ValidateReplayData(this->currentReplay, g_ReadFileSize);
                for (i = 0; i < STAGE_COUNT; i++)
                {
                    if (this->currentReplay->stageReplayData[i] != NULL)
                    {
                        this->currentReplay->stageReplayData[i] =
                            OFFSET_PTR(ReplayStageData *, this->currentReplay, this->currentReplay->stageReplayData[i]);
                    }
                }

                while (this->replayFileData[this->chosenReplay].stageReplayData[this->cursor] == NULL)
                {
                    if (++this->cursor >= STAGE_COUNT)
                    {
                        return ZUN_SUCCESS;
                    }
                }
            }
        }
        if (WAS_PRESSED(TH_BUTTON_RETURNMENU))
        {
            this->menuState = STATE_REPLAY_SELECT_EXIT;
            this->stateTimer = 0;
            for (i = 0; i < ARRAY_SIZE_SIGNED(this->vms); i++)
            {
                this->vms[i].pendingInterrupt = 4;
            }
            g_SoundPlayer.PlaySoundId(SOUND_MENU_CANCEL);
            this->cursor = MAIN_MENU_CURSOR_START;
            break;
        }
        break;

    case STATE_REPLAY_SELECT_CHOOSE_STAGE:
        if (this->stateTimer < 40)
        {
            break;
        }
        i = MoveCursor(this, STAGE_COUNT);
        if (CURSOR_MOVING_UP(i))
        {
            while (this->replayFileData[this->chosenReplay].stageReplayData[this->cursor] == NULL)
            {
                if (--this->cursor < 0)
                {
                    this->cursor = STAGE_COUNT - 1;
                }
            }
        }
        else if (CURSOR_MOVING_DOWN(i))
        {
            while (this->replayFileData[this->chosenReplay].stageReplayData[this->cursor] == NULL)
            {
                if (++this->cursor >= STAGE_COUNT)
                {
                    this->cursor = 0;
                }
            }
        }
        if (WAS_PRESSED(TH_BUTTON_SELECTMENU) && this->currentReplay[this->cursor].stageReplayData != NULL
#if TRIALBUILD
            && this->cursor < STAGE_INDEX(Stage4)
#endif
        )
        {
            g_GameManager.isInReplay = true;
            g_Supervisor.framerateMultiplier = 1.0f;
            strcpy(g_GameManager.replayPath, this->replayFilePaths[this->chosenReplay]);
            g_GameManager.difficulty = this->currentReplay->difficulty;
            g_GameManager.character = this->currentReplay->shottypeId / SHOTTYPES_PER_CHARACTER;
            g_GameManager.shotType = this->currentReplay->shottypeId % SHOTTYPES_PER_CHARACTER;
#if BUILT_SINCE(102g)
            i = 0;
            while (this->currentReplay->stageReplayData[i] == NULL)
            {
                i++;
            }
            g_GameManager.livesRemaining = this->currentReplay->stageReplayData[i]->livesRemaining;
            g_GameManager.bombsRemaining = this->currentReplay->stageReplayData[i]->bombsRemaining;
#endif
            ZUN_FREE(this->currentReplay);
            this->currentReplay = NULL;
            g_GameManager.currentStage = this->cursor;
            g_Supervisor.curState = SUPERVISOR_STATE_GAMEMANAGER;
            return true;
        }
        if (WAS_PRESSED(TH_BUTTON_RETURNMENU))
        {
            ZUN_FREE(this->currentReplay);
            this->currentReplay = NULL;
            this->menuState = STATE_REPLAY_SELECT_CHOOSE_REPLAY;
            this->stateTimer = 0;
            for (i = 0; i < ARRAY_SIZE_SIGNED(this->vms); i++)
            {
                this->vms[i].pendingInterrupt = 4;
            }
            g_SoundPlayer.PlaySoundId(SOUND_MENU_CANCEL);
            this->menuState = STATE_REPLAY_SELECT_CHOOSE_REPLAY;
            anmVm = this->vms;
            for (i = 0; i < ARRAY_SIZE_SIGNED(this->vms); i++, anmVm++)
            {
                anmVm->pendingInterrupt = 15;
            }
            this->cursor = this->chosenReplay;
        }
    }
    return false;
}

#pragma var_order(vm, i, replayAmount)
ZunResult MainMenu::OnDrawReplaySelect()
{
    static const char *g_StageList[] = {"Stage1", "Stage2", "Stage3", "Stage4", "Stage5", "Stage6", "Extra "};
    static const char *g_ShortCharacterList[] = {"ReimuA ", "ReimuB ", "MarisaA", "MarisaB"};
    static const char *g_DifficultyList[] = {"Easy   ", "Normal ", "Hard   ", "Lunatic", "Extra  "};

    i32 replayAmount;
    i32 i;
    AnmVm *vm;

    vm = &this->vms[MENU_VMS_REPLAY + 2];
    g_AsciiManager.Printf(&vm->pos, "No.   Name      Date     Player   Rank");

    for (i = this->chosenReplay - this->chosenReplay % REPLAYS_PER_PAGE, replayAmount = i;
         i < replayAmount + REPLAYS_PER_PAGE; i++)
    {
        if (i >= this->replayFilesNum)
        {
            break;
        }
        vm++;
        if (!g_Supervisor.IsSoftwareTexturing())
        {
            if (i == this->chosenReplay)
            {
                g_AsciiManager.color = COLOR_LIGHT_RED;
            }
            else
            {
                g_AsciiManager.color = COLOR_GREY;
            }
        }
        else
        {
            BOOL isSelected = (i == this->chosenReplay);
            g_AsciiManager.SetIsSelected(isSelected);

            if (i == this->chosenReplay)
            {
                g_AsciiManager.color = COLOR_WHITE;
            }
            else
            {
                g_AsciiManager.color = COLOR_GREY;
            }
        }

        g_AsciiManager.Printf(&vm->pos, "%s %8s  %8s %7s  %7s", this->replayNames[i],
                                     this->replayFileData[i].name, this->replayFileData[i].date,
                                     g_ShortCharacterList[this->replayFileData[i].shottypeId],
                                     g_DifficultyList[this->replayFileData[i].difficulty]);
    }
    if (this->menuState == STATE_REPLAY_SELECT_CHOOSE_STAGE && this->currentReplay)
    {
        g_AsciiManager.color = COLOR_WHITE;
        g_AsciiManager.SetIsSelected(false);

        vm = &this->vms[MENU_VMS_REPLAY + 1];
        g_AsciiManager.Printf(&vm->pos, "       %2.3f%%", this->currentReplay->slowdownRate);

        vm = &this->vms[MENU_VMS_REPLAY + 18];
        g_AsciiManager.Printf(&vm->pos, "Stage  LastScore");

#if BUILT_SINCE(102g)
        for (i = 0; i < 7; i++)
#else
        // Builds prior to 1.02g (including 1.02d and 1.02f) had a bug where stage details on replay pages after the
        // first were not displayed.
        for (i = this->chosenReplay - this->chosenReplay % REPLAYS_PER_PAGE; i < 7; i++)
#endif
        {
            vm++;
            if (!g_Supervisor.IsSoftwareTexturing())
            {
                if (i == this->cursor)
                {
                    g_AsciiManager.color = COLOR_LIGHT_RED;
                }
                else
                {
                    g_AsciiManager.color = COLOR_GREY;
                }
            }
            else
            {
                BOOL isSelected = (i == this->cursor);
                g_AsciiManager.SetIsSelected(isSelected);
                if (i == this->cursor)
                {
                    g_AsciiManager.color = COLOR_WHITE;
                }
                else
                {
                    g_AsciiManager.color = COLOR_GREY;
                }
            }
            if (this->currentReplay->stageReplayData[i])
            {
                g_AsciiManager.Printf(&vm->pos, "%s %9d", g_StageList[i],
                                             this->currentReplay->stageReplayData[i]->score);
            }
            else
            {
                g_AsciiManager.Printf(&vm->pos, "%s ---------", g_StageList[i]);
            }
        }
    }
    g_AsciiManager.color = COLOR_WHITE;
    g_AsciiManager.SetIsSelected(false);
    return ZUN_SUCCESS;
}

void MainMenu::ColorMenuItem(AnmVm *vm, i32 item, i32 subItem, i32 subItemSelected)
{
    if (subItem != subItemSelected)
    {
        if (!g_Supervisor.IsSoftwareTexturing())
        {
            vm->color = COLOR_MENU_ITEM_DEFAULT;
        }
        else
        {
            g_AnmManager->SetSprite(vm, vm->baseSpriteId);
        }
        vm->scaleX = 1.0f;
        vm->scaleY = 1.0f;
        vm->offset = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    }
    else
    {
        if (!g_Supervisor.IsSoftwareTexturing())
        {
            vm->color = COLOR_MENU_ITEM_HIGHLIGHT;
        }
        else if (vm->baseSpriteId < ANM_OFFSET_TITLE04)
        {
            g_AnmManager->SetSprite(vm, vm->baseSpriteId + (ANM_OFFSET_TITLE01S - ANM_OFFSET_TITLE01));
        }
        else
        {
            g_AnmManager->SetSprite(vm, vm->baseSpriteId + (ANM_OFFSET_TITLE04S - ANM_OFFSET_TITLE04));
        }
        vm->offset = D3DXVECTOR3(-2.0f, -2.0f, 0.0f);
    }

    if (item != this->cursor)
    {
        if (!g_Supervisor.IsHardwareBlendingDisabled())
        {
            vm->color = COLOR_SET_ALPHA(vm->color, 0x80);
        }
        else
        {
            vm->color = COLOR_SET_ALPHA(vm->color, 0x80);
        }

        vm->offset += D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    }
    else
    {
        if (!g_Supervisor.IsHardwareBlendingDisabled())
        {
            vm->color = COLOR_SET_ALPHA(vm->color, 0xff);
        }
        else
        {
            vm->color = COLOR_SET_ALPHA(vm->color, 0xff);
        }

        vm->offset += D3DXVECTOR3(-4.0f, -4.0f, 0.0f);
    }
}

#pragma var_order(i, optionsVm)
BOOL MainMenu::OnUpdateOptionsMenu()
{
    AnmVm *optionsVm;
    i32 i;

    MoveCursor(this, ENUM_VALUE_COUNT(OptionsChoices));
    optionsVm = &this->vms[8];
    for (i = 0; i < ENUM_VALUE_COUNT(OptionsChoices); i++)
    {
        if (i >= 5 && i <= 7)
        {
            this->ColorMenuItem(&this->vms[i + (MENU_VMS_SCREEN_MODE - 5)], i, i, this->cursor);
        }
        else
        {
            this->ColorMenuItem(optionsVm, i, i, this->cursor);
            optionsVm++;
        }
    }

    for (i = 0; i < 5; i++, optionsVm++)
    {
        this->ColorMenuItem(optionsVm, OPTIONS_CURSOR_LIFE_COUNT, i, g_Supervisor.cfg.lifeCount);
    }

    for (i = 0; i < 4; i++, optionsVm++)
    {
        this->ColorMenuItem(optionsVm, OPTIONS_CURSOR_BOMB_COUNT, i, g_Supervisor.cfg.bombCount);
    }
    for (i = 0; i < ENUM_VALUE_COUNT(ConfigColorMode); i++, optionsVm++)
    {
        this->ColorMenuItem(optionsVm, OPTIONS_CURSOR_COLOR_MODE, i, g_Supervisor.cfg.colorMode);
    }
    for (i = 0; i < ENUM_VALUE_COUNT(SfxMode); i++, optionsVm++)
    {
        this->ColorMenuItem(optionsVm, OPTIONS_CURSOR_PLAY_SOUNDS, i, g_Supervisor.cfg.playSounds);
    }
    optionsVm = &this->vms[MENU_VMS_SCREEN_MODE + 5];

    for (i = 0; i < ENUM_VALUE_COUNT(MusicMode); i++, optionsVm++)
    {
        this->ColorMenuItem(optionsVm, OPTIONS_CURSOR_MUSIC_MODE, i, g_Supervisor.cfg.musicMode);
    }
    optionsVm = &this->vms[MENU_VMS_SCREEN_MODE + 3];
    for (i = 0; i < ENUM_VALUE_COUNT(WindowedMode); i++, optionsVm++)
    {
        this->ColorMenuItem(optionsVm, OPTIONS_CURSOR_WINDOW_MODE, i, this->newWindowMode);
    }
    if (this->stateTimer >= 32)
    {
        if (WAS_PRESSED_REPEATING(TH_BUTTON_LEFT))
        {
            switch (this->cursor)
            {
            case OPTIONS_CURSOR_LIFE_COUNT:
                g_SoundPlayer.PlaySoundId(SOUND_MOVE_CURSOR);
                if (g_Supervisor.cfg.lifeCount <= 0)
                {
                    g_Supervisor.cfg.lifeCount = 5;
                }
                g_Supervisor.cfg.lifeCount -= 1;
                break;

            case OPTIONS_CURSOR_BOMB_COUNT:
                g_SoundPlayer.PlaySoundId(SOUND_MOVE_CURSOR);
                if (g_Supervisor.cfg.bombCount <= 0)
                {
                    g_Supervisor.cfg.bombCount = 4;
                }
                g_Supervisor.cfg.bombCount -= 1;
                break;

            case OPTIONS_CURSOR_COLOR_MODE:
                g_SoundPlayer.PlaySoundId(SOUND_MOVE_CURSOR);
                if (g_Supervisor.cfg.colorMode <= 0)
                {
                    g_Supervisor.cfg.colorMode = ENUM_VALUE_COUNT(ConfigColorMode);
                }
                g_Supervisor.cfg.colorMode -= 1;
                break;

            case OPTIONS_CURSOR_MUSIC_MODE:
                g_SoundPlayer.PlaySoundId(SOUND_MOVE_CURSOR);
                g_Supervisor.StopAudio();
                if (g_Supervisor.cfg.musicMode <= 0)
                {
                    g_Supervisor.cfg.musicMode = ENUM_VALUE_COUNT(MusicMode);
                }
                g_Supervisor.cfg.musicMode -= 1;
                g_Supervisor.SetupMidiPlayback("bgm/th06_01.mid");
                g_Supervisor.PlayAudio("bgm/th06_01.mid");
                break;

            case OPTIONS_CURSOR_PLAY_SOUNDS:
                g_SoundPlayer.PlaySoundId(SOUND_MOVE_CURSOR);
                if (g_Supervisor.cfg.playSounds <= 0)
                {
                    g_Supervisor.cfg.playSounds = ENUM_VALUE_COUNT(SfxMode);
                }
                g_Supervisor.cfg.playSounds -= 1;
                break;

            case OPTIONS_CURSOR_WINDOW_MODE:
                g_SoundPlayer.PlaySoundId(SOUND_MOVE_CURSOR);
                if (this->newWindowMode <= 0)
                {
                    this->newWindowMode = ENUM_VALUE_COUNT(WindowedMode);
                }
                this->newWindowMode -= 1;
                break;
            }
        }
        if (WAS_PRESSED(TH_BUTTON_RETURNMENU))
        {
            this->cursor = OPTIONS_CURSOR_EXIT;
            g_SoundPlayer.PlaySoundId(SOUND_MENU_CANCEL);
        }
        if (WAS_PRESSED_REPEATING(TH_BUTTON_RIGHT))
        {
            switch (this->cursor)
            {
            case OPTIONS_CURSOR_LIFE_COUNT:
                g_SoundPlayer.PlaySoundId(SOUND_MOVE_CURSOR);
                g_Supervisor.cfg.lifeCount += 1;
                if (g_Supervisor.cfg.lifeCount >= 5)
                {
                    g_Supervisor.cfg.lifeCount = 0;
                }
                break;

            case OPTIONS_CURSOR_BOMB_COUNT:
                g_SoundPlayer.PlaySoundId(SOUND_MOVE_CURSOR);
                g_Supervisor.cfg.bombCount += 1;
                if (g_Supervisor.cfg.bombCount >= 4)
                {
                    g_Supervisor.cfg.bombCount = 0;
                }
                break;

            case OPTIONS_CURSOR_COLOR_MODE:
                g_SoundPlayer.PlaySoundId(SOUND_MOVE_CURSOR);
                g_Supervisor.cfg.colorMode += 1;
                if (g_Supervisor.cfg.colorMode >= ENUM_VALUE_COUNT(ConfigColorMode))
                {
                    g_Supervisor.cfg.colorMode = 0;
                }
                break;

            case OPTIONS_CURSOR_MUSIC_MODE:
                g_SoundPlayer.PlaySoundId(SOUND_MOVE_CURSOR);
                g_Supervisor.StopAudio();
                g_Supervisor.cfg.musicMode += 1;
                if (g_Supervisor.cfg.musicMode >= ENUM_VALUE_COUNT(MusicMode))
                {
                    g_Supervisor.cfg.musicMode = 0;
                }
                g_Supervisor.SetupMidiPlayback("bgm/th06_01.mid");
                g_Supervisor.PlayAudio("bgm/th06_01.mid");
                break;

            case OPTIONS_CURSOR_PLAY_SOUNDS:
                g_SoundPlayer.PlaySoundId(SOUND_MOVE_CURSOR);
                g_Supervisor.cfg.playSounds += 1;
                if (g_Supervisor.cfg.playSounds >= ENUM_VALUE_COUNT(SfxMode))
                {
                    g_Supervisor.cfg.playSounds = 0;
                }
                break;

            case OPTIONS_CURSOR_WINDOW_MODE:
                g_SoundPlayer.PlaySoundId(SOUND_MOVE_CURSOR);
                this->newWindowMode += 1;
                if (this->newWindowMode >= ENUM_VALUE_COUNT(WindowedMode))
                {
                    this->newWindowMode = 0;
                }
                break;
            }
        }
        if (WAS_PRESSED(TH_BUTTON_SELECTMENU))
        {
            switch (this->cursor)
            {
            case OPTIONS_CURSOR_KEY_CONFIG:
                this->menuState = STATE_KEY_CONFIG;
                this->stateTimer = 0;
                for (i = 0; i < ARRAY_SIZE_SIGNED(this->vms); i++)
                {
                    this->vms[i].pendingInterrupt = 5;
                }
                this->cursor = TH_BUTTON_SHOOT_IDX;
                g_SoundPlayer.PlaySoundId(SOUND_MENU_SELECT);

                this->controlMapping = g_ControllerMapping;

                g_ControllerMapping.upButton = INVALID_BUTTON;
                g_ControllerMapping.downButton = INVALID_BUTTON;
                break;

            case OPTIONS_CURSOR_SET_DEFAULT:
                g_Supervisor.StopAudio();
                g_Supervisor.cfg.lifeCount = DEFAULT_LIFE_COUNT;
                g_Supervisor.cfg.bombCount = DEFAULT_BOMB_COUNT;
                g_Supervisor.cfg.musicMode = WAV;
                g_Supervisor.cfg.playSounds = true;
                g_Supervisor.cfg.lastSelectedDifficulty = NORMAL;
                g_Supervisor.cfg.windowMode = FULLSCREEN_MODE;
                g_Supervisor.cfg.frameskipConfig = 0;
                g_Supervisor.SetupMidiPlayback("bgm/th06_01.mid");
                g_Supervisor.PlayAudio("bgm/th06_01.mid");
                break;

            case OPTIONS_CURSOR_EXIT:
                this->menuState = STATE_MAIN_MENU;
                this->stateTimer = 0;
                for (i = 0; i < ARRAY_SIZE_SIGNED(this->vms); i++)
                {
                    this->vms[i].pendingInterrupt = 2;
                }
                this->cursor = MAIN_MENU_CURSOR_OPTION;
                g_SoundPlayer.PlaySoundId(SOUND_MENU_CANCEL);

                // Check if any options changed that require reloading the window
                if (this->prevColorMode != g_Supervisor.cfg.colorMode ||
                    this->newWindowMode != g_Supervisor.cfg.windowMode ||
                    this->newFrameskipConfig != g_Supervisor.cfg.frameskipConfig)
                {
                    g_Supervisor.cfg.frameskipConfig = this->newFrameskipConfig;
                    g_Supervisor.cfg.windowMode = this->newWindowMode;
                    g_Supervisor.curState = SUPERVISOR_STATE_EXITERROR;
                    return true;
                }
                break;
            }
        }
    }
    return false;
}

#pragma var_order(i, alpha, shottype, reachedStage, textPos)
ZunResult MainMenu::OnDrawDefault()
{
    if (this->menuState == STATE_PRACTICE_STAGE_SELECT)
    {
        D3DXVECTOR3 textPos(320.0f, 200.0f, 0.0f);
        u32 alpha = this->stateTimer < 30 ? RAMP_UP(255, this->stateTimer, 30) : 255;
        i32 shottype = CURRENT_SHOTTYPE();

        i32 reachedStage = ZUN_MIN(g_GameManager.clrd[shottype].stagesCleared[g_GameManager.difficulty], 6);
        if (g_GameManager.difficulty == EASY && reachedStage == 6)
        {
            reachedStage = 5;
        }

        i32 i;
        for (i = 0; i < reachedStage; i++)
        {
            if (i == this->cursor)
            {
                g_AsciiManager.color = COLOR_SET_ALPHA(0x00C0F0F0, alpha);
            }
            else
            {
                g_AsciiManager.color = COLOR_SET_ALPHA(0x0080C0C0, alpha >> 1);
            }
            g_AsciiManager.Printf(&textPos, "STAGE %d  %.9d", i + 1,
                                         g_GameManager.pscr[shottype][i][g_GameManager.difficulty].score);
            textPos.y += 24.0f;
        }
        g_AsciiManager.color = COLOR_WHITE;
    }
    return ZUN_SUCCESS;
}

#pragma var_order(alpha, window, i, vm)
ChainCallbackResult MainMenu_OnDraw(MainMenu *menu)
{
    AnmVm *vm;
    i32 i;
    FloatRect window;
    u32 alpha;

    vm = menu->vms;
    window.left = 0.0f;
    window.top = 0.0f;
    window.right = GAME_WINDOW_WIDTH;
    window.bottom = GAME_WINDOW_HEIGHT;
    if (menu->menuState == STATE_TITLE_SCREEN_INIT)
    {
        return CHAIN_CALLBACK_RESULT_CONTINUE;
    }
    g_AnmManager->ClearTexture();
    g_AnmManager->CopySurfaceToBackBuffer(0, 0, 0, 0, 0);
    if (menu->framesActive != 0)
    {
        if (menu->numFramesSinceActive < menu->framesActive)
        {
            menu->numFramesSinceActive++;
        }
        alpha = COLOR_ALPHA(menu->menuTextColor) - COLOR_ALPHA(menu->minimumOpacity);
        ScreenEffect_DrawRect(&window, COLOR_SET_ALPHA(menu->menuTextColor,
                                                       alpha * menu->numFramesSinceActive / menu->framesActive +
                                                           COLOR_ALPHA(menu->minimumOpacity)));
    }
    else if (menu->numFramesSinceActive != 0)
    {
        menu->numFramesSinceActive--;
        alpha = COLOR_ALPHA(menu->menuTextColor) - COLOR_ALPHA(menu->minimumOpacity);
        ScreenEffect_DrawRect(&window, COLOR_SET_ALPHA(menu->menuTextColor, alpha * menu->numFramesSinceActive /
                                                                                    menu->framesInactive +
                                                                                COLOR_ALPHA(menu->minimumOpacity)));
    }
    for (i = 0; i < MENU_VMS_REPLAY + 2; i++, vm++)
    {
        if (g_AnmManager->ShouldDraw(vm))
        {
            D3DXVECTOR3 posBackup = vm->pos;
            vm->pos += vm->offset;
            g_AnmManager->Draw2DRotated(vm);
            vm->pos = posBackup;
        }
    }
    switch (menu->menuState)
    {
    case STATE_REPLAY_SELECT_CHOOSE_REPLAY:
    case STATE_REPLAY_SELECT_EXIT:
    case STATE_REPLAY_SELECT_CHOOSE_STAGE:
        menu->OnDrawReplaySelect();
    default:
        menu->OnDrawDefault();
    }
    return CHAIN_CALLBACK_RESULT_CONTINUE;
}

ZunResult LoadTitleAnm(MainMenu *menu)
{
    i32 i;

    g_Supervisor.LoadPbg3(PBG3_INDEX_TL, TH_TL_DAT_FILE);
    for (i = ANM_FILE_SELECT01; i <= ANM_FILE_REPLAY; i++)
    {
        g_AnmManager->UnloadAnm(i);
    }
    if (g_AnmManager->LoadAnm(ANM_FILE_TITLE01, "data/title01.anm", ANM_OFFSET_TITLE01) != ZUN_SUCCESS)
    {
        return ZUN_ERROR;
    }
    if (g_AnmManager->LoadAnm(ANM_FILE_TITLE02, "data/title02.anm", ANM_OFFSET_TITLE02) != ZUN_SUCCESS)
    {
        return ZUN_ERROR;
    }
    if (g_AnmManager->LoadAnm(ANM_FILE_TITLE03, "data/title03.anm", ANM_OFFSET_TITLE03) != ZUN_SUCCESS)
    {
        return ZUN_ERROR;
    }
    if (g_AnmManager->LoadAnm(ANM_FILE_TITLE04, "data/title04.anm", ANM_OFFSET_TITLE04) != ZUN_SUCCESS)
    {
        return ZUN_ERROR;
    }
    if (g_AnmManager->LoadAnm(ANM_FILE_TITLE01S, "data/title01s.anm", ANM_OFFSET_TITLE01S) != ZUN_SUCCESS)
    {
        return ZUN_ERROR;
    }
    if (g_AnmManager->LoadAnm(ANM_FILE_TITLE04S, "data/title04s.anm", ANM_OFFSET_TITLE04S) != ZUN_SUCCESS)
    {
        return ZUN_ERROR;
    }

    for (i = 0; i < MENU_VMS_TITLE_COUNT; i++)
    {
        g_AnmManager->SetNewScript(&menu->vms[i], ANM_SCRIPT_TITLE01_START + i);
        menu->vms[i].flags.isVisible = false;
        menu->vms[i].baseSpriteId = menu->vms[i].spriteId;
        menu->vms[i].flags.zWriteDisable = true;
    }

    if (g_AnmManager->LoadSurface(0, "data/title/title00.jpg") != ZUN_SUCCESS)
    {
        return ZUN_ERROR;
    }

    return ZUN_SUCCESS;
}

ZunResult LoadDiffCharSelect(MainMenu *menu)
{
    AnmVm *vm;
    i32 i;

    for (i = ANM_FILE_TITLE01; i <= ANM_FILE_TITLE04; i++)
    {
        g_AnmManager->UnloadAnm(i);
    }
    if (g_AnmManager->LoadSurface(0, "data/title/select00.jpg") != ZUN_SUCCESS)
    {
        return ZUN_ERROR;
    }
    if (g_AnmManager->LoadAnm(ANM_FILE_SELECT01, "data/select01.anm", ANM_OFFSET_SELECT01) != ZUN_SUCCESS)
    {
        return ZUN_ERROR;
    }
    if (g_AnmManager->LoadAnm(ANM_FILE_SELECT02, "data/select02.anm", ANM_OFFSET_SELECT02) != ZUN_SUCCESS)
    {
        return ZUN_ERROR;
    }
    if (g_AnmManager->LoadAnm(ANM_FILE_SELECT03, "data/select03.anm", ANM_OFFSET_SELECT03) != ZUN_SUCCESS)
    {
        return ZUN_ERROR;
    }
    if (g_AnmManager->LoadAnm(ANM_FILE_SELECT04, "data/select04.anm", ANM_OFFSET_SELECT04) != ZUN_SUCCESS)
    {
        return ZUN_ERROR;
    }
    if (g_AnmManager->LoadAnm(ANM_FILE_SELECT05, "data/select05.anm", ANM_OFFSET_SELECT05) != ZUN_SUCCESS)
    {
        return ZUN_ERROR;
    }
    if (g_AnmManager->LoadAnm(ANM_FILE_SLPL00A, "data/slpl00a.anm", ANM_OFFSET_SLPL00A) != ZUN_SUCCESS)
    {
        return ZUN_ERROR;
    }
    if (g_AnmManager->LoadAnm(ANM_FILE_SLPL00B, "data/slpl00b.anm", ANM_OFFSET_SLPL00B) != ZUN_SUCCESS)
    {
        return ZUN_ERROR;
    }
    if (g_AnmManager->LoadAnm(ANM_FILE_SLPL01A, "data/slpl01a.anm", ANM_OFFSET_SLPL01A) != ZUN_SUCCESS)
    {
        return ZUN_ERROR;
    }
    if (g_AnmManager->LoadAnm(ANM_FILE_SLPL01B, "data/slpl01b.anm", ANM_OFFSET_SLPL01B) != ZUN_SUCCESS)
    {
        return ZUN_ERROR;
    }
    for (vm = &menu->vms[MENU_VMS_TITLE_COUNT], i = ANM_SCRIPT_SELECT01_START; i <= ANM_SCRIPT_SELECT01_END; i++, vm++)
    {
        g_AnmManager->SetNewScript(vm, i);
        vm->flags.isVisible = false;
        vm->flags.colorOp = AnmColorOp_Add;
        if (!g_Supervisor.IsHardwareBlendingDisabled())
        {
            vm->color = COLOR_BLACK;
        }
        else
        {
            vm->color = COLOR_WHITE;
        }
        vm->offset = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
        vm->baseSpriteId = vm->spriteId;
        vm->flags.zWriteDisable = true;
    }
    return ZUN_SUCCESS;
}

#pragma var_order(i, vm)
ZunResult LoadReplayMenu(MainMenu *menu)
{
    AnmVm *vm;
    i32 i;

    for (i = ANM_FILE_TITLE01; i <= ANM_FILE_TITLE04; i++)
    {
        g_AnmManager->UnloadAnm(i);
    }

    if (g_AnmManager->LoadSurface(0, "data/title/select00.jpg") != ZUN_SUCCESS)
    {
        return ZUN_ERROR;
    }

    if (g_AnmManager->LoadAnm(ANM_FILE_REPLAY, "data/replay00.anm", ANM_OFFSET_REPLAY) != ZUN_SUCCESS)
    {
        return ZUN_ERROR;
    }

    vm = &menu->vms[MENU_VMS_REPLAY];
    for (i = ANM_SCRIPT_REPLAY_START; i <= ANM_SCRIPT_REPLAY_END; i++, vm++)
    {
        g_AnmManager->SetNewScript(vm, i);
        vm->flags.isVisible = false;
        vm->flags.colorOp = AnmColorOp_Add;

        if (!g_Supervisor.IsHardwareBlendingDisabled())
        {
            vm->color = COLOR_BLACK;
        }
        else
        {
            vm->color = COLOR_WHITE;
        }
        vm->offset = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
        vm->baseSpriteId = vm->spriteId;
        vm->flags.zWriteDisable = true;
    }
    return ZUN_SUCCESS;
}

static ZunResult MainMenu_AddedCallback(MainMenu *menu)
{
#if BUILT_SINCE(102g)
    if (!g_GameManager.demoMode)
#endif
    {
        g_Supervisor.SetupMidiPlayback("bgm/th06_01.mid");
    }

    g_AnmManager->ClearScriptRange(ANM_OFFSET_TITLE01, ANM_OFFSET_TITLE01S - ANM_OFFSET_TITLE01);
    menu->unk_81e4 = 0;

    switch (g_Supervisor.prevState)
    {
    case SUPERVISOR_STATE_GAMEMANAGER:
    case SUPERVISOR_STATE_NEXT_STAGE:
    case SUPERVISOR_STATE_RESULTSCREEN_FROMGAME:
        menu->cursor = g_GameManager.difficulty == EXTRA;
        break;
    case SUPERVISOR_STATE_RESULTSCREEN:
        menu->cursor = MAIN_MENU_CURSOR_RESULTS;
        break;
    case SUPERVISOR_STATE_MUSICROOM:
        menu->cursor = MAIN_MENU_CURSOR_MUSIC_ROOM;
        break;
    case SUPERVISOR_STATE_INIT:
    case SUPERVISOR_STATE_MAINMENU:
    default:
        menu->cursor = MAIN_MENU_CURSOR_START;
    }

    if (g_GameManager.isInPracticeMode)
    {
        menu->cursor = MAIN_MENU_CURSOR_PRACTICE_START;
    }

    g_GameManager.isInPracticeMode = false;
    if (!g_Supervisor.IsHardwareBlendingDisabled())
    {
        menu->unselectedColor = 0x80004000;
        menu->selectedColor = 0xff008000;
    }
    else
    {
        menu->unselectedColor = COLOR_TRANSPARENT_WHITE;
        menu->selectedColor = COLOR_WHITE;
    }
    menu->minimumOpacity = 0;
    menu->menuTextColor = 0x40000000;
    menu->numFramesSinceActive = 0;
    menu->framesActive = 0;
    menu->unk_10f28 = 0x10;
    menu->currentReplay = NULL;
    ScoreDat *scoredat = OpenScore("score.dat");
    ParseClrd(scoredat, g_GameManager.clrd);
    ParsePscr(scoredat, (Pscr *)g_GameManager.pscr);
    ReleaseScoreDat(scoredat);
    if (!g_GameManager.demoMode)
    {
        if (g_Supervisor.startupTimeBeforeMenuMusic == 0)
        {
            g_Supervisor.PlayAudio("bgm/th06_01.mid");
            SCREEN_EFFECT_FADE_IN(120, COLOR_WHITE);
        }
        else
        {
            SCREEN_EFFECT_FADE_IN(200, COLOR_WHITE);
        }
    }
    g_GameManager.demoMode = false;
    g_GameManager.demoFrames = 0;
    return ZUN_SUCCESS;
}

static void ReleaseTitleAnm()
{
    // There's a bit of an off-by-one error here, where it frees
    // ANM_FILE_SELECT01 in addition to the titles. I'm pretty sure this is
    // unintentional.
    for (i32 i = ANM_FILE_TITLE01; i <= ANM_FILE_SELECT01; i++)
    {
        g_AnmManager->UnloadAnm(i);
    }
}

static ZunResult MainMenu_DeletedCallback(MainMenu *menu)
{
    g_Supervisor.d3dDevice->ResourceManagerDiscardBytes(0);
    ReleaseTitleAnm();
    for (i32 i = ANM_FILE_SELECT01; i <= ANM_FILE_REPLAY; i++)
    {
        g_AnmManager->UnloadAnm(i);
    }
    g_AnmManager->UnloadSurface(0);
    g_AnmManager->ClearScriptRange(ANM_OFFSET_TITLE01, ANM_OFFSET_TITLE01S - ANM_OFFSET_TITLE01);
    g_FuncChain.Cut(menu->drawChain);
    menu->drawChain = NULL;

    ZUN_FREE(menu->currentReplay);
    return ZUN_SUCCESS;
}

ZunResult MainMenu_RegisterChain(BOOL isAfterReplay)
{
    MainMenu *menu = &g_MainMenu;
    ZERO_MEMORY(menu);

    g_GameManager.isInGameMenu = 0;
    DebugPrint(TH_DBG_MAINMENU_VRAM, g_Supervisor.d3dDevice->GetAvailableTextureMem());
    menu->menuState = isAfterReplay ? STATE_REPLAY_SELECT_INIT : STATE_TITLE_SCREEN_INIT;
    g_Supervisor.framerateMultiplier = 0.0f;
    menu->calcChain = g_FuncChain.CreateElem((ChainCallback)MainMenu_OnUpdate);
    menu->calcChain->arg = menu;
    menu->calcChain->addedCallback = (ChainAddedCallback)MainMenu_AddedCallback;
    menu->calcChain->deletedCallback = (ChainDeletedCallback)MainMenu_DeletedCallback;
    menu->stateTimer = 0;
    if (g_FuncChain.AddToCalcChain(menu->calcChain, TH_CHAIN_PRIO_CALC_MAINMENU) != ZUN_SUCCESS)
    {
        return ZUN_ERROR;
    }
    menu->drawChain = g_FuncChain.CreateElem((ChainCallback)MainMenu_OnDraw);
    menu->drawChain->arg = menu;
    g_FuncChain.AddToDrawChain(menu->drawChain, TH_CHAIN_PRIO_DRAW_MAINMENU);
    menu->lastFrameTime = 0;
    menu->stateTimer = 60;
    menu->frameCountForRefreshRateCalc = 0;
    return ZUN_SUCCESS;
}
} // namespace th06
