#pragma once
#include "AnmVm.hpp"
#include "ReplayData.hpp"

#include "ZunResult.hpp"
#include "decomp.hpp"

#define REPLAYS_PER_PAGE 15
#define NORMAL_REPLAY_COUNT REPLAYS_PER_PAGE
#define USER_REPLAY_PAGES 3
#define USER_REPLAY_COUNT (USER_REPLAY_PAGES * REPLAYS_PER_PAGE)
#define TOTAL_REPLAY_COUNT (NORMAL_REPLAY_COUNT + USER_REPLAY_COUNT)

namespace th06
{
struct MainMenu
{
    ZunResult LoadTitleScreen();
    ZunResult OnUpdateMainMenu();
    BOOL OnUpdateOptionsMenu();
    ZunResult OnDrawReplaySelect();
    ZunResult OnDrawDefault();
    BOOL OnUpdateTitleScreen();
    void ColorMenuItem(AnmVm *, i32, i32, i32);

    BOOL OnUpdateReplaySelect();

#if BUILT_SINCE(102)
    AnmVm vms[122];
#else
    AnmVm vms[118];
#endif
    i32 cursor;
    unreferenced_fields(0x40);
    u32 unk_81e4;
    i32 chosenReplay;
    i32 replayFileCount;
    i32 menuState;
    i32 stateTimer;
    i32 idleFrames;

#define MENU_FADE_OUT(menu, duration, low, high)                                                                       \
    (menu)->fadeColorMin = (low) << COLOR_ALPHA_SHIFT;                                                                 \
    (menu)->fadeColorMax = (high) << COLOR_ALPHA_SHIFT;                                                                \
    (menu)->fadeTimer = 0;                                                                                             \
    (menu)->fadeOutDuration = (duration)

#define MENU_FADE_BACK_IN(menu)                                                                                        \
    (menu)->fadeColorMin = (0x00) << COLOR_ALPHA_SHIFT;                                                                \
    (menu)->fadeInDuration = (menu)->fadeOutDuration;                                                                  \
    (menu)->fadeOutDuration = 0

    D3DCOLOR fadeColorMin;
    D3DCOLOR fadeColorMax;
    D3DCOLOR selectedColor;
    D3DCOLOR unselectedColor;
    i32 fadeTimer;
    i32 fadeOutDuration;
    i32 fadeInDuration;
    unreferenced_fields(0x4);
    ControllerMapping controlMapping;
    unreferenced_fields(sizeof(ControllerButton));
    u8 prevColorMode;
    u8 newWindowMode;
    u8 newFrameskipConfig;
    alignment_padding(0x1);
    ChainElem *calcChain;
    ChainElem *drawChain;
    char replayFilePaths[TOTAL_REPLAY_COUNT][512];
    char replayNames[TOTAL_REPLAY_COUNT][8];
    ReplayData replayFileData[TOTAL_REPLAY_COUNT];
    ReplayData *currentReplay;
    i32 refreshRateSampleCount;
    f32 refreshRateSamples[16];
    unreferenced_fields(0x4);
    u32 unk_10f28;
    i32 frameCountForRefreshRateCalc;
    u32 lastFrameTime;
};
#if BUILT_SINCE(102)
ZUN_ASSERT_TYPE(MainMenu, 0x10f34, 4);
#else
ZUN_ASSERT_TYPE(MainMenu, 0x10b04, 4);
#endif

#define LOAD_TITLE_SCREEN false
#define LOAD_REPLAY_SELECT true
ZunResult MainMenu_RegisterChain(BOOL isAfterReplay);

} // namespace th06
