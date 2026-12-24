#pragma once
#include <d3d8.h>
#include <d3dx8math.h>
#include <dinput.h>

#include "Chain.hpp"
#include "Global.hpp"

#include "ZunResult.hpp"
#include "decomp.hpp"
#include "pbg3/Pbg3Archive.hpp"

namespace th06
{
class MidiOutput;

// The 0.13a trial's archive marker differs from its config and replay format version.
// TODO: Check 0.08p
#if BUILD_VERSION == BUILD_VERSION_013 || BUILD_VERSION == BUILD_VERSION_013a
#define CONFIG_VERSION 0x0102
#define REPLAY_VERSION 0x0102
#elif BUILD_VERSION == BUILD_VERSION_101
// 1.01 keeps 1.00's replay version, so 1.00 replays still load.
#define CONFIG_VERSION GAME_VERSION
#define REPLAY_VERSION 0x0100
#else
#define CONFIG_VERSION GAME_VERSION
#define REPLAY_VERSION GAME_VERSION
#endif

struct GameConfigOpts
{
    u32 useSwTextureBlending : 1;
    u32 dontUseVertexBuf : 1;
    u32 force16bitColorMode : 1;
    u32 clearBackBufferOnRefresh : 1;
    u32 displayMinimumGraphics : 1;
    u32 suppressUseOfGoroudShading : 1;
    u32 disableDepthTest : 1;
    u32 force60Fps : 1;
    u32 disableColorCompositing : 1;
    u32 referenceRasterizerMode : 1;
    u32 disableFog : 1;
    u32 dontUseDirectInput : 1;
    alignment_bitfields(u32, 20);
};
ZUN_ASSERT_TYPE(GameConfigOpts, 0x4, 4);

#define GAME_WINDOW_WIDTH 640
#define GAME_WINDOW_HEIGHT 480

#define GAME_REGION_POS_X 32.0f
#define GAME_REGION_POS_Y 16.0f

#define GAME_REGION_WIDTH 384.0f
#define GAME_REGION_HEIGHT 448.0f

#define GAME_REGION_POS_RIGHT (GAME_REGION_POS_X + GAME_REGION_WIDTH)
#define GAME_REGION_POS_BOTTOM (GAME_REGION_POS_Y + GAME_REGION_HEIGHT)

#define GAME_REGION_LEFT 0.0f
#define GAME_REGION_TOP 0.0f

#define GAME_REGION_RIGHT (GAME_REGION_LEFT + GAME_REGION_WIDTH)
#define GAME_REGION_BOTTOM (GAME_REGION_TOP + GAME_REGION_HEIGHT)

#define GAME_REGION_CENTER_X ((GAME_REGION_RIGHT - GAME_REGION_LEFT) / 2.0f)
#define GAME_REGION_CENTER_Y ((GAME_REGION_BOTTOM - GAME_REGION_TOP) / 2.0f)

enum ConfigColorMode
{
    CONFIG_COLOR_MODE_32_BIT = 0,
    CONFIG_COLOR_MODE_16_BIT = 1,
    ENUM_VALUE_COUNT_DECLARE(ConfigColorMode)
};
#define CONFIG_COLOR_MODE_NOT_SET 0xff

enum MusicMode
{
    MUSIC_OFF = 0,
    WAV = 1,
    MIDI = 2,
    ENUM_VALUE_COUNT_DECLARE(MusicMode)
};

enum SfxMode
{
    SFX_OFF = false,
    SFX_ON = true,
    ENUM_VALUE_COUNT_DECLARE(SfxMode)
};

enum WindowedMode
{
    FULLSCREEN_MODE = false,
    WINDOW_MODE = true,
    ENUM_VALUE_COUNT_DECLARE(WindowedMode)
};

#define DEFAULT_LIFE_COUNT 2
#define DEFAULT_BOMB_COUNT 3

struct GameConfiguration
{
    ControllerMapping controllerMapping;
#if BUILT_SINCE(102)
    // Always 0x102 for 1.02
    i32 version;
#endif
    u8 lifeCount;
    u8 bombCount;
    u8 colorMode;
    u8 musicMode;
    u8 playSounds;
    u8 lastSelectedDifficulty;
    u8 windowMode;
    // 0 = fullspeed, 1 = 1/2 speed, 2 = 1/3 speed.
    u8 frameskipConfig;
#if BUILT_SINCE(102)
    i16 padXAxis;
    i16 padYAxis;
    unreferenced_fields(0x10);
#endif
    // GameConfigOpts bitfield.
    GameConfigOpts opts;
};
#if BUILT_SINCE(102)
ZUN_ASSERT_TYPE(GameConfiguration, 0x38, 4);
#else
ZUN_ASSERT_TYPE(GameConfiguration, 0x2c, 4);
#endif

#define MAX_PBG_ARCHIVES 16

enum PbgArchiveIndex
{
    PBG3_INDEX_IN,
    PBG3_INDEX_MD,
    PBG3_INDEX_ST,
    PBG3_INDEX_TL,
    PBG3_INDEX_CM,
    PBG3_INDEX_ED,
    ENUM_VALUE_COUNT_DECLARE(PbgArchiveIndex)
};

STATIC_ASSERT(ENUM_VALUE_COUNT(PbgArchiveIndex) <= MAX_PBG_ARCHIVES);

typedef char Pbg3ArchiveName[32];

enum SupervisorState
{
    SUPERVISOR_STATE_INIT,
    SUPERVISOR_STATE_MAINMENU,
    SUPERVISOR_STATE_GAMEMANAGER,
    SUPERVISOR_STATE_NEXT_STAGE,
    SUPERVISOR_STATE_EXITSUCCESS,
    SUPERVISOR_STATE_EXITERROR,
    SUPERVISOR_STATE_RESULTSCREEN,
    SUPERVISOR_STATE_RESULTSCREEN_FROMGAME,
    SUPERVISOR_STATE_RETURN_TO_MAIN_MENU_AFTER_REPLAY,
    SUPERVISOR_STATE_MUSICROOM,
    SUPERVISOR_STATE_ENDING,
};

struct Supervisor
{
    Supervisor()
    {
        ZERO_MEMORY(this);
    }

