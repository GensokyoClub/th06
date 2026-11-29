#include "stdafx.h"

#include "AnmManager.hpp"

#include "TextHelper.hpp"

namespace th06
{
VertexTex1Xyzrwh g_PrimitivesToDrawVertexBuf[4];
VertexTex1DiffuseXyzrwh g_QuadsToDrawNoVertexBuf[4];
VertexTex1DiffuseXyz g_PrimitivesToDrawUnknown[4];
AnmManager *g_AnmManager;

const D3DFORMAT g_TextureFormatD3D8Mapping[] = {
    D3DFMT_UNKNOWN, D3DFMT_A8R8G8B8, D3DFMT_A1R5G5B5, D3DFMT_R5G6B5, D3DFMT_R8G8B8, D3DFMT_A4R4G4B4,
};

AnmManager::AnmManager()
{
    this->spriteCount = 0;

    ZERO_MEMORY(this);

    for (i32 i = 0; i < MAX_ANM_SPRITES; i++)
    {
        this->sprites[i].textureId = NO_TEXTURE;
    }

    g_PrimitivesToDrawVertexBuf[0].position_w = g_PrimitivesToDrawVertexBuf[1].position_w =
        g_PrimitivesToDrawVertexBuf[2].position_w = g_PrimitivesToDrawVertexBuf[3].position_w = 1.0f;
    g_PrimitivesToDrawVertexBuf[0].texture_u = 0.0f;
    g_PrimitivesToDrawVertexBuf[0].texture_v = 0.0f;
    g_PrimitivesToDrawVertexBuf[1].texture_u = 1.0f;
    g_PrimitivesToDrawVertexBuf[1].texture_v = 0.0f;
    g_PrimitivesToDrawVertexBuf[2].texture_u = 0.0f;
    g_PrimitivesToDrawVertexBuf[2].texture_v = 1.0f;
    g_PrimitivesToDrawVertexBuf[3].texture_u = 1.0f;
    g_PrimitivesToDrawVertexBuf[3].texture_v = 1.0f;

    g_QuadsToDrawNoVertexBuf[0].position_w = g_QuadsToDrawNoVertexBuf[1].position_w =
        g_QuadsToDrawNoVertexBuf[2].position_w = g_QuadsToDrawNoVertexBuf[3].position_w = 1.0f;
    g_QuadsToDrawNoVertexBuf[0].texture_u = 0.0f;
    g_QuadsToDrawNoVertexBuf[0].texture_v = 0.0f;
    g_QuadsToDrawNoVertexBuf[1].texture_u = 1.0f;
    g_QuadsToDrawNoVertexBuf[1].texture_v = 0.0f;
    g_QuadsToDrawNoVertexBuf[2].texture_u = 0.0f;
    g_QuadsToDrawNoVertexBuf[2].texture_v = 1.0f;
    g_QuadsToDrawNoVertexBuf[3].texture_u = 1.0f;
    g_QuadsToDrawNoVertexBuf[3].texture_v = 1.0f;

    this->vertexBuffer = NULL;
    this->currentTexture = NULL;
    this->currentBlendMode = AnmBlendMode_Normal;
    this->currentColorOp = AnmColorOp_Modulate;
    this->currentTextureFactor = 1; // NOTE: this is set like a mode parameter despite being a color
    this->currentVertexShader = AnmVertexShader_0;
    this->currentZWriteDisable = false;
    this->backBufferCopyTextureId = NO_TEXTURE;
}

AnmManager::~AnmManager()
{
}

void AnmManager::SetupVertexBuffer()
{
    this->vertexBufferContents[0].position.x = this->vertexBufferContents[2].position.x = -128.0f;
    this->vertexBufferContents[1].position.x = this->vertexBufferContents[3].position.x = 128.0f;

    this->vertexBufferContents[0].position.y = this->vertexBufferContents[1].position.y = -128.0f;
    this->vertexBufferContents[2].position.y = this->vertexBufferContents[3].position.y = 128.0f;

    this->vertexBufferContents[2].position.z = this->vertexBufferContents[3].position.z = 0.0f;
    this->vertexBufferContents[0].position.z = this->vertexBufferContents[1].position.z = 0.0f;

    this->vertexBufferContents[0].texture_u = this->vertexBufferContents[2].texture_u = 0.0f;
    this->vertexBufferContents[1].texture_u = this->vertexBufferContents[3].texture_u = 1.0f;
    this->vertexBufferContents[0].texture_v = this->vertexBufferContents[1].texture_v = 0.0f;
    this->vertexBufferContents[2].texture_v = this->vertexBufferContents[3].texture_v = 1.0f;

    g_PrimitivesToDrawUnknown[0].position = this->vertexBufferContents[0].position;
    g_PrimitivesToDrawUnknown[1].position = this->vertexBufferContents[1].position;
    g_PrimitivesToDrawUnknown[2].position = this->vertexBufferContents[2].position;
    g_PrimitivesToDrawUnknown[3].position = this->vertexBufferContents[3].position;

    g_PrimitivesToDrawUnknown[0].texture_u = this->vertexBufferContents[0].texture_u;
    g_PrimitivesToDrawUnknown[0].texture_v = this->vertexBufferContents[0].texture_v;
    g_PrimitivesToDrawUnknown[1].texture_u = this->vertexBufferContents[1].texture_u;
    g_PrimitivesToDrawUnknown[1].texture_v = this->vertexBufferContents[1].texture_v;
    g_PrimitivesToDrawUnknown[2].texture_u = this->vertexBufferContents[2].texture_u;
    g_PrimitivesToDrawUnknown[2].texture_v = this->vertexBufferContents[2].texture_v;
    g_PrimitivesToDrawUnknown[3].texture_u = this->vertexBufferContents[3].texture_u;
    g_PrimitivesToDrawUnknown[3].texture_v = this->vertexBufferContents[3].texture_v;

    if (!g_Supervisor.IsVertexBufferDisabled())
    {
        g_Supervisor.d3dDevice->CreateVertexBuffer(sizeof(this->vertexBufferContents), 0, D3DFVF_TEX1 | D3DFVF_XYZ,
                                                   D3DPOOL_MANAGED, &this->vertexBuffer);

        BYTE *buffer;
        this->vertexBuffer->Lock(0, 0, &buffer, 0);
        memcpy(buffer, this->vertexBufferContents, sizeof(this->vertexBufferContents));
        this->vertexBuffer->Unlock();

        g_Supervisor.d3dDevice->SetStreamSource(0, g_AnmManager->vertexBuffer, sizeof(RenderVertexInfo));
    }
}

ZunResult AnmManager::LoadTexture(i32 textureId, const char *textureName, i32 textureFormat, D3DCOLOR colorKey)
{
    this->UnloadTexture(textureId);
    this->textureFiles[textureId] = FileSystem::OpenPath(textureName);

    if (this->textureFiles[textureId] == NULL)
    {
        return ZUN_ERROR;
    }

    if (g_Supervisor.Is16bitColorMode())
    {
        if (g_TextureFormatD3D8Mapping[textureFormat] == D3DFMT_A8R8G8B8 ||
            g_TextureFormatD3D8Mapping[textureFormat] == D3DFMT_UNKNOWN)
        {
            textureFormat = TEX_FMT_A4R4G4B4;
        }
        else if (g_TextureFormatD3D8Mapping[textureFormat] == D3DFMT_R8G8B8)
        {
            textureFormat = TEX_FMT_R5G6B5;
        }
    }

    if (D3DXCreateTextureFromFileInMemoryEx(g_Supervisor.d3dDevice, this->textureFiles[textureId], g_ReadFileSize, 0, 0,
                                            0, 0, g_TextureFormatD3D8Mapping[textureFormat], D3DPOOL_MANAGED,
                                            D3DX_FILTER_NONE | D3DX_FILTER_POINT, D3DX_DEFAULT, colorKey, NULL, NULL,
                                            &this->textures[textureId]) != D3D_OK)
    {
        return ZUN_ERROR;
    }

    return ZUN_SUCCESS;
}

#pragma var_order(surfaceDesc, data, lockedRectDst, lockedRectSrc, textureSrc)
ZunResult AnmManager::LoadTextureAlphaChannel(i32 textureId, const char *textureName, i32 textureFormat,
                                              D3DCOLOR colorKey)
{
    struct Argb1555Pixel
    {
        u16 b : 5;
        u16 g : 5;
        u16 r : 5;
        u16 a : 1;
    };

    struct Argb4444Pixel
    {
        u16 b : 4;
        u16 g : 4;
        u16 r : 4;
        u16 a : 4;
    };

    D3DSURFACE_DESC surfaceDesc;
    D3DLOCKED_RECT lockedRectDst;
    D3DLOCKED_RECT lockedRectSrc;

    LPDIRECT3DTEXTURE8 textureSrc = NULL;
    u8 *data = FileSystem::OpenPath(textureName);

    if (data == NULL)
    {
        return ZUN_ERROR;
    }

    this->textures[textureId]->GetLevelDesc(0, &surfaceDesc);

    if (surfaceDesc.Format != D3DFMT_A8R8G8B8 && surfaceDesc.Format != D3DFMT_A4R4G4B4 &&
        surfaceDesc.Format != D3DFMT_A1R5G5B5)
    {
        g_GameErrorContext.Fatal(TH_ERR_ANMMANAGER_UNK_TEX_FORMAT);
        goto err;
    }

    if (D3DXCreateTextureFromFileInMemoryEx(g_Supervisor.d3dDevice, data, g_ReadFileSize, 0, 0, 0, 0,
                                            surfaceDesc.Format, D3DPOOL_SYSTEMMEM, D3DX_FILTER_NONE | D3DX_FILTER_POINT,
                                            D3DX_DEFAULT, colorKey, NULL, NULL, &textureSrc) != D3D_OK)
    {
        goto err;
    }

    if (this->textures[textureId]->LockRect(0, &lockedRectDst, NULL, 0) != D3D_OK)
        goto err;

    if (textureSrc->LockRect(0, &lockedRectSrc, NULL, D3DLOCK_NO_DIRTY_UPDATE) != D3D_OK)
        goto err;

    // Copy over the alpha channel from the source to the destination, taking
    // into account the texture format.
    switch (surfaceDesc.Format)
    {
#pragma var_order(dstData, srcData)
    case D3DFMT_A8R8G8B8: {
        u8 *dstData, *srcData;
        for (i32 y = 0; y < surfaceDesc.Height; y++)
        {
            dstData = (u8 *)lockedRectDst.pBits + y * lockedRectDst.Pitch;
            srcData = (u8 *)lockedRectSrc.pBits + y * lockedRectSrc.Pitch;

            for (i32 x = 0; x < surfaceDesc.Width; x++, srcData += 4, dstData += 4)
            {
                dstData[3] = srcData[0];
            }
        }
        break;
    }
#pragma var_order(dstData, srcData)
    case D3DFMT_A1R5G5B5: {
        Argb1555Pixel *dstData, *srcData;
        for (i32 y = 0; y < surfaceDesc.Height; y++)
        {
            dstData = (Argb1555Pixel *)((u8 *)lockedRectDst.pBits + y * lockedRectDst.Pitch);
            srcData = (Argb1555Pixel *)((u8 *)lockedRectSrc.pBits + y * lockedRectSrc.Pitch);

            for (i32 x = 0; x < surfaceDesc.Width; x++, srcData++, dstData++)
            {
                dstData->a = srcData->b >> 4;
            }
        }
        break;
    }
#pragma var_order(dstData, srcData)
    case D3DFMT_A4R4G4B4: {
        Argb4444Pixel *dstData, *srcData;
        for (i32 y = 0; y < surfaceDesc.Height; y++)
        {
            dstData = (Argb4444Pixel *)((u8 *)lockedRectDst.pBits + y * lockedRectDst.Pitch);
            srcData = (Argb4444Pixel *)((u8 *)lockedRectSrc.pBits + y * lockedRectSrc.Pitch);

            for (i32 x = 0; x < surfaceDesc.Width; x++, srcData++, dstData++)
            {
                dstData->a = srcData->b;
            }
        }
        break;
    }
    }

    textureSrc->UnlockRect(0);
    this->textures[textureId]->UnlockRect(0);

    SAFE_RELEASE(textureSrc);

    ZUN_FREE(data);
    return ZUN_SUCCESS;

err:
    SAFE_RELEASE(textureSrc);

    ZUN_FREE(data);
    return ZUN_ERROR;
}

ZunResult AnmManager::CreateEmptyTexture(i32 textureId, u32 width, u32 height, i32 textureFormat)
{
    D3DXCreateTexture(g_Supervisor.d3dDevice, width, height, 1, 0, g_TextureFormatD3D8Mapping[textureFormat],
                      D3DPOOL_MANAGED, &this->textures[textureId]);

    return ZUN_SUCCESS;
}

#pragma var_order(anmEntry, texturePath, rawSprite, i, curOffset)
ZunResult AnmManager::LoadAnm(i32 anmSlot, const char *path, i32 idOffset)
{
    this->UnloadAnm(anmSlot);
    this->anmFiles[anmSlot] = (AnmRawEntry *)FileSystem::OpenPath(path);

    AnmRawEntry *anmEntry = this->anmFiles[anmSlot];

    if (anmEntry == NULL)
    {
        g_GameErrorContext.Fatal(TH_ERR_ANMMANAGER_SPRITE_CORRUPTED, path);
        return ZUN_ERROR;
    }

    anmEntry->textureId = anmSlot;

    const char *texturePath = OFFSET_PTR(char *, anmEntry, anmEntry->texturePathOffset);

    if (*texturePath == '@')
    {
        this->CreateEmptyTexture(anmEntry->textureId, anmEntry->width, anmEntry->height, anmEntry->format);
    }
    else if (this->LoadTexture(anmEntry->textureId, texturePath, anmEntry->format, anmEntry->colorKey) != ZUN_SUCCESS)
    {
        g_GameErrorContext.Fatal(TH_ERR_ANMMANAGER_TEXTURE_CORRUPTED, texturePath);
        return ZUN_ERROR;
    }

    if (anmEntry->alphaTexturePathOffset != 0)
    {
        texturePath = OFFSET_PTR(char *, anmEntry, anmEntry->alphaTexturePathOffset);
        if (this->LoadTextureAlphaChannel(anmEntry->textureId, texturePath, anmEntry->format, anmEntry->colorKey) !=
            ZUN_SUCCESS)
        {
            g_GameErrorContext.Fatal(TH_ERR_ANMMANAGER_TEXTURE_CORRUPTED, texturePath);
            return ZUN_ERROR;
        }
    }

    anmEntry->idOffset = idOffset;

    u32 *curOffset = anmEntry->spriteOffsets;

    AnmRawSprite *rawSprite;

    i32 i;
    for (i = 0; i < this->anmFiles[anmSlot]->numSprites; i++, curOffset++)
    {
        rawSprite = OFFSET_PTR(AnmRawSprite *, anmEntry, *curOffset);

        AnmLoadedSprite loadedSprite;
        loadedSprite.textureId = this->anmFiles[anmSlot]->textureId;
        loadedSprite.bounds.left = rawSprite->position.x;
        loadedSprite.bounds.top = rawSprite->position.y;
        loadedSprite.bounds.right = rawSprite->position.x + rawSprite->size.x;
        loadedSprite.bounds.bottom = rawSprite->position.y + rawSprite->size.y;
        loadedSprite.textureWidth = anmEntry->width;
        loadedSprite.textureHeight = anmEntry->height;
        this->LoadSprite(rawSprite->id + idOffset, &loadedSprite);
    }

    for (i = 0; i < anmEntry->numScripts; i++, curOffset += 2)
    {
        this->scripts[curOffset[0] + idOffset] = OFFSET_PTR(AnmRawInstr *, anmEntry, curOffset[1]);
        this->idOffsetsByScript[curOffset[0] + idOffset] = idOffset;
    }

    this->idOffsetsByFile[anmSlot] = idOffset;

    return ZUN_SUCCESS;
}

#pragma var_order(entry, spriteId, idOffset, i, curOffset)
void AnmManager::UnloadAnm(i32 anmSlot)
{
    if (this->anmFiles[anmSlot] != NULL)
    {
        i32 *spriteId;
        i32 idOffset = this->idOffsetsByFile[anmSlot];
        u32 *curOffset = this->anmFiles[anmSlot]->spriteOffsets;

        i32 i;
        for (i = 0; i < this->anmFiles[anmSlot]->numSprites; i++, curOffset++)
        {
            spriteId = OFFSET_PTR(i32 *, this->anmFiles[anmSlot], *curOffset);
            ZERO_MEMORY(&this->sprites[*spriteId + idOffset]);
            this->sprites[*spriteId + idOffset].textureId = NO_TEXTURE;
        }

        for (i = 0; i < this->anmFiles[anmSlot]->numScripts; i++, curOffset += 2)
        {
            this->scripts[curOffset[0] + idOffset] = NULL;
            this->idOffsetsByScript[curOffset[0] + idOffset] = 0;
        }
        this->idOffsetsByFile[anmSlot] = 0;
        AnmRawEntry *entry = this->anmFiles[anmSlot];
        this->UnloadTexture(entry->textureId);
        ZUN_FREE(this->anmFiles[anmSlot]);
        this->anmFiles[anmSlot] = NULL;
        this->currentBlendMode = AnmBlendMode_NotSet;
        this->currentColorOp = AnmColorOp_NotSet;
        this->currentVertexShader = AnmVertexShader_NotSet;
        this->currentTexture = NULL;
    }
}

void AnmManager::UnloadTexture(i32 textureId)
{
    SAFE_RELEASE(this->textures[textureId]);
    ZUN_FREE(this->textureFiles[textureId]);
    this->textureFiles[textureId] = NULL;
}

void AnmManager::LoadSprite(u32 spriteId, AnmLoadedSprite *sprite)
{
    this->sprites[spriteId] = *sprite;
    this->sprites[spriteId].uniqueId = this->spriteCount++;

    this->sprites[spriteId].uv.left = this->sprites[spriteId].bounds.left / (this->sprites[spriteId].textureWidth);
    this->sprites[spriteId].uv.right = this->sprites[spriteId].bounds.right / (this->sprites[spriteId].textureWidth);
    this->sprites[spriteId].uv.top = this->sprites[spriteId].bounds.top / (this->sprites[spriteId].textureHeight);
    this->sprites[spriteId].uv.bottom = this->sprites[spriteId].bounds.bottom / (this->sprites[spriteId].textureHeight);

    this->sprites[spriteId].width = this->sprites[spriteId].bounds.right - this->sprites[spriteId].bounds.left;
    this->sprites[spriteId].height = this->sprites[spriteId].bounds.bottom - this->sprites[spriteId].bounds.top;
}

ZunResult AnmManager::SetSprite(AnmVm *vm, i32 spriteId)
{
    if (!IS_VALID_TEXTURE_ID(this->sprites[spriteId].textureId))
    {
        return ZUN_ERROR;
    }

    vm->spriteId = spriteId;
    vm->sprite = &this->sprites[spriteId];
    D3DXMatrixIdentity(&vm->matrix);
    vm->matrix.m[0][0] = vm->sprite->width / vm->sprite->textureWidth;
    vm->matrix.m[1][1] = vm->sprite->height / vm->sprite->textureHeight;

    return ZUN_SUCCESS;
}

void AnmManager::SetAndExecuteScript(AnmVm *vm, AnmRawInstr *script)
{
    vm->flags.flip = AnmVmMirror_None;
    vm->Initialize();
    vm->script = script;
    vm->currentInstruction = vm->script;

    vm->scriptTime = 0;

    vm->flags.isVisible = false;
    if (script != NULL)
    {
        this->RunAnm(vm);
    }
}

void AnmManager::SetRenderStateForVm(AnmVm *vm)
{
    if (this->currentBlendMode != vm->flags.blendMode)
    {
        this->currentBlendMode = vm->flags.blendMode;
        if (this->currentBlendMode == AnmBlendMode_Normal)
        {
            g_Supervisor.d3dDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        }
        else // AnmBlendMode_Additive
        {
            g_Supervisor.d3dDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
        }
    }
    if (!g_Supervisor.IsHardwareBlendingDisabled() && !g_Supervisor.IsColorCompositingDisabled() &&
        this->currentColorOp != vm->flags.colorOp)
    {
        this->currentColorOp = vm->flags.colorOp;
        if (this->currentColorOp == AnmColorOp_Modulate)
        {
            g_Supervisor.d3dDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        }
        else // AnmColorOp_Add
        {
            g_Supervisor.d3dDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_ADD);
        }
    }
    if (!g_Supervisor.IsVertexBufferDisabled())
    {
        if (this->currentTextureFactor != vm->color)
        {
            this->currentTextureFactor = vm->color;
            g_Supervisor.d3dDevice->SetRenderState(D3DRS_TEXTUREFACTOR, this->currentTextureFactor);
        }
    }
    else
    {
        g_QuadsToDrawNoVertexBuf[0].diffuse = vm->color;
        g_QuadsToDrawNoVertexBuf[1].diffuse = vm->color;
        g_QuadsToDrawNoVertexBuf[2].diffuse = vm->color;
        g_QuadsToDrawNoVertexBuf[3].diffuse = vm->color;
        g_PrimitivesToDrawUnknown[0].diffuse = vm->color;
        g_PrimitivesToDrawUnknown[1].diffuse = vm->color;
        g_PrimitivesToDrawUnknown[2].diffuse = vm->color;
        g_PrimitivesToDrawUnknown[3].diffuse = vm->color;
    }
    if (!g_Supervisor.IsDepthTestDisabled() && this->currentZWriteDisable != vm->flags.zWriteDisable)
    {
        this->currentZWriteDisable = vm->flags.zWriteDisable;
        if (!this->currentZWriteDisable)
        {
            g_Supervisor.d3dDevice->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
        }
        else
        {
            g_Supervisor.d3dDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
        }
    }
}

