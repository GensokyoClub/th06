#pragma once
#include "Chain.hpp"
#include "ReplayData.hpp"
#include "ZunResult.hpp"

#include "decomp.hpp"

namespace th06
{
#define REPLAY_MAGIC "T6RP"

enum ReplayMode
{
    REPLAY_RECORDING = 0,
    REPLAY_PLAYBACK = 1,
};

ZunResult ReplayManager_RegisterChain(BOOL replayMode, const char *replayPath);

void StopRecordingReplay();
void SaveReplay(const char *replayPath, const char *replayName);
ZunResult ValidateReplayData(ReplayData *data, i32 fileSize);

// Recording reserves this many bytes; saved stages contain only the used input records.
#define STAGE_REPLAY_BUFFER_SIZE 0x69780

struct ReplayManager
{
    ReplayManager()
    {
    }

    i32 GetMode()
    {
        return this->replayMode;
    }

    i32 frameNum;
    ReplayData *replayData;
    i32 replayMode;
    const char *replayPath;
    unreferenced_fields(0x34);
    u16 unk44;
    alignment_padding(0x2);
    ReplayInputData *replayInputs;
    ReplayInputData *replayInputStageBookmarks[STAGE_COUNT];
    ChainElem *calcChain;
    ChainElem *drawChain;
    ChainElem *calcChainPlaybackSkipDialog;
};
ZUN_ASSERT_TYPE(ReplayManager, 0x74, 4);

#define REPLAY_STAGE_DATA_SIZE(mgr, stage)                                                                             \
    ((sptr)(mgr)->replayInputStageBookmarks[stage] - (sptr)(mgr)->replayData->stageReplayData[stage])

} // namespace th06