    BOOL ReadMidiFile(u32 midiFileIdx, const char *path);
    BOOL PlayMidiFile(i32 midiFileIdx);
    ZunResult PlayAudio(const char *path);
    ZunResult StopAudio();
    ZunResult SetupMidiPlayback(const char *path);
    ZunResult FadeOutMusic(f32 fadeOutSeconds);

    BOOL LoadPbg3(i32 pbg3FileIdx, const char *filename);
    void ReleasePbg3(i32 pbg3FileIdx);

    ZunResult LoadConfig(const char *path);

    void TickTimer(i32 *frames, f32 *subframes);

    BOOL IsForced60Fps()
    {
        return this->cfg.opts.force60Fps;
    }

    BOOL IsReferenceRasterizerMode()
    {
        return this->cfg.opts.referenceRasterizerMode;
    }

    BOOL IsFogDisabled()
    {
        return this->cfg.opts.disableFog;
    }

    BOOL IsShadingDisabled()
    {
        return this->cfg.opts.suppressUseOfGoroudShading;
    }

    BOOL IsVertexBufferDisabled()
    {
        return this->cfg.opts.dontUseVertexBuf;
    }

    BOOL Is16bitColorMode()
    {
        return this->cfg.opts.force16bitColorMode;
    }

    BOOL IsMinimumGraphicsMode()
    {
        return this->cfg.opts.displayMinimumGraphics;
    }

    BOOL IsDepthTestDisabled()
    {
        return this->cfg.opts.disableDepthTest;
    }

    BOOL IsColorCompositingDisabled()
    {
        return this->cfg.opts.disableColorCompositing;
    }

    BOOL IsDInputDisabled()
    {
        return this->cfg.opts.dontUseDirectInput;
    }

    BOOL ShouldForceBackbufferClear()
    {
        return this->cfg.opts.clearBackBufferOnRefresh | this->cfg.opts.displayMinimumGraphics;
    }

    BOOL IsSoftwareTexturing()
    {
        return this->cfg.opts.disableColorCompositing | this->cfg.opts.useSwTextureBlending;
    }

    BOOL IsHardwareBlendingDisabled()
    {
        return this->cfg.opts.useSwTextureBlending;
    }

#if BUILT_SINCE(102f)
    // The later frame-pacing condition also checks vsyncEnabled, which earlier builds lack.
    BOOL ShouldRunAt60Fps()
    {
        return this->IsForced60Fps() && this->vsyncEnabled;
    }
#endif

    BOOL IsWindowed()
    {
        return this->cfg.windowMode;
    }

    BOOL IsNotLoadingNextStage()
    {
        return this->curState != SUPERVISOR_STATE_NEXT_STAGE;
    }

    HINSTANCE hInstance;
    LPDIRECT3D8 d3dIface;
    LPDIRECT3DDEVICE8 d3dDevice;
    LPDIRECTINPUT8 dinputIface;
    LPDIRECTINPUTDEVICE8 keyboard;
    LPDIRECTINPUTDEVICE8 controller;
#if BUILT_SINCE(101)
    DIDEVCAPS controllerCaps;
#endif
    HWND hwndGameWindow;
    D3DXMATRIX viewMatrix;
    D3DXMATRIX projectionMatrix;
    D3DVIEWPORT8 viewport;
    D3DPRESENT_PARAMETERS presentParameters;
    GameConfiguration cfg;
#if BUILT_SINCE(102g) && !defined(TH06_102G_STALE_SUPERVISOR_LAYOUT)
    // NOTE: This is not even close to a default config
    GameConfiguration defaultConfig;
#endif
    i32 calcCount;
    i32 wantedState;
    i32 curState;
    i32 prevState;

    unreferenced_fields(0x4);
    i32 forceRedrawFrames;
    BOOL isInEnding;

#if BUILT_SINCE(102f)
    BOOL vsyncEnabled;
#endif
    i32 lastFrameTime;
    f32 gameSpeed;
    f32 framerateMultiplier;

    MidiOutput *midiOutput;

    f32 effectiveTotalFrameTime;
    f32 targetTotalFrameTime;

    Pbg3Archive *pbg3Archives[MAX_PBG_ARCHIVES];
    Pbg3ArchiveName pbg3ArchiveNames[MAX_PBG_ARCHIVES];

    u8 hasD3dHardwareVertexProcessing;
    u8 lockableBackbuffer;
    u8 colorMode16Bits;
    alignment_padding(0x1);

    u32 startupTimeBeforeMenuMusic;
    D3DCAPS8 d3dCaps;
};
ZunResult Supervisor_RegisterChain();

#if BUILT_SINCE(102g) && !defined(TH06_102G_STALE_SUPERVISOR_LAYOUT)
ZUN_ASSERT_SIZE(Supervisor, 0x4d8);
#elif BUILT_SINCE(102f)
ZUN_ASSERT_SIZE(Supervisor, 0x4a0);
#elif BUILT_SINCE(102)
ZUN_ASSERT_SIZE(Supervisor, 0x49c);
#elif BUILT_SINCE(101)
ZUN_ASSERT_SIZE(Supervisor, 0x490);
#else
ZUN_ASSERT_SIZE(Supervisor, 0x464);
#endif

extern Supervisor g_Supervisor;

} // namespace th06