ZunResult AnmManager::DrawSprite(AnmVm *vm, BOOL roundVertices)
{
    static const f32 g_ZeroPointFive = 0.5f;
    if (roundVertices)
    {
        __asm {
            fld g_PrimitivesToDrawVertexBuf[0 * TYPE g_PrimitivesToDrawVertexBuf]
            frndint
            fsub g_ZeroPointFive
            fld g_PrimitivesToDrawVertexBuf[1 * TYPE g_PrimitivesToDrawVertexBuf]
            frndint
            fsub g_ZeroPointFive
            fld g_PrimitivesToDrawVertexBuf[0 * TYPE g_PrimitivesToDrawVertexBuf + SIZE FLOAT]
            frndint
            fsub g_ZeroPointFive
            fld g_PrimitivesToDrawVertexBuf[2 * TYPE g_PrimitivesToDrawVertexBuf + SIZE FLOAT]
            frndint
            fsub g_ZeroPointFive
            fst g_PrimitivesToDrawVertexBuf[2 * TYPE g_PrimitivesToDrawVertexBuf + SIZE FLOAT]
            fstp g_PrimitivesToDrawVertexBuf[3 * TYPE g_PrimitivesToDrawVertexBuf + SIZE FLOAT]
            fst g_PrimitivesToDrawVertexBuf[0 * TYPE g_PrimitivesToDrawVertexBuf + SIZE FLOAT]
            fstp g_PrimitivesToDrawVertexBuf[1 * TYPE g_PrimitivesToDrawVertexBuf + SIZE FLOAT]
            fst g_PrimitivesToDrawVertexBuf[1 * TYPE g_PrimitivesToDrawVertexBuf]
            fstp g_PrimitivesToDrawVertexBuf[3 * TYPE g_PrimitivesToDrawVertexBuf]
            fst g_PrimitivesToDrawVertexBuf[0 * TYPE g_PrimitivesToDrawVertexBuf]
            fstp g_PrimitivesToDrawVertexBuf[2 * TYPE g_PrimitivesToDrawVertexBuf]
        }
    }
    g_PrimitivesToDrawVertexBuf[0].position.z = g_PrimitivesToDrawVertexBuf[1].position.z =
        g_PrimitivesToDrawVertexBuf[2].position.z = g_PrimitivesToDrawVertexBuf[3].position.z = vm->pos.z;
    if (this->currentSprite != vm->sprite)
    {
        this->currentSprite = vm->sprite;
        g_PrimitivesToDrawVertexBuf[0].texture_u = g_PrimitivesToDrawVertexBuf[2].texture_u =
            vm->sprite->uv.left + vm->uvScroll.x;
        g_PrimitivesToDrawVertexBuf[1].texture_u = g_PrimitivesToDrawVertexBuf[3].texture_u =
            vm->sprite->uv.right + vm->uvScroll.x;
        g_PrimitivesToDrawVertexBuf[0].texture_v = g_PrimitivesToDrawVertexBuf[1].texture_v =
            vm->sprite->uv.top + vm->uvScroll.y;
        g_PrimitivesToDrawVertexBuf[2].texture_v = g_PrimitivesToDrawVertexBuf[3].texture_v =
            vm->sprite->uv.bottom + vm->uvScroll.y;
        if (this->currentTexture != this->textures[vm->sprite->textureId])
        {
            this->currentTexture = this->textures[vm->sprite->textureId];
            g_Supervisor.d3dDevice->SetTexture(0, this->currentTexture);
        }
        // clang-format off
#if BUILT_SINCE(101)
    }
#endif
    // 1.00 only sets the vertex shader when the sprite changes.
    if (this->currentVertexShader != AnmVertexShader_SpriteVertex)
    {
        if (!g_Supervisor.IsVertexBufferDisabled())
        {
            g_Supervisor.d3dDevice->SetVertexShader(D3DFVF_TEX1 | D3DFVF_XYZRHW);
        }
        else
        {
            g_Supervisor.d3dDevice->SetVertexShader(D3DFVF_TEX1 | D3DFVF_DIFFUSE | D3DFVF_XYZRHW);
        }
        this->currentVertexShader = AnmVertexShader_SpriteVertex;
    }
#if BUILT_BEFORE(101)
    }
