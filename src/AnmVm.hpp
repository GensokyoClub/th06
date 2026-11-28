#pragma once
#include <d3d8.h>
#include <d3dx8math.h>

#include "ZunColor.hpp"
#include "ZunMath.hpp"
#include "ZunResult.hpp"
#include "ZunTimer.hpp"
#include "decomp.hpp"

namespace th06
{
struct AnmLoadedSprite
{
    i32 textureId;

    // Positions of the sprite's corners, inclusive
    FloatRect bounds;

    // Size of the entire texture
    f32 textureHeight;
    f32 textureWidth;

    // UV values as fractions of texture size
    FloatRect uv;

    // Size of the sprite itself
    f32 height;
    f32 width;

    i32 uniqueId;
};
ZUN_ASSERT_TYPE(AnmLoadedSprite, 0x38, 4);

#define NO_TEXTURE (-1)
#define IS_VALID_TEXTURE_ID(textureId) ((textureId) >= 0)

enum AnmOpcode
{
    ANM_OPCODE_ANM_DELETE,
    ANM_OPCODE_SET_SPRITE,
    ANM_OPCODE_SCALE,
    ANM_OPCODE_ALPHA,
    ANM_OPCODE_COLOR,
    ANM_OPCODE_JUMP,
    ANM_OPCODE_NOP,
    ANM_OPCODE_SCALE_FLIP_X,
    ANM_OPCODE_SCALE_FLIP_Y,
    ANM_OPCODE_ROTATION,
    ANM_OPCODE_ROTATION_SPEED,
    ANM_OPCODE_SCALE_SPEED,
    ANM_OPCODE_ALPHA_INTERP_LINEAR,
    ANM_OPCODE_BLEND_MODE_ADDITIVE,
    ANM_OPCODE_BLEND_MODE_NORMAL,
    ANM_OPCODE_ANM_STATIC,
    ANM_OPCODE_SPRITE_SET_RAND,
    ANM_OPCODE_MOVE_POSITION,
    ANM_OPCODE_MOVE_POSITION_INTERP_LINEAR,
    ANM_OPCODE_MOVE_POSITION_INTERP_DECELERATE_SLOW,
    ANM_OPCODE_MOVE_POSITION_INTERP_DECELERATE_FAST,
    ANM_OPCODE_ANM_HALT,
    ANM_OPCODE_INTERRUPT_LABEL,
    ANM_OPCODE_ANCHOR_TOP_LEFT,
    ANM_OPCODE_ANM_HALT_INVISIBLE,
    ANM_OPCODE_POSITION_MODE,
    ANM_OPCODE_SET_AUTO_ROTATE,
    ANM_OPCODE_SCROLL_SET_X,
    ANM_OPCODE_SCROLL_SET_Y,
    ANM_OPCODE_ANM_FLAG_VISIBLE,
    ANM_OPCODE_SCALE_INTERP_LINEAR,
    ANM_OPCODE_FLAG_DISABLE_Z_WRITE
};

struct AnmRawInstr
{
    i16 time;
    u8 opcode;
    u8 argsSize;
    unsigned char args[];
};
ZUN_ASSERT_TYPE(AnmRawInstr, 0x4, 2);

enum AnmVmFlagsEnum
{
    AnmVmFlags_Visible = 1 << 0,
    AnmVmFlags_VisibleOverride = 1 << 1,
    AnmVmFlags_BlendMode = 1 << 2,
    AnmVmFlags_ColorOp = 1 << 3,
    AnmVmFlags_4 = 1 << 4,
    AnmVmFlags_UsePosOffset = 1 << 5,
    AnmVmFlags_FlipX = 1 << 6,
    AnmVmFlags_FlipY = 1 << 7,
    AnmVmFlags_AnchorLeft = 1 << 8,
    AnmVmFlags_AnchorTop = 1 << 9,
    /* moveInterpMode missing because it is not really a flag */
    AnmVmFlags_ZWriteDisable = 1 << 12,
    AnmVmFlags_IsStopped = 1 << 13,
};

enum AnmBlendMode
{
    AnmBlendMode_NotSet = -1,
    AnmBlendMode_Normal,
    AnmBlendMode_Additive,
};

enum AnmColorOp
{
    AnmColorOp_NotSet = -1,
    AnmColorOp_Modulate,
    AnmColorOp_Add,
};

enum AnmPositionMode
{
    AnmPositionMode_UsePosition = 0,
    AnmPositionMode_UseOffset = 1
};

enum AnmZWriteState
{
    AnmZWriteState_NotSet = -1,
    AnmZWriteState_On = false,
    AnmZWriteState_Off = true,
};

enum AnmVmMirror
{
    AnmVmMirror_None,
    AnmVmMirror_X,
    AnmVmMirror_Y
};

enum AnmVmAnchor
{
    AnmVmAnchor_Center,
    AnmVmAnchor_Left,
    AnmVmAnchor_Top,
    AnmVmAnchor_TopLeft,
};

enum AnmVmInterpMode
{
    AnmVmInterp_Linear,
    AnmVmInterp_DecelerateSlow,
    AnmVmInterp_DecelerateFast,
};

enum AnmVertexShader
{
    AnmVertexShader_NotSet = -1,
    AnmVertexShader_0, // Set in constructor, not used after. Means none maybe?
    AnmVertexShader_1, // Never referenced?
    AnmVertexShader_SpriteVertex,
    AnmVertexShader_RenderVertexInfo,
};

enum AnmAutoRotate
{
    AnmAutoRotate_Off = 0,
    AnmAutoRotate_On = 1,
    AnmAutoRotate_Billboard = 2
};

union AnmVmFlags {
    u16 flags;
    struct
    {
        u32 isVisible : 1;
        u32 isVisibleOverride : 1; // Intended for the engine to override visibility set by scripts
        u32 blendMode : 1;         // AnmBlendMode
        u32 colorOp : 1;           // AnmColorOp
        unreferenced_bitfields(u32, 1);
        u32 positionMode : 1;   // AnmPositionMode
        u32 flip : 2;           // AnmVmMirror
        u32 anchor : 2;         // AnmVmAnchor
        u32 moveInterpMode : 2; // AnmVmInterpMode
        u32 zWriteDisable : 1;
        u32 isStopped : 1;
        alignment_bitfields(u32, 18);
    };
};
ZUN_ASSERT_TYPE(AnmVmFlags, 0x4, 4);

struct AnmVmBase
{
    void Initialize()
    {
        this->uvScroll.x = this->uvScroll.y = 0.0f;
        this->scaleInterpFinalY = this->scaleInterpFinalX = 0.0f;
        this->angleVel.x = this->angleVel.y = this->angleVel.z = 0.0f;
        this->rotation.x = this->rotation.y = this->rotation.z = 0.0f;
        this->scaleY = this->scaleX = 1.0f;
        this->scaleInterpDuration = 0;
        this->colorInterpDuration = 0;
        this->color = COLOR_WHITE;
        D3DXMatrixIdentity(&this->matrix);
        this->flags.flags = AnmVmFlags_Visible | AnmVmFlags_VisibleOverride;
        this->autoRotate = AnmAutoRotate_Off;
        this->pendingInterrupt = 0;
        this->posInterpDuration = 0;
        this->scriptTime.Initialize();
    }

