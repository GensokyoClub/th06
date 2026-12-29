#include "stdafx.h"

#include "ReplayManager.hpp"

#include <stddef.h>
#include <time.h>
#include <string>

namespace th06
{
ReplayManager *g_ReplayManager;

#define TH_BUTTON_REPLAY_CAPTURE                                                                                       \
    (TH_BUTTON_SHOOT | TH_BUTTON_BOMB | TH_BUTTON_FOCUS | TH_BUTTON_SKIP | TH_BUTTON_DIRECTION)

static ChainCallbackResult ReplayManager_OnUpdateRecord(ReplayManager *mgr)
{
    if (!g_GameManager.isInGameplay)
    {
        return CHAIN_CALLBACK_RESULT_CONTINUE;
    }
    u16 inputs = IS_PRESSED(TH_BUTTON_REPLAY_CAPTURE);
    if (inputs != mgr->replayInputs->inputKey)
    {
        mgr->replayInputs++;
        mgr->replayInputStageBookmarks[STAGE_INDEX(g_GameManager.currentStage)] = mgr->replayInputs + 1;
        mgr->replayInputs->frameNum = mgr->frameNum;
        mgr->replayInputs->inputKey = inputs;
    }
    mgr->frameNum++;
    return CHAIN_CALLBACK_RESULT_CONTINUE;
}

static ChainCallbackResult ReplayManager_OnUpdatePlaybackFastForward(ReplayManager *mgr)
{
    if (!g_GameManager.isInGameplay)
    {
        return CHAIN_CALLBACK_RESULT_CONTINUE;
    }
    if (g_Gui.IsMsgActive() && g_Gui.IsDialogueSkippable() && mgr->frameNum % 3 != 2)
    {
        return CHAIN_CALLBACK_RESULT_RESTART_FROM_FIRST_JOB;
    }
    return CHAIN_CALLBACK_RESULT_CONTINUE;
}

static ChainCallbackResult ReplayManager_OnUpdatePlayback(ReplayManager *mgr)
{
    if (!g_GameManager.isInGameplay)
    {
        return CHAIN_CALLBACK_RESULT_CONTINUE;
    }

    while (mgr->frameNum >= mgr->replayInputs[1].frameNum)
    {
        mgr->replayInputs++;
    }
    g_CurFrameInput = IS_PRESSED(0xFFFFFFFF & ~TH_BUTTON_REPLAY_CAPTURE) | mgr->replayInputs->inputKey;
    g_IsEigthFrameInput = false;
    if (g_PreviousFrameKeys == g_CurFrameInput)
    {
        if (g_CountFramesInputsWereHeld >= INPUT_REPEAT_DELAY)
        {
            if (MULTIPLE_OF(g_CountFramesInputsWereHeld, INPUT_REPEAT_RATE))
            {
                g_IsEigthFrameInput = true;
            }
            if (g_CountFramesInputsWereHeld >= INPUT_REPEAT_DELAY + INPUT_REPEAT_RATE)
            {
                g_CountFramesInputsWereHeld = INPUT_REPEAT_DELAY;
            }
        }
        g_CountFramesInputsWereHeld++;
    }
    else
    {
        g_CountFramesInputsWereHeld = 0;
    }
    mgr->frameNum++;
    return CHAIN_CALLBACK_RESULT_CONTINUE;
}

static ChainCallbackResult ReplayManager_OnDraw(ReplayManager *mgr)
{
    return CHAIN_CALLBACK_RESULT_CONTINUE;
}

#pragma var_order(i, decryptedData, obfOffset, obfuscateCursor, checksum, checksumCursor)
ZunResult ValidateReplayData(ReplayData *data, i32 fileSize)
{
    u8 *checksumCursor;
    u32 checksum;
    u8 *obfuscateCursor;
    u8 obfOffset;
    i32 i;

    ReplayData *decryptedData = data;

    if (decryptedData == NULL)
    {
        return ZUN_ERROR;
    }

    if (*(u32 *)decryptedData->magic != *(u32 *)REPLAY_MAGIC)
    {
        return ZUN_ERROR;
    }

    /* Deobfuscate the replay decryptedData */
    obfuscateCursor = (u8 *)&decryptedData->rngValue3;
    obfOffset = decryptedData->key;
    for (i = 0; i < fileSize - (sptr)offsetof(ReplayData, rngValue3); i++, obfuscateCursor++)
    {
        *obfuscateCursor -= obfOffset;
        obfOffset += 7;
    }

    /* Calculate the checksum */
    /* (0x3f000318 + key + sum(c for c in decryptedData)) % (2 ** 32) */
    checksumCursor = (u8 *)&decryptedData->key;
    checksum = 0x3f000318;
    for (i = 0; i < fileSize - (sptr)offsetof(ReplayData, key); i++, checksumCursor++)
    {
        checksum += *checksumCursor;
    }

    if (checksum != decryptedData->checksum)
    {
        return ZUN_ERROR;
    }

    if (decryptedData->version != REPLAY_VERSION)
    {
        return ZUN_ERROR;
    }

    return ZUN_SUCCESS;
}

static ZunResult ReplayManager_AddedCallbackRecord(ReplayManager *mgr)
{
    mgr->frameNum = 0;
    if (mgr->replayData == NULL)
    {
        mgr->replayData = ZUN_NEW(ReplayData); // BUG: allocated with new, cleaned up with free
        memcpy(mgr->replayData->magic, REPLAY_MAGIC, 4);
        mgr->replayData->shottypeId = CURRENT_SHOTTYPE();
        mgr->replayData->version = REPLAY_VERSION;
        mgr->replayData->difficulty = g_GameManager.difficulty;
        memcpy(mgr->replayData->name, "NO NAME", 4); // why is this 4
        for (i32 i = 0; i < STAGE_COUNT; i++)
        {
            mgr->replayData->stageReplayData[i] = NULL;
        }
    }
    else
    {
        ReplayStageData *oldStageReplayData =
            mgr->replayData->stageReplayData[STAGE_INDEX(g_GameManager.currentStage) - 1];
        if (oldStageReplayData == NULL)
        {
            return ZUN_ERROR;
        }
        oldStageReplayData->score = g_GameManager.score;
    }
    if (mgr->replayData->stageReplayData[STAGE_INDEX(g_GameManager.currentStage)] != NULL)
    {
        DebugPrint("error : replay.cpp");
    }
    mgr->replayData->stageReplayData[STAGE_INDEX(g_GameManager.currentStage)] =
        (ReplayStageData *)ZUN_ALLOC(STAGE_REPLAY_BUFFER_SIZE);
    ReplayStageData *stageReplayData = mgr->replayData->stageReplayData[STAGE_INDEX(g_GameManager.currentStage)];
    stageReplayData->bombsRemaining = g_GameManager.bombsRemaining;
    stageReplayData->livesRemaining = g_GameManager.livesRemaining;
    stageReplayData->power = g_GameManager.currentPower;
    stageReplayData->rank = g_GameManager.rank;
    stageReplayData->pointItemsCollected = g_GameManager.pointItemsCollected;
    stageReplayData->randomSeed = g_GameManager.randomSeed;
    stageReplayData->fullPowerScoreIdx = g_GameManager.fullPowerScoreIdx;
    mgr->replayInputs = stageReplayData->replayInputs;
    mgr->replayInputs->frameNum = 0;
    mgr->replayInputs->inputKey = 0;
    mgr->unk44 = 0;
    return ZUN_SUCCESS;
}

static ZunResult ReplayManager_AddedCallbackPlayback(ReplayManager *mgr)
{
    mgr->frameNum = 0;
    if (mgr->replayData == NULL)
    {
#if BUILT_SINCE(100)
        mgr->replayData = (ReplayData *)FileSystem::OpenPath(mgr->replayPath, !g_GameManager.demoMode);
#else
        mgr->replayData = (ReplayData *)FileSystem::OpenPath(mgr->replayPath);
#endif
        if (ValidateReplayData(mgr->replayData, g_ReadFileSize) != ZUN_SUCCESS)
        {
            return ZUN_ERROR;
        }
        for (i32 i = 0; i < STAGE_COUNT; i++)
        {
            if (mgr->replayData->stageReplayData[i] != NULL)
            {
                mgr->replayData->stageReplayData[i] =
                    OFFSET_PTR(ReplayStageData *, mgr->replayData->stageReplayData[i], mgr->replayData);
            }
        }
    }
    if (mgr->replayData->stageReplayData[STAGE_INDEX(g_GameManager.currentStage)] == NULL)
    {
        return ZUN_ERROR;
    }

    ReplayStageData *replayData = mgr->replayData->stageReplayData[STAGE_INDEX(g_GameManager.currentStage)];
    g_GameManager.character = mgr->replayData->shottypeId / SHOTTYPES_PER_CHARACTER;
    g_GameManager.shotType = mgr->replayData->shottypeId % SHOTTYPES_PER_CHARACTER;
    g_GameManager.difficulty = mgr->replayData->difficulty;
    g_GameManager.pointItemsCollected = replayData->pointItemsCollected;
    g_Rng.Initialize(replayData->randomSeed);
    g_GameManager.rank = replayData->rank;
    g_GameManager.livesRemaining = replayData->livesRemaining;
    g_GameManager.bombsRemaining = replayData->bombsRemaining;
    g_GameManager.currentPower = replayData->power;
    mgr->replayInputs = replayData->replayInputs;
    g_GameManager.fullPowerScoreIdx = replayData->fullPowerScoreIdx;
    if (g_GameManager.currentStage >= Stage2 &&
        mgr->replayData->stageReplayData[STAGE_INDEX(g_GameManager.currentStage) - 1] != NULL)
    {
        g_GameManager.score = mgr->replayData->stageReplayData[STAGE_INDEX(g_GameManager.currentStage) - 1]->score;
        g_GameManager.guiScore = g_GameManager.score;
    }
    return ZUN_SUCCESS;
}

static ZunResult ReplayManager_DeletedCallback(ReplayManager *mgr)
{
    g_FuncChain.Cut(mgr->drawChain);
    mgr->drawChain = NULL;
    if (mgr->calcChainPlaybackSkipDialog != NULL)
    {
        g_FuncChain.Cut(mgr->calcChainPlaybackSkipDialog);
        mgr->calcChainPlaybackSkipDialog = NULL;
    }
    ZUN_FREE(g_ReplayManager->replayData);
    ZUN_DELETE(g_ReplayManager);
    g_ReplayManager = NULL;
    return ZUN_SUCCESS;
}

ZunResult ReplayManager_RegisterChain(i32 replayMode, const char *replayPath)
{
    if (g_Supervisor.framerateMultiplier < 0.99f && replayMode == REPLAY_RECORDING)
    {
        return ZUN_SUCCESS;
    }
    g_Supervisor.framerateMultiplier = 1.0f;
    if (g_ReplayManager == NULL)
    {
        ReplayManager *replayMgr = ZUN_NEW(ReplayManager);
        g_ReplayManager = replayMgr;
        replayMgr->replayData = NULL;
        replayMgr->replayMode = replayMode;
        replayMgr->replayPath = replayPath;
        switch (replayMode)
        {
        case REPLAY_RECORDING:
            replayMgr->calcChain = g_FuncChain.CreateElem((ChainCallback)ReplayManager_OnUpdateRecord);
            replayMgr->calcChain->addedCallback = (ChainAddedCallback)ReplayManager_AddedCallbackRecord;
            replayMgr->calcChain->deletedCallback = (ChainDeletedCallback)ReplayManager_DeletedCallback;
            replayMgr->drawChain = g_FuncChain.CreateElem((ChainCallback)ReplayManager_OnDraw);
            replayMgr->calcChain->arg = replayMgr;
            if (g_FuncChain.AddToCalcChain(replayMgr->calcChain, TH_CHAIN_PRIO_CALC_REPLAYMANAGER_RECORD) !=
                ZUN_SUCCESS)
            {
                return ZUN_ERROR;
            }
            replayMgr->calcChainPlaybackSkipDialog = NULL;
            break;
        case REPLAY_PLAYBACK:
            replayMgr->calcChain = g_FuncChain.CreateElem((ChainCallback)ReplayManager_OnUpdatePlayback);
            replayMgr->calcChain->addedCallback = (ChainAddedCallback)ReplayManager_AddedCallbackPlayback;
            replayMgr->calcChain->deletedCallback = (ChainDeletedCallback)ReplayManager_DeletedCallback;
            replayMgr->drawChain = g_FuncChain.CreateElem((ChainCallback)ReplayManager_OnDraw);
            replayMgr->calcChain->arg = replayMgr;
            if (g_FuncChain.AddToCalcChain(replayMgr->calcChain, TH_CHAIN_PRIO_CALC_REPLAYMANAGER_PLAYBACK) !=
                ZUN_SUCCESS)
            {
                return ZUN_ERROR;
            }
            replayMgr->calcChainPlaybackSkipDialog =
                g_FuncChain.CreateElem((ChainCallback)ReplayManager_OnUpdatePlaybackFastForward);
            replayMgr->calcChainPlaybackSkipDialog->arg = replayMgr;
            g_FuncChain.AddToCalcChain(replayMgr->calcChainPlaybackSkipDialog,
                                       TH_CHAIN_PRIO_CALC_REPLAYMANAGER_PLAYBACK_FAST_FORWARD);
            break;
        }
        replayMgr->drawChain->arg = replayMgr;
        g_FuncChain.AddToDrawChain(replayMgr->drawChain, TH_CHAIN_PRIO_DRAW_REPLAYMANAGER);
    }
    else
    {
        switch (replayMode)
        {
        case REPLAY_RECORDING:
            ReplayManager_AddedCallbackRecord(g_ReplayManager);
            break;
        case REPLAY_PLAYBACK:
#if BUILT_SINCE(102g)
            return ReplayManager_AddedCallbackPlayback(g_ReplayManager);
#else
            ReplayManager_AddedCallbackPlayback(g_ReplayManager);
#endif
            break;
        }
    }
    return ZUN_SUCCESS;
}

void StopRecordingReplay()
{
    ReplayManager *mgr = g_ReplayManager;
    if (mgr != NULL)
    {
        mgr->replayInputs++;
        mgr->replayInputs->frameNum = mgr->frameNum;
        mgr->replayInputs->inputKey = 0;
        mgr->replayInputs++;
        mgr->replayInputs->frameNum = 9999999;
        mgr->replayInputs->inputKey = 0;
        mgr->replayInputStageBookmarks[STAGE_INDEX(g_GameManager.currentStage)] = mgr->replayInputs + 1;
    }
}

#pragma var_order(i, mgr, slowDown)
void SaveReplay(const char *replayPath, const char *replayName)
{
    ReplayManager *mgr;
    f32 slowDown;
    i32 i;

    if (g_ReplayManager != NULL)
    {
        mgr = g_ReplayManager;
        if (mgr->GetMode() == REPLAY_RECORDING)
        {
#pragma var_order(replayCopy, stageReplayPos, file, csumStagePos, checksum, checksumCursor, obfOffset, obfStagePos,    \
                  obfuscateCursor)
            if (replayPath != NULL)
            {
                FILE *file;
                u8 *checksumCursor;
                u8 *obfuscateCursor;
                i32 obfStagePos;
                u8 obfOffset;
                u32 checksum;
                i32 csumStagePos;
                u32 stageReplayPos;
                ReplayData replayCopy = *mgr->replayData;
                StopRecordingReplay();
                stageReplayPos = sizeof(ReplayData);
                for (i = 0; i < STAGE_COUNT; i++)
                {
                    if (mgr->replayData->stageReplayData[i] != NULL)
                    {
                        replayCopy.stageReplayData[i] = (ReplayStageData *)stageReplayPos;
                        stageReplayPos += REPLAY_STAGE_DATA_SIZE(mgr, i);
                    }
                }
                DebugPrint("%s write ...\n", replayPath);
                replayCopy.score = g_GameManager.guiScore;
                slowDown = (g_Supervisor.effectiveTotalFrameTime / g_Supervisor.targetTotalFrameTime - 0.5f) * 2.0f;
                if (slowDown < 0.0f)
                {
                    slowDown = 0.0f;
                }
                else if (slowDown >= 1.0f)
                {
                    slowDown = 1.0f;
                }
                replayCopy.slowdownRate = (1.0f - slowDown) * 100.0f;
                replayCopy.slowdownRate2 = replayCopy.slowdownRate + 1.12f;
                replayCopy.slowdownRate3 = replayCopy.slowdownRate + 2.34f;
                mgr->replayData->stageReplayData[STAGE_INDEX(g_GameManager.currentStage)]->score = g_GameManager.score;
                strcpy(replayCopy.name, replayName);
                _strdate(replayCopy.date);
                replayCopy.key = g_Rng.GetRandomU16InRange(128) + 64;
                replayCopy.rngValue3 = g_Rng.GetRandomU16InRange(256);
                replayCopy.rngValue1 = g_Rng.GetRandomU16InRange(256);
                replayCopy.rngValue2 = g_Rng.GetRandomU16InRange(256);

                // Calculate the checksum.
                checksumCursor = (u8 *)&replayCopy.key;
                checksum = 0x3f000318;
                for (i = 0; i < sizeof(ReplayData) - offsetof(ReplayData, key); i++, checksumCursor++)
                {
                    checksum += *checksumCursor;
                }
                for (i = 0; i < STAGE_COUNT; i++)
                {
                    if (mgr->replayData->stageReplayData[i] != NULL)
                    {
                        checksumCursor = (u8 *)mgr->replayData->stageReplayData[i];
                        for (csumStagePos = 0; csumStagePos < REPLAY_STAGE_DATA_SIZE(mgr, i);
                             csumStagePos++, checksumCursor++)
                        {
                            checksum += *checksumCursor;
                        }
                    }
                }
                replayCopy.checksum = checksum;

                // Obfuscate the data.
                obfuscateCursor = (u8 *)&replayCopy.rngValue3;
                obfOffset = replayCopy.key;
                for (i = 0; i < sizeof(ReplayData) - offsetof(ReplayData, rngValue3); i++, obfuscateCursor++)
                {
                    *obfuscateCursor += obfOffset;
                    obfOffset += 7;
                }
                for (i = 0; i < STAGE_COUNT; i++)
                {
                    if (mgr->replayData->stageReplayData[i] != NULL)
                    {
                        obfuscateCursor = (u8 *)mgr->replayData->stageReplayData[i];
                        for (obfStagePos = 0; obfStagePos < REPLAY_STAGE_DATA_SIZE(mgr, i);
                             obfStagePos++, obfuscateCursor++)
                        {
                            *obfuscateCursor += obfOffset;
                            obfOffset += 7;
                        }
                    }
                }

                // Write the data to the replay file.
                file = fopen(replayPath, "wb");
                fwrite(&replayCopy, sizeof(ReplayData), 1, file);
                for (i = 0; i < STAGE_COUNT; i++)
                {
                    if (mgr->replayData->stageReplayData[i] != NULL)
                    {
                        fwrite(mgr->replayData->stageReplayData[i], 1, REPLAY_STAGE_DATA_SIZE(mgr, i), file);
                    }
                }
                fclose(file);
            }
            for (i = 0; i < STAGE_COUNT; i++)
            {
                if (g_ReplayManager->replayData->stageReplayData[i] != NULL)
                {
                    DebugPrint("Replay Size %d\n", REPLAY_STAGE_DATA_SIZE(mgr, i));
                    ZUN_FREE(g_ReplayManager->replayData->stageReplayData[i]);
                }
            }
        }
        g_FuncChain.Cut(g_ReplayManager->calcChain);
    }
}
} // namespace th06