#endif
    this->SetRenderStateForVm(vm);
    if (!g_Supervisor.IsVertexBufferDisabled())
    {
        g_Supervisor.d3dDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, g_PrimitivesToDrawVertexBuf,
                                                sizeof(VertexTex1Xyzrwh));
    }
    else
    {
        g_QuadsToDrawNoVertexBuf[0].position.x = g_PrimitivesToDrawVertexBuf[0].position.x;
        g_QuadsToDrawNoVertexBuf[0].position.y = g_PrimitivesToDrawVertexBuf[0].position.y;
        g_QuadsToDrawNoVertexBuf[0].position.z = g_PrimitivesToDrawVertexBuf[0].position.z;
        g_QuadsToDrawNoVertexBuf[1].position.x = g_PrimitivesToDrawVertexBuf[1].position.x;
        g_QuadsToDrawNoVertexBuf[1].position.y = g_PrimitivesToDrawVertexBuf[1].position.y;
        g_QuadsToDrawNoVertexBuf[1].position.z = g_PrimitivesToDrawVertexBuf[1].position.z;
        g_QuadsToDrawNoVertexBuf[2].position.x = g_PrimitivesToDrawVertexBuf[2].position.x;
        g_QuadsToDrawNoVertexBuf[2].position.y = g_PrimitivesToDrawVertexBuf[2].position.y;
        g_QuadsToDrawNoVertexBuf[2].position.z = g_PrimitivesToDrawVertexBuf[2].position.z;
        g_QuadsToDrawNoVertexBuf[3].position.x = g_PrimitivesToDrawVertexBuf[3].position.x;
        g_QuadsToDrawNoVertexBuf[3].position.y = g_PrimitivesToDrawVertexBuf[3].position.y;
        g_QuadsToDrawNoVertexBuf[3].position.z = g_PrimitivesToDrawVertexBuf[3].position.z;
        g_QuadsToDrawNoVertexBuf[0].texture_u = g_QuadsToDrawNoVertexBuf[2].texture_u =
            vm->sprite->uv.left + vm->uvScroll.x;
        g_QuadsToDrawNoVertexBuf[1].texture_u = g_QuadsToDrawNoVertexBuf[3].texture_u =
            vm->sprite->uv.right + vm->uvScroll.x;
        g_QuadsToDrawNoVertexBuf[0].texture_v = g_QuadsToDrawNoVertexBuf[1].texture_v =
            vm->sprite->uv.top + vm->uvScroll.y;
        g_QuadsToDrawNoVertexBuf[2].texture_v = g_QuadsToDrawNoVertexBuf[3].texture_v =
            vm->sprite->uv.bottom + vm->uvScroll.y;
        g_Supervisor.d3dDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, g_QuadsToDrawNoVertexBuf,
                                                sizeof(VertexTex1DiffuseXyzrwh));
    }
    return ZUN_SUCCESS;
}
// clang-format on