    Float3 rotation;
    Float3 angleVel;
    f32 scaleY;
    f32 scaleX;
    f32 scaleInterpFinalY;
    f32 scaleInterpFinalX;
    Float2 uvScroll;
    ZunTimer scriptTime;
    D3DXMATRIX matrix;
    D3DCOLOR color;
    AnmVmFlags flags;
    i16 colorInterpDuration;
    i16 scaleInterpDuration;
    i16 autoRotate; // This isn't a bool/flag because it's multipurposed for STD
    i16 pendingInterrupt;
    i16 posInterpDuration;
    alignment_padding(0x2);
};
ZUN_ASSERT_TYPE(AnmVmBase, 0x90, 4);

#define DEFAULT_ANM_FONT_SIZE 15

#define ANM_TEXT_SIZE(text, fontSize) strlen(text) * (f32)(fontSize)

#define NO_SPRITE (-1)
#define IS_VALID_SPRITE_ID(spriteId) ((spriteId) >= 0)

// NOTE: Used with ANM, ECL, and MSG
#define NO_SCRIPT (-1)
#define IS_VALID_SCRIPT_ID(scriptId) ((scriptId) >= 0)

struct AnmVm : AnmVmBase
{
    AnmVm()
    {
        this->spriteId = NO_SPRITE;
    }

    BOOL IsVisible()
    {
        return this->flags.isVisible;
    }

    void SetInvisible()
    {
        this->flags.isVisible = false;
    }

    BOOL IsStopped()
    {
        return this->flags.isStopped;
    }

    D3DXVECTOR3 pos;
    f32 scaleInterpInitialY;
    f32 scaleInterpInitialX;
    ZunTimer scaleInterpTime;
    i16 spriteId;
    i16 baseSpriteId;
    i16 scriptId;
    alignment_padding(0x2);
    AnmRawInstr *script;
    AnmRawInstr *currentInstruction;
    AnmLoadedSprite *sprite;
    D3DCOLOR colorInterpInitial; // Only alpha channel is actually interpolated in practice
    D3DCOLOR colorInterpFinal;
    D3DXVECTOR3 posInterpInitial;
    D3DXVECTOR3 posInterpFinal;
    D3DXVECTOR3 offset;
    ZunTimer posInterpTime;
    i32 timeOfLastSpriteSet;
    ZunTimer colorInterpTime;
    u8 fontWidth;
    u8 fontHeight;
    alignment_padding(0x2);
};
ZUN_ASSERT_TYPE(AnmVm, 0x110, 4);
} // namespace th06