#pragma var_order(halfWidth, halfHeight)
ZunResult AnmManager::Draw2D(AnmVm *vm)
{
    if (!vm->IsVisible())
    {
        return ZUN_ERROR;
    }
    if (!vm->flags.isVisibleOverride)
    {
        return ZUN_ERROR;
    }
#if BUILT_SINCE(102)
    if (vm->color == COLOR_NONE)
    {
        return ZUN_ERROR;
    }
#endif
    f32 halfWidth = vm->sprite->width * vm->scaleX / 2.0f;
    f32 halfHeight = vm->sprite->height * vm->scaleY / 2.0f;
    if (!(vm->flags.anchor & AnmVmAnchor_Left))
    {
        g_PrimitivesToDrawVertexBuf[0].position.x = g_PrimitivesToDrawVertexBuf[2].position.x = vm->pos.x - halfWidth;
        g_PrimitivesToDrawVertexBuf[1].position.x = g_PrimitivesToDrawVertexBuf[3].position.x = vm->pos.x + halfWidth;
    }
    else
    {
        g_PrimitivesToDrawVertexBuf[0].position.x = g_PrimitivesToDrawVertexBuf[2].position.x = vm->pos.x;
        g_PrimitivesToDrawVertexBuf[1].position.x = g_PrimitivesToDrawVertexBuf[3].position.x =
            vm->pos.x + halfWidth + halfWidth;
    }
    if (!(vm->flags.anchor & AnmVmAnchor_Top))
    {
        g_PrimitivesToDrawVertexBuf[0].position.y = g_PrimitivesToDrawVertexBuf[1].position.y = vm->pos.y - halfHeight;
        g_PrimitivesToDrawVertexBuf[2].position.y = g_PrimitivesToDrawVertexBuf[3].position.y = vm->pos.y + halfHeight;
    }
    else
    {
        g_PrimitivesToDrawVertexBuf[0].position.y = g_PrimitivesToDrawVertexBuf[1].position.y = vm->pos.y;
        g_PrimitivesToDrawVertexBuf[2].position.y = g_PrimitivesToDrawVertexBuf[3].position.y =
            vm->pos.y + halfHeight + halfHeight;
    }
    return this->DrawSprite(vm, RENDER_VERTICES_ROUND_INPUTS);
}

void AnmManager::TranslateRotation(D3DXVECTOR3 *coord, f32 x, f32 y, f32 sine, f32 cosine, f32 xOffset, f32 yOffset)
{
    coord->x = x * cosine + y * sine + xOffset;
    coord->y = -x * sine + y * cosine + yOffset;
}

#pragma var_order(halfWidth, halfHeight, y, x, yOffset, rotation, xOffset)
ZunResult AnmManager::Draw2DRotated(AnmVm *vm)
{
    f32 yOffset;
    f32 xOffset;
    f32 halfWidth;
    f32 halfHeight;
    f32 x;
    f32 y;
    f32 rotation;

    if (vm->rotation.z == 0.0f)
    {
        return this->Draw2D(vm);
    }
    if (!vm->IsVisible())
    {
        return ZUN_ERROR;
    }
    if (!vm->flags.isVisibleOverride)
    {
        return ZUN_ERROR;
    }
#if BUILT_SINCE(102)
    if (vm->color == COLOR_NONE)
    {
        return ZUN_ERROR;
    }
#endif
    rotation = vm->rotation.z;
    sincos(rotation, yOffset, xOffset);
    x = rintf(vm->pos.x);
    y = rintf(vm->pos.y);
    halfWidth = rintf(vm->sprite->width * vm->scaleX / 2.0f);
    halfHeight = rintf(vm->sprite->height * vm->scaleY / 2.0f);
    this->TranslateRotation(&g_PrimitivesToDrawVertexBuf[0].position, -halfWidth - 0.5f, -halfHeight - 0.5f, yOffset,
                            xOffset, x, y);
    this->TranslateRotation(&g_PrimitivesToDrawVertexBuf[1].position, halfWidth - 0.5f, -halfHeight - 0.5f, yOffset,
                            xOffset, x, y);
    this->TranslateRotation(&g_PrimitivesToDrawVertexBuf[2].position, -halfWidth - 0.5f, halfHeight - 0.5f, yOffset,
                            xOffset, x, y);
    this->TranslateRotation(&g_PrimitivesToDrawVertexBuf[3].position, halfWidth - 0.5f, halfHeight - 0.5f, yOffset,
                            xOffset, x, y);
    g_PrimitivesToDrawVertexBuf[0].position.z = g_PrimitivesToDrawVertexBuf[1].position.z =
        g_PrimitivesToDrawVertexBuf[2].position.z = g_PrimitivesToDrawVertexBuf[3].position.z = vm->pos.z;
    if (vm->flags.anchor & AnmVmAnchor_Left)
    {
        g_PrimitivesToDrawVertexBuf[0].position.x += halfWidth;
        g_PrimitivesToDrawVertexBuf[1].position.x += halfWidth;
        g_PrimitivesToDrawVertexBuf[2].position.x += halfWidth;
        g_PrimitivesToDrawVertexBuf[3].position.x += halfWidth;
    }
    if (vm->flags.anchor & AnmVmAnchor_Top)
    {
        g_PrimitivesToDrawVertexBuf[0].position.y += halfHeight;
        g_PrimitivesToDrawVertexBuf[1].position.y += halfHeight;
        g_PrimitivesToDrawVertexBuf[2].position.y += halfHeight;
        g_PrimitivesToDrawVertexBuf[3].position.y += halfHeight;
    }
    return this->DrawSprite(vm, RENDER_VERTICES_DEFAULT);
}

#pragma var_order(halfWidth, halfHeight)
ZunResult AnmManager::Draw2DSmooth(AnmVm *vm)
{
    if (!vm->IsVisible())
    {
        return ZUN_ERROR;
    }
    if (!vm->flags.isVisibleOverride)
    {
        return ZUN_ERROR;
    }
#if BUILT_SINCE(102)
    if (vm->color == COLOR_NONE)
    {
        return ZUN_ERROR;
    }
#endif

    f32 halfWidth = vm->sprite->width * vm->scaleX / 2.0f;
    f32 halfHeight = vm->sprite->height * vm->scaleY / 2.0f;
    if (!(vm->flags.anchor & AnmVmAnchor_Left))
    {
        g_PrimitivesToDrawVertexBuf[0].position.x = g_PrimitivesToDrawVertexBuf[2].position.x = vm->pos.x - halfWidth;
        g_PrimitivesToDrawVertexBuf[1].position.x = g_PrimitivesToDrawVertexBuf[3].position.x = vm->pos.x + halfWidth;
    }
    else
    {
        g_PrimitivesToDrawVertexBuf[0].position.x = g_PrimitivesToDrawVertexBuf[2].position.x = vm->pos.x;
        g_PrimitivesToDrawVertexBuf[1].position.x = g_PrimitivesToDrawVertexBuf[3].position.x =
            vm->pos.x + halfWidth + halfWidth;
    }
    if (!(vm->flags.anchor & AnmVmAnchor_Top))
    {
        g_PrimitivesToDrawVertexBuf[0].position.y = g_PrimitivesToDrawVertexBuf[1].position.y = vm->pos.y - halfHeight;
        g_PrimitivesToDrawVertexBuf[2].position.y = g_PrimitivesToDrawVertexBuf[3].position.y = vm->pos.y + halfHeight;
    }
    else
    {
        g_PrimitivesToDrawVertexBuf[0].position.y = g_PrimitivesToDrawVertexBuf[1].position.y = vm->pos.y;
        g_PrimitivesToDrawVertexBuf[2].position.y = g_PrimitivesToDrawVertexBuf[3].position.y =
            vm->pos.y + halfHeight + halfHeight;
    }
    return this->DrawSprite(vm, RENDER_VERTICES_DEFAULT);
}

#pragma var_order(textureMatrix, rotationMatrix, worldTransformMatrix)
ZunResult AnmManager::Draw3DRotated(AnmVm *vm)
{
    D3DXMATRIX worldTransformMatrix;
    D3DXMATRIX rotationMatrix;
    D3DXMATRIX textureMatrix;

    if (!vm->IsVisible())
    {
        return ZUN_ERROR;
    }
    if (!vm->flags.isVisibleOverride)
    {
        return ZUN_ERROR;
    }
#if BUILT_SINCE(102)
    if (vm->color == COLOR_NONE)
    {
        return ZUN_ERROR;
    }
#endif

    worldTransformMatrix = vm->matrix;
    worldTransformMatrix.m[0][0] *= vm->scaleX;
    worldTransformMatrix.m[1][1] *= -vm->scaleY;

    // NOTE: These comparisons being doubles is not a typo
    if (vm->rotation.x != 0.0)
    {
        D3DXMatrixRotationX(&rotationMatrix, vm->rotation.x);
        D3DXMatrixMultiply(&worldTransformMatrix, &worldTransformMatrix, &rotationMatrix);
    }

    if (vm->rotation.y != 0.0)
    {
        D3DXMatrixRotationY(&rotationMatrix, vm->rotation.y);
        D3DXMatrixMultiply(&worldTransformMatrix, &worldTransformMatrix, &rotationMatrix);
    }

    if (vm->rotation.z != 0.0)
    {
        D3DXMatrixRotationZ(&rotationMatrix, vm->rotation.z);
        D3DXMatrixMultiply(&worldTransformMatrix, &worldTransformMatrix, &rotationMatrix);
    }

    if (!(vm->flags.anchor & AnmVmAnchor_Left))
    {
        worldTransformMatrix.m[3][0] = vm->pos.x;
    }
    else
    {
        worldTransformMatrix.m[3][0] = fabsf(vm->sprite->width * vm->scaleX / 2.0f) + vm->pos.x;
    }

    if (!(vm->flags.anchor & AnmVmAnchor_Top))
    {
        worldTransformMatrix.m[3][1] = -vm->pos.y;
    }
    else
    {
        worldTransformMatrix.m[3][1] = -vm->pos.y - fabsf(vm->sprite->height * vm->scaleY / 2.0f);
    }

    worldTransformMatrix.m[3][2] = vm->pos.z;

    // Now, set transform matrix.
    g_Supervisor.d3dDevice->SetTransform(D3DTS_WORLD, &worldTransformMatrix);

    // Load sprite if vm->sprite is not the same as current sprite.
    if (this->currentSprite != vm->sprite)
    {
        // BUG: DrawSprite expects changing the current sprite to have updated
        // the UV coords in g_PrimitivesToDrawVertexBuf, but that doesn't happen
        // here. This causes stale UVs to be used if the next DrawSprite call
        // uses the same sprite, which happens with laser/bullet spawn effects
        // when hardware vertices aren't supported.
        //
        // Before version 1.01 this also applied to the current FVF type and
        // caused sprites to stop rendering. ZUN likely got a bug report about
        // this and moved the FVF change out of the sprite logic, but didn't
        // consider UV coordinates. The result looks "close enough" so people
        // may not have reported the new form of the issue.
        this->currentSprite = vm->sprite;
        textureMatrix = vm->matrix;
        textureMatrix.m[2][0] = vm->sprite->uv.left + vm->uvScroll.x;
        textureMatrix.m[2][1] = vm->sprite->uv.top + vm->uvScroll.y;
        g_Supervisor.d3dDevice->SetTransform(D3DTS_TEXTURE0, &textureMatrix);
        if (this->currentTexture != this->textures[vm->sprite->textureId])
        {
            this->currentTexture = this->textures[vm->sprite->textureId];
            g_Supervisor.d3dDevice->SetTexture(0, this->currentTexture);
        }
        // clang-format off
#if BUILT_SINCE(101)
    }
#endif

    // Set vertex shader to TEX1 | XYZ (1.00 only does this when the sprite changes)
    if (this->currentVertexShader != AnmVertexShader_RenderVertexInfo)
    {
        if (!g_Supervisor.IsVertexBufferDisabled())
        {
            g_Supervisor.d3dDevice->SetVertexShader(D3DFVF_TEX1 | D3DFVF_XYZ);
            g_Supervisor.d3dDevice->SetStreamSource(0, this->vertexBuffer, sizeof(RenderVertexInfo));
        }
        else
        {
            g_Supervisor.d3dDevice->SetVertexShader(D3DFVF_TEX1 | D3DFVF_DIFFUSE | D3DFVF_XYZ);
        }
        this->currentVertexShader = AnmVertexShader_RenderVertexInfo;
    }
#if BUILT_BEFORE(101)
    }
#endif

    // Reset the render state based on the settings fo the given VM.
    this->SetRenderStateForVm(vm);

    // Draw the VM.
    if (!g_Supervisor.IsVertexBufferDisabled())
    {
        g_Supervisor.d3dDevice->DrawPrimitive(D3DPT_TRIANGLESTRIP, 0, 2);
    }
    else
    {
        g_Supervisor.d3dDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, g_PrimitivesToDrawUnknown,
                                                sizeof(VertexTex1DiffuseXyz));
    }
    return ZUN_SUCCESS;
}
// clang-format on

#pragma var_order(textureMatrix, unusedMatrix, worldTransformMatrix)
ZunResult AnmManager::Draw3D(AnmVm *vm)
{
    D3DXMATRIX worldTransformMatrix;
    D3DXMATRIX unusedMatrix;
    D3DXMATRIX textureMatrix;

    if (!vm->IsVisible())
    {
        return ZUN_ERROR;
    }
    if (!vm->flags.isVisibleOverride)
    {
        return ZUN_ERROR;
    }

    if (vm->rotation.x != 0.0f || vm->rotation.y != 0.0f || vm->rotation.z != 0.0f)
    {
        return this->Draw3DRotated(vm);
    }

#if BUILT_SINCE(102)
    if (vm->color == COLOR_NONE)
    {
        return ZUN_ERROR;
    }
#endif

    worldTransformMatrix = vm->matrix;
    worldTransformMatrix.m[3][0] = rintf(vm->pos.x) - 0.5f;
    worldTransformMatrix.m[3][1] = -rintf(vm->pos.y) + 0.5f;
    if (vm->flags.anchor & AnmVmAnchor_Left)
    {
        worldTransformMatrix.m[3][0] += vm->sprite->width * vm->scaleX / 2.0f;
    }
    if (vm->flags.anchor & AnmVmAnchor_Top)
    {
        worldTransformMatrix.m[3][1] -= vm->sprite->height * vm->scaleY / 2.0f;
    }
    worldTransformMatrix.m[3][2] = vm->pos.z;
    worldTransformMatrix.m[0][0] *= vm->scaleX;
    worldTransformMatrix.m[1][1] *= -vm->scaleY;
    g_Supervisor.d3dDevice->SetTransform(D3DTS_WORLD, &worldTransformMatrix);

    if (this->currentSprite != vm->sprite)
    {
        this->currentSprite = vm->sprite;
        textureMatrix = vm->matrix;
        textureMatrix.m[2][0] = vm->sprite->uv.left + vm->uvScroll.x;
        textureMatrix.m[2][1] = vm->sprite->uv.top + vm->uvScroll.y;
        g_Supervisor.d3dDevice->SetTransform(D3DTS_TEXTURE0, &textureMatrix);
        if (this->currentTexture != this->textures[vm->sprite->textureId])
        {
            this->currentTexture = this->textures[vm->sprite->textureId];
            g_Supervisor.d3dDevice->SetTexture(0, this->currentTexture);
        }
        if (this->currentVertexShader != AnmVertexShader_RenderVertexInfo)
        {
            if (!g_Supervisor.IsVertexBufferDisabled())
            {
                g_Supervisor.d3dDevice->SetVertexShader(D3DFVF_TEX1 | D3DFVF_XYZ);
                g_Supervisor.d3dDevice->SetStreamSource(0, this->vertexBuffer, sizeof(RenderVertexInfo));
            }
            else
            {
                g_Supervisor.d3dDevice->SetVertexShader(D3DFVF_TEX1 | D3DFVF_DIFFUSE | D3DFVF_XYZ);
            }
            this->currentVertexShader = AnmVertexShader_RenderVertexInfo;
        }
    }
    this->SetRenderStateForVm(vm);
    if (!g_Supervisor.IsVertexBufferDisabled())
    {
        g_Supervisor.d3dDevice->DrawPrimitive(D3DPT_TRIANGLESTRIP, 0, 2);
    }
    else
    {
        g_Supervisor.d3dDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, g_PrimitivesToDrawUnknown,
                                                sizeof(VertexTex1DiffuseXyz));
    }
    return ZUN_SUCCESS;
}

#define GET_ARG_IMM(type, num) ((type *)curInstr->args)[num]
#define INT_ARG_IMM(num) GET_ARG_IMM(i32, num)
#define FLOAT_ARG_IMM(num) GET_ARG_IMM(float, num)

i32 AnmManager::RunAnm(AnmVm *vm)
{
    if (vm->currentInstruction == NULL)
    {
        return SCRIPT_STOPPED;
    }

    if (vm->pendingInterrupt != 0)
    {
        goto run_interrupt;
    }

    AnmRawInstr *curInstr;
    while (curInstr = vm->currentInstruction, curInstr->time <= (i32)vm->scriptTime)
    {
        switch (curInstr->opcode)
        {
        case ANM_OPCODE_ANM_DELETE:
            vm->flags.isVisible = false;
            // fallthrough
        case ANM_OPCODE_ANM_STATIC:
            vm->currentInstruction = NULL;
            return SCRIPT_STOPPED;

        case ANM_OPCODE_SET_SPRITE:
            vm->flags.isVisible = true;
            this->SetSprite(vm, INT_ARG_IMM(0) + this->idOffsetsByScript[vm->scriptId]);
            vm->timeOfLastSpriteSet = vm->scriptTime;
            break;
        case ANM_OPCODE_SPRITE_SET_RAND: {
            vm->flags.isVisible = true;
            u32 *args = (u32 *)curInstr->args;
            this->SetSprite(vm, args[0] + g_Rng.GetRandomU16InRange(args[1]) + this->idOffsetsByScript[vm->scriptId]);
            vm->timeOfLastSpriteSet = vm->scriptTime;
            break;
        }
        case ANM_OPCODE_SCALE:
            vm->scaleX = FLOAT_ARG_IMM(0);
            vm->scaleY = FLOAT_ARG_IMM(1);
            break;
        case ANM_OPCODE_ALPHA:
            ALPHA(vm->color) = INT_ARG_IMM(0) & 0xff;
            break;
        case ANM_OPCODE_COLOR:
            vm->color = COLOR_COMBINE_ALPHA(INT_ARG_IMM(0), vm->color);
            break;
        case ANM_OPCODE_JUMP:
            vm->currentInstruction = OFFSET_PTR(AnmRawInstr *, vm->script, INT_ARG_IMM(0));
            vm->scriptTime.current = vm->currentInstruction->time;
            continue;
        case ANM_OPCODE_SCALE_FLIP_X:
            vm->flags.flip ^= AnmVmMirror_X;
            vm->scaleX *= -1.0f;
            break;
        case ANM_OPCODE_POSITION_MODE:
            vm->flags.positionMode = INT_ARG_IMM(0);
            break;
        case ANM_OPCODE_SCALE_FLIP_Y:
            vm->flags.flip ^= AnmVmMirror_Y;
            vm->scaleY *= -1.0f;
            break;
        case ANM_OPCODE_ROTATION: {
            f32 *rotationVals = (f32 *)curInstr->args;
            vm->rotation.x = *rotationVals++;
            vm->rotation.y = *rotationVals++;
            vm->rotation.z = *rotationVals;
            break;
        }
        case ANM_OPCODE_ROTATION_SPEED: {
            f32 *angleVelVals = (f32 *)curInstr->args;
            vm->angleVel.x = *angleVelVals++;
            vm->angleVel.y = *angleVelVals++;
            vm->angleVel.z = *angleVelVals;
            break;
        }
        case ANM_OPCODE_SCALE_SPEED: {
            f32 *scaleInterpVals = (f32 *)curInstr->args;
            vm->scaleInterpFinalX = *scaleInterpVals++;
            vm->scaleInterpFinalY = *scaleInterpVals;
            vm->scaleInterpDuration = 0;
            break;
        }
        case ANM_OPCODE_SCALE_INTERP_LINEAR: {
            f32 *scaleInterpVals = (f32 *)curInstr->args;
            vm->scaleInterpFinalX = *scaleInterpVals++;
            vm->scaleInterpFinalY = *scaleInterpVals++;
            vm->scaleInterpDuration = *(u16 *)scaleInterpVals;
            vm->scaleInterpTime = 0;
            vm->scaleInterpInitialX = vm->scaleX;
            vm->scaleInterpInitialY = vm->scaleY;
            break;
        }
        case ANM_OPCODE_ALPHA_INTERP_LINEAR: {
            u32 *alphaInterpVals = (u32 *)curInstr->args;
            vm->colorInterpInitial = vm->color;
            vm->colorInterpFinal = COLOR_SET_ALPHA2(vm->color, alphaInterpVals[0] & 0xff);
            vm->colorInterpDuration = alphaInterpVals[1];
            vm->colorInterpTime = 0;
            break;
        }
        case ANM_OPCODE_BLEND_MODE_ADDITIVE:
            vm->flags.blendMode = AnmBlendMode_Additive;
            break;
        case ANM_OPCODE_BLEND_MODE_NORMAL:
            vm->flags.blendMode = AnmBlendMode_Normal;
            break;
        case ANM_OPCODE_MOVE_POSITION:
            if (vm->flags.positionMode == AnmPositionMode_UsePosition)
            {
                vm->pos = D3DXVECTOR3(FLOAT_ARG_IMM(0), FLOAT_ARG_IMM(1), FLOAT_ARG_IMM(2));
            }
            else // AnmPositionMode_UseOffset
            {
                vm->offset = D3DXVECTOR3(FLOAT_ARG_IMM(0), FLOAT_ARG_IMM(1), FLOAT_ARG_IMM(2));
            }
            break;
        case ANM_OPCODE_MOVE_POSITION_INTERP_DECELERATE_FAST:
            vm->flags.moveInterpMode = AnmVmInterp_DecelerateFast;
            goto move_position_interp_common;
        case ANM_OPCODE_MOVE_POSITION_INTERP_DECELERATE_SLOW:
            vm->flags.moveInterpMode = AnmVmInterp_DecelerateSlow;
            goto move_position_interp_common;
        case ANM_OPCODE_MOVE_POSITION_INTERP_LINEAR:
            vm->flags.moveInterpMode = AnmVmInterp_Linear;
        move_position_interp_common:
            if (vm->flags.positionMode == AnmPositionMode_UsePosition)
            {
                vm->posInterpInitial = vm->pos;
            }
            else // AnmPositionMode_UseOffset
            {
                vm->posInterpInitial = vm->offset;
            }
            vm->posInterpFinal = D3DXVECTOR3(FLOAT_ARG_IMM(0), FLOAT_ARG_IMM(1), FLOAT_ARG_IMM(2));
            vm->posInterpDuration = INT_ARG_IMM(3);
            vm->posInterpTime = 0;
            break;
        case ANM_OPCODE_ANM_HALT_INVISIBLE:
            vm->flags.isVisible = false;
            // fallthrough
        case ANM_OPCODE_ANM_HALT: {
            if (vm->pendingInterrupt == 0)
            {
                vm->flags.isStopped = true;
                vm->scriptTime--; // Prevent time advancing when returning
                goto break_parser;
            }
        run_interrupt:
            AnmRawInstr *nextInstr = NULL;
            curInstr = vm->script;
            while ((curInstr->opcode != ANM_OPCODE_INTERRUPT_LABEL || vm->pendingInterrupt != INT_ARG_IMM(0)) &&
                   curInstr->opcode != ANM_OPCODE_ANM_DELETE && curInstr->opcode != ANM_OPCODE_ANM_STATIC)
            {
                if (curInstr->opcode == ANM_OPCODE_INTERRUPT_LABEL && INT_ARG_IMM(0) == -1)
                {
                    nextInstr = curInstr;
                }
                curInstr = OFFSET_PTR(AnmRawInstr *, curInstr + 1, curInstr->argsSize);
            }

            vm->pendingInterrupt = 0;
            vm->flags.isStopped = false;
            if (curInstr->opcode != ANM_OPCODE_INTERRUPT_LABEL)
            {
                if (nextInstr == NULL)
                {
                    vm->scriptTime--; // Prevent time advancing when returning
                    goto break_parser;
                }
                curInstr = nextInstr;
            }

            curInstr = OFFSET_PTR(AnmRawInstr *, curInstr + 1, curInstr->argsSize);
            vm->currentInstruction = curInstr;
            vm->scriptTime = vm->currentInstruction->time;
            vm->flags.isVisible = true;
            continue;
        }
        case ANM_OPCODE_ANM_FLAG_VISIBLE:
            vm->flags.isVisible = INT_ARG_IMM(0);
            break;
        case ANM_OPCODE_ANCHOR_TOP_LEFT:
            vm->flags.anchor = AnmVmAnchor_TopLeft;
            break;
        case ANM_OPCODE_SET_AUTO_ROTATE:
            vm->autoRotate = INT_ARG_IMM(0);
            break;
        case ANM_OPCODE_SCROLL_SET_X:
            vm->uvScroll.x += FLOAT_ARG_IMM(0);
            if (vm->uvScroll.x >= 1.0f)
            {
                vm->uvScroll.x -= 1.0f;
            }
            else if (vm->uvScroll.x < 0.0f)
            {
                vm->uvScroll.x += 1.0f;
            }
            break;
        case ANM_OPCODE_SCROLL_SET_Y:
            vm->uvScroll.y += FLOAT_ARG_IMM(0);
            if (vm->uvScroll.y >= 1.0f)
            {
                vm->uvScroll.y -= 1.0f;
            }
            else if (vm->uvScroll.y < 0.0f)
            {
                vm->uvScroll.y += 1.0f;
            }
            break;
        case ANM_OPCODE_FLAG_DISABLE_Z_WRITE:
            vm->flags.zWriteDisable = INT_ARG_IMM(0);
            break;
        case ANM_OPCODE_NOP:
        case ANM_OPCODE_INTERRUPT_LABEL:
        default:
            break;
        }
        vm->currentInstruction = OFFSET_PTR(AnmRawInstr *, curInstr + 1, curInstr->argsSize);
    }

break_parser:
    if (vm->angleVel.x != 0.0f)
    {
        vm->rotation.x = ReduceAngleAdd(vm->rotation.x, g_Supervisor.gameSpeed * vm->angleVel.x);
    }
    if (vm->angleVel.y != 0.0f)
    {
        vm->rotation.y = ReduceAngleAdd(vm->rotation.y, g_Supervisor.gameSpeed * vm->angleVel.y);
    }
    if (vm->angleVel.z != 0.0f)
    {
        vm->rotation.z = ReduceAngleAdd(vm->rotation.z, g_Supervisor.gameSpeed * vm->angleVel.z);
    }
    if (vm->scaleInterpDuration > 0)
    {
        vm->scaleInterpTime++;
        if ((i32)vm->scaleInterpTime >= vm->scaleInterpDuration)
        {
            vm->scaleY = vm->scaleInterpFinalY;
            vm->scaleX = vm->scaleInterpFinalX;
            vm->scaleInterpDuration = 0;
            vm->scaleInterpFinalY = 0.0f;
            vm->scaleInterpFinalX = 0.0f;
        }
        else
        {
            vm->scaleX = ZUN_LERP(vm->scaleInterpInitialX, vm->scaleInterpFinalX,
                                  (f32)vm->scaleInterpTime / vm->scaleInterpDuration);
            vm->scaleY = ZUN_LERP(vm->scaleInterpInitialY, vm->scaleInterpFinalY,
                                  (f32)vm->scaleInterpTime / vm->scaleInterpDuration);
        }
        if (vm->flags.flip & AnmVmMirror_X)
        {
            vm->scaleX *= -1.0f;
        }
        if (vm->flags.flip & AnmVmMirror_Y)
        {
            vm->scaleY *= -1.0f;
        }
    }
    else
    {
        vm->scaleY = g_Supervisor.gameSpeed * vm->scaleInterpFinalY + vm->scaleY;
        vm->scaleX = g_Supervisor.gameSpeed * vm->scaleInterpFinalX + vm->scaleX;
    }

#pragma var_order(colors, interpRatio, colorInterp)
    if (vm->colorInterpDuration > 0)
    {
        vm->colorInterpTime++;
        D3DCOLOR colors[2];
        colors[0] = vm->colorInterpInitial;
        colors[1] = vm->colorInterpFinal;
        float interpRatio = (f32)vm->colorInterpTime / (f32)vm->colorInterpDuration;
        if (interpRatio >= 1.0f)
        {
            interpRatio = 1.0f;
        }
        i32 colorInterp;
        for (i32 i = 0; i < 4; i++)
        {
            colorInterp = ZUN_LERP((f32)COLOR_CHANNEL(colors[0], i), (f32)COLOR_CHANNEL(colors[1], i), interpRatio);
            if (colorInterp < 0)
            {
                colorInterp = 0;
            }
            COLOR_CHANNEL(colors[0], i) = colorInterp >= 256 ? 255 : colorInterp;
        }
        vm->color = colors[0];
        if ((i32)vm->colorInterpTime >= vm->colorInterpDuration)
        {
            vm->colorInterpDuration = 0;
        }
    }

    if (vm->posInterpDuration != 0)
    {
        float interpVal = (f32)vm->posInterpTime / (f32)vm->posInterpDuration;
        if (interpVal >= 1.0f)
        {
            interpVal = 1.0f;
        }
        switch (vm->flags.moveInterpMode)
        {
        case AnmVmInterp_DecelerateSlow:
            interpVal = 1.0f - interpVal;
            interpVal *= interpVal;
            interpVal = 1.0f - interpVal;
            break;
        case AnmVmInterp_DecelerateFast:
            interpVal = 1.0f - interpVal;
            interpVal = interpVal * interpVal * interpVal * interpVal;
            interpVal = 1.0f - interpVal;
            break;
        }
        if (vm->flags.positionMode == AnmPositionMode_UsePosition)
        {
            vm->pos.x = interpVal * vm->posInterpFinal.x + (1.0f - interpVal) * vm->posInterpInitial.x;
            vm->pos.y = interpVal * vm->posInterpFinal.y + (1.0f - interpVal) * vm->posInterpInitial.y;
            vm->pos.z = interpVal * vm->posInterpFinal.z + (1.0f - interpVal) * vm->posInterpInitial.z;
        }
        else // AnmPositionMode_UseOffset
        {
            vm->offset.x = interpVal * vm->posInterpFinal.x + (1.0f - interpVal) * vm->posInterpInitial.x;
            vm->offset.y = interpVal * vm->posInterpFinal.y + (1.0f - interpVal) * vm->posInterpInitial.y;
            vm->offset.z = interpVal * vm->posInterpFinal.z + (1.0f - interpVal) * vm->posInterpInitial.z;
        }

        if ((i32)vm->posInterpTime >= vm->posInterpDuration)
        {
            vm->posInterpDuration = 0;
        }
        vm->posInterpTime++;
    }
    vm->scriptTime++;
    return SCRIPT_RUNNING;
}

void AnmManager::DrawTextToTexture(u32 textureId, i32 xPos, i32 yPos, i32 spriteWidth, i32 spriteHeight, i32 fontWidth,
                                   i32 fontHeight, D3DCOLOR textColor, D3DCOLOR shadowColor, const char *strToPrint)
{
    if (fontWidth <= 0)
    {
        fontWidth = DEFAULT_ANM_FONT_SIZE;
    }
    if (fontHeight <= 0)
    {
        fontHeight = DEFAULT_ANM_FONT_SIZE;
    }
    TextHelper_RenderTextToTexture(xPos, yPos, spriteWidth, spriteHeight, fontWidth, fontHeight, textColor, shadowColor,
                                   strToPrint, this->textures[textureId]);
}

#pragma var_order(args, buffer, fontWidth)
void AnmManager::DrawTextToTextureLeft(AnmVm *vm, D3DCOLOR textColor, D3DCOLOR shadowColor, const char *fmt, ...)
{
    char buffer[64];
    va_list args;

    i32 fontWidth = vm->fontWidth;
    va_start(args, fmt);
    vsprintf(buffer, fmt, args);
    va_end(args);
    this->DrawTextToTexture(vm->sprite->textureId, vm->sprite->bounds.left, vm->sprite->bounds.top,
                            vm->sprite->textureWidth, vm->sprite->textureHeight, fontWidth, vm->fontHeight, textColor,
                            shadowColor, buffer);
    vm->flags.isVisible = true;
}

#pragma var_order(args, secondPartStartX, buffer, fontWidth)
void AnmManager::DrawTextToTextureRight(AnmVm *vm, D3DCOLOR textColor, D3DCOLOR shadowColor, const char *fmt, ...)
{
    char buffer[64];
    va_list args;

    i32 fontWidth = vm->fontWidth <= 0 ? DEFAULT_ANM_FONT_SIZE : vm->fontWidth;
    va_start(args, fmt);
    vsprintf(buffer, fmt, args);
    va_end(args);
    this->DrawTextToTexture(vm->sprite->textureId, vm->sprite->bounds.left, vm->sprite->bounds.top,
                            vm->sprite->textureWidth, vm->sprite->textureHeight, fontWidth, vm->fontHeight, textColor,
                            shadowColor, " ");
    // Calculate the right side of the texture and then subtract the calculated length of the text
    // to get the correct starting pixel for right aligned text within the texture.
    i32 secondPartStartX =
        vm->sprite->bounds.left + vm->sprite->textureWidth - ANM_TEXT_SIZE(buffer, fontWidth + 1) / 2.0f;
    this->DrawTextToTexture(vm->sprite->textureId, secondPartStartX, vm->sprite->bounds.top, vm->sprite->textureWidth,
                            vm->sprite->textureHeight, fontWidth, vm->fontHeight, textColor, shadowColor, buffer);
    vm->flags.isVisible = true;
}

#pragma var_order(args, secondPartStartX, buffer, fontWidth)
void AnmManager::DrawTextToTextureCenter(AnmVm *vm, D3DCOLOR textColor, D3DCOLOR shadowColor, const char *fmt, ...)
{
    char buffer[64];
    va_list args;

    i32 fontWidth = vm->fontWidth <= 0 ? DEFAULT_ANM_FONT_SIZE : vm->fontWidth;
    va_start(args, fmt);
    vsprintf(buffer, fmt, args);
    va_end(args);
    this->DrawTextToTexture(vm->sprite->textureId, vm->sprite->bounds.left, vm->sprite->bounds.top,
                            vm->sprite->textureWidth, vm->sprite->textureHeight, fontWidth, vm->fontHeight, textColor,
                            shadowColor, " ");
    // Calculate the midpoint of the texture and then subtract half the calculated length of the text
    // to get the correct starting pixel for center aligned text within the texture.
    i32 secondPartStartX =
        vm->sprite->bounds.left + vm->sprite->textureWidth / 2.0f - ANM_TEXT_SIZE(buffer, fontWidth + 1) / 4.0f;
    this->DrawTextToTexture(vm->sprite->textureId, secondPartStartX, vm->sprite->bounds.top, vm->sprite->textureWidth,
                            vm->sprite->textureHeight, fontWidth, vm->fontHeight, textColor, shadowColor, buffer);
    vm->flags.isVisible = true;
}

ZunResult AnmManager::LoadSurface(i32 surfaceIdx, const char *path)
{
    if (this->currentSurfaces[surfaceIdx] != NULL)
    {
        this->UnloadSurface(surfaceIdx);
    }
    u8 *data = FileSystem::OpenPath(path);
    if (data == NULL)
    {
        g_GameErrorContext.Fatal(TH_ERR_CANNOT_BE_LOADED, path);
        return ZUN_ERROR;
    }

    LPDIRECT3DSURFACE8 surface;
    if (g_Supervisor.d3dDevice->CreateImageSurface(640, 1024, g_Supervisor.presentParameters.BackBufferFormat,
                                                   &surface) != D3D_OK)
    {
        return ZUN_ERROR;
    }

    if (D3DXLoadSurfaceFromFileInMemory(surface, NULL, NULL, data, g_ReadFileSize, NULL, D3DX_FILTER_NONE, 0,
                                        &this->surfaceInfo[surfaceIdx]) != D3D_OK)
    {
        goto fail;
    }
    if (g_Supervisor.d3dDevice->CreateRenderTarget(this->surfaceInfo[surfaceIdx].Width,
                                                   this->surfaceInfo[surfaceIdx].Height,
                                                   g_Supervisor.presentParameters.BackBufferFormat, D3DMULTISAMPLE_NONE,
                                                   TRUE, &this->currentSurfaces[surfaceIdx]) != D3D_OK &&
        g_Supervisor.d3dDevice->CreateImageSurface(
            this->surfaceInfo[surfaceIdx].Width, this->surfaceInfo[surfaceIdx].Height,
            g_Supervisor.presentParameters.BackBufferFormat, &this->currentSurfaces[surfaceIdx]) != D3D_OK)
    {
        goto fail;
    }
    if (g_Supervisor.d3dDevice->CreateImageSurface(
            this->surfaceInfo[surfaceIdx].Width, this->surfaceInfo[surfaceIdx].Height,
            g_Supervisor.presentParameters.BackBufferFormat, &this->surfaces[surfaceIdx]) != D3D_OK)
    {
        goto fail;
    }

    if (D3DXLoadSurfaceFromSurface(this->currentSurfaces[surfaceIdx], NULL, NULL, surface, NULL, NULL, D3DX_FILTER_NONE,
                                   COLOR_NONE) != D3D_OK)
    {
        goto fail;
    }

    if (D3DXLoadSurfaceFromSurface(this->surfaces[surfaceIdx], NULL, NULL, surface, NULL, NULL, D3DX_FILTER_NONE,
                                   COLOR_NONE) != D3D_OK)
    {
        goto fail;
    }

    SAFE_RELEASE(surface);
    ZUN_FREE(data);
    return ZUN_SUCCESS;

fail:
    SAFE_RELEASE(surface);
    ZUN_FREE(data);
    return ZUN_ERROR;
}

void AnmManager::UnloadSurface(i32 surfaceIdx)
{
    SAFE_RELEASE(this->currentSurfaces[surfaceIdx]);
    SAFE_RELEASE(this->surfaces[surfaceIdx]);
}

#pragma var_order(destPoint, sourceRect, backBufferSurface)
void AnmManager::CopySurfaceToBackBuffer(i32 surfaceIdx, i32 srcX, i32 srcY, i32 dstX, i32 dstY)
{
    if (this->surfaces[surfaceIdx] == NULL)
    {
        return;
    }

    LPDIRECT3DSURFACE8 backBufferSurface;
    if (g_Supervisor.d3dDevice->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &backBufferSurface) != D3D_OK)
    {
        return;
    }
    if (this->currentSurfaces[surfaceIdx] == NULL)
    {
        if (g_Supervisor.d3dDevice->CreateRenderTarget(
                this->surfaceInfo[surfaceIdx].Width, this->surfaceInfo[surfaceIdx].Height,
                g_Supervisor.presentParameters.BackBufferFormat, D3DMULTISAMPLE_NONE, TRUE,
                &this->currentSurfaces[surfaceIdx]) != D3D_OK)
        {
            if (g_Supervisor.d3dDevice->CreateImageSurface(
                    this->surfaceInfo[surfaceIdx].Width, this->surfaceInfo[surfaceIdx].Height,
                    g_Supervisor.presentParameters.BackBufferFormat, &this->currentSurfaces[surfaceIdx]) != D3D_OK)
            {
                backBufferSurface->Release();
                return;
            }
        }
        if (D3DXLoadSurfaceFromSurface(this->currentSurfaces[surfaceIdx], NULL, NULL, this->surfaces[surfaceIdx], NULL,
                                       NULL, D3DX_FILTER_NONE, COLOR_NONE) != D3D_OK)
        {
            backBufferSurface->Release();
            return;
        }
    }

    RECT sourceRect;
    POINT destPoint;
    sourceRect.left = srcX;
    sourceRect.top = srcY;
    sourceRect.right = this->surfaceInfo[surfaceIdx].Width;
    sourceRect.bottom = this->surfaceInfo[surfaceIdx].Height;
    destPoint.x = dstX;
    destPoint.y = dstY;
    g_Supervisor.d3dDevice->CopyRects(this->currentSurfaces[surfaceIdx], &sourceRect, 1, backBufferSurface, &destPoint);
    backBufferSurface->Release();
}

#pragma var_order(destPoint, sourceRect, backBufferSurface)
void AnmManager::CopySurfaceToBackBuffer(i32 surfaceIdx, i32 dstX, i32 dstY, i32 srcX, i32 srcY, i32 width, i32 height)
{
    if (this->surfaces[surfaceIdx] == NULL)
    {
        return;
    }

    LPDIRECT3DSURFACE8 backBufferSurface;
    if (g_Supervisor.d3dDevice->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &backBufferSurface) != D3D_OK)
    {
        return;
    }

    if (this->currentSurfaces[surfaceIdx] == NULL)
    {
        if (g_Supervisor.d3dDevice->CreateRenderTarget(
                this->surfaceInfo[surfaceIdx].Width, this->surfaceInfo[surfaceIdx].Height,
                g_Supervisor.presentParameters.BackBufferFormat, D3DMULTISAMPLE_NONE, TRUE,
                &this->currentSurfaces[surfaceIdx]) != D3D_OK)
        {
            if (g_Supervisor.d3dDevice->CreateImageSurface(
                    this->surfaceInfo[surfaceIdx].Width, this->surfaceInfo[surfaceIdx].Height,
                    g_Supervisor.presentParameters.BackBufferFormat, &this->currentSurfaces[surfaceIdx]) != D3D_OK)
            {
                backBufferSurface->Release();
                return;
            }
        }
        if (D3DXLoadSurfaceFromSurface(this->currentSurfaces[surfaceIdx], NULL, NULL, this->surfaces[surfaceIdx], NULL,
                                       NULL, D3DX_FILTER_NONE, COLOR_NONE) != D3D_OK)
        {
            backBufferSurface->Release();
            return;
        }
    }

    RECT sourceRect;
    POINT destPoint;
    sourceRect.left = srcX;
    sourceRect.top = srcY;
    sourceRect.right = srcX + width;
    sourceRect.bottom = srcY + height;
    destPoint.x = dstX;
    destPoint.y = dstY;
    g_Supervisor.d3dDevice->CopyRects(this->currentSurfaces[surfaceIdx], &sourceRect, 1, backBufferSurface, &destPoint);
    backBufferSurface->Release();
}

#pragma var_order(sourceRect, textureSurface, backBufferSurface)
void AnmManager::CopyBackBufferToTexture(i32 textureId, i32 srcX, i32 srcY, i32 width, i32 height)
{
    if (this->textures[textureId] == NULL)
    {
        return;
    }

    LPDIRECT3DSURFACE8 backBufferSurface;
    if (g_Supervisor.d3dDevice->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &backBufferSurface) != D3D_OK)
    {
        return;
    }

    LPDIRECT3DSURFACE8 textureSurface;
    if (this->textures[textureId]->GetSurfaceLevel(0, &textureSurface) != D3D_OK)
    {
        backBufferSurface->Release();
        return;
    }

    RECT sourceRect;
    sourceRect.left = srcX;
    sourceRect.top = srcY;
    sourceRect.right = srcX + width;
    sourceRect.bottom = srcY + height;
    if (D3DXLoadSurfaceFromSurface(textureSurface, NULL, NULL, backBufferSurface, NULL, &sourceRect, D3DX_DEFAULT,
                                   COLOR_NONE) != D3D_OK)
    {
        textureSurface->Release();
        backBufferSurface->Release();
        return;
    }
    textureSurface->Release();
    backBufferSurface->Release();
}
} // namespace th06
