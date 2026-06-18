#include "Osako/LANEntry.h"

#include "Inagaki/GameAudioMain.h"
#include "JSystem/J2D/J2DAnmLoader.h"
#include "JSystem/J2D/J2DPicture.h"
#include "JSystem/JKernel/JKRFileLoader.h"
#include "JSystem/JUtility/JUTAssert.h"
#include "JSystem/JUtility/JUTFader.h"
#include "Kaneshige/RaceInfo.h"
#include "Osako/LANPlayInfo.h"
#include "Osako/NetGameMgr.h"
#include "Osako/PadMgr.h"
#include "Osako/kartPad.h"
#include "Osako/system.h"

// LANEntry/LANPlayInfo shared state recovered from .sdata/.data.
extern bool sLANTagVisible;
extern u8 sLANRaceLevel;
extern u8 sLANBattleMode;
extern u8 sKartCount[8];
extern u8 sLANShuffledKartEntries[32];
extern u16 sKartDisplayNo[8];
extern KartGamePad *gpaKartPad2P[];

static inline void setAnmFrame(void *anm, s16 frame)
{
    *(f32 *)((u8 *)anm + 8) = frame;
}

static inline void changePaneTexture(J2DPane *pane, ResTIMG *texture)
{
    ((J2DPicture *)pane)->changeTexture(texture, 0);
}

LANEntry::LANEntry(JKRArchive *archive, JKRArchive *backgroundArchive)
{
    char path[64];
    void *bck;
    void *bpk;
    void *brk;
    LANBackground &background = mBackground;
    u64 tag;
    int i;

    background.resetFrame();
    mMainAnmState = 0;
    mCountAnmState = 0;
    mCtAnmState = 0;

    background.setup(backgroundArchive);

    for (i = 0; i < 10; i++) {
        snprintf(path, 0x40, "timg/MFNumber%d.bti", i);
        mNumberTextures[i] = (ResTIMG *)archive->getResource(path);
    }

    mScreen.setPriority("LANEntry.blo", 0x20000, archive);

    bck = JKRGetNameResource("LANEntry.bck", archive);
    bpk = JKRGetNameResource("LANEntry.bpk", archive);
    brk = JKRGetNameResource("LANEntry.brk", archive);

    mCountAnm = (J2DAnmTransform *)J2DAnmLoaderDataBase::load(bck);
    mNPressAnm = (J2DAnmTransform *)J2DAnmLoaderDataBase::load(bck);
    mMPressAnm = (J2DAnmTransform *)J2DAnmLoaderDataBase::load(bck);
    mScreenAnm = (J2DAnmTransform *)J2DAnmLoaderDataBase::load(bck);
    mECtAnm = (J2DAnmTransform *)J2DAnmLoaderDataBase::load(bck);
    mCt0Anm = (J2DAnmTransform *)J2DAnmLoaderDataBase::load(bck);
    mScreenBpk = (J2DAnmColor *)J2DAnmLoaderDataBase::load(bpk);
    mScreenBrk = (J2DAnmTevRegKey *)J2DAnmLoaderDataBase::load(brk);
    mCt0Brk = (J2DAnmTevRegKey *)J2DAnmLoaderDataBase::load(brk);

    mCt0Brk->searchUpdateMaterialID(&mScreen);
    mScreen.setAnimation(mScreenAnm);
    mScreen.setAnimation(mScreenBpk);
    mScreen.setAnimation(mScreenBrk);

    mScreen.search('NPress')->setAnimation(mNPressAnm);
    mScreen.search('MPress')->setAnimation(mMPressAnm);

    mMTagPane = mScreen.search('NMTag');
    mMTagPane->mIsVisible = false;

    mScreen.search('NCount')->setAnimation(mCountAnm);

    mNum11Pane = mScreen.search('Num11');
    tag = 'Num21';
    for (i = 0; i < 2; i++) {
        (&mNum12Panes0)[i] = mScreen.search(tag + i);
    }

    mCar1Pane = mScreen.search('MCar1');
    mCNumPane = mScreen.search('ECNum');
    mNECPane = mScreen.search('NEC');

    mScreen.search('NECt')->setAnimation(mMPressAnm);
    mScreen.search('NECtL')->setAnimation(mECtAnm);
    mScreen.search('NECtR')->setAnimation(mECtAnm);

    mCtL0Pane = mScreen.search('ECtL0');
    mCtL0Pane->setAnimation(mCt0Anm);
    mCtL0Pane->setAnimation(mCt0Brk);

    mCtR0Pane = mScreen.search('ECtR0');
    mCtR0Pane->setAnimation(mCt0Anm);
    mCtR0Pane->setAnimation(mCt0Brk);
}

void LANEntry::start()
{
    int index;
    u8 *lanInfo;
    JFWDisplay *display;
    int count;

    mMaxKartCount = gLANPlayInfo.getDisplayNum();
    lanInfo = (u8 *)&gLANPlayInfo;
    index = 0;
    mTagMode = lanInfo[6] != 0;
    mTotalKartCount = 0;
    _013 = 0;
    mEntryMask = 0;
    mEntryCount = 0;
    mPlayerCount = NetGameMgr::ptr()->getNetworkCubes();
    mLocalPlayerNo = NetGameMgr::ptr()->getNetworkNum();
    mMaxTotalKartCount = mPlayerCount * mMaxKartCount;
    mState = 0;
    mCountAnmState = 0;
    mScreenBrkFrame = 0;
    mScreenAnmFrame = 0x59;
    mNPressAnmFrame = 0x59;
    mMPressAnmFrame = 0;
    mCountAnmFrame = 0x59;
    mECtAnmFrame = 0;
    mCt0AnmFrame = 0x32;
    mCt0BrkFrame = 0;

    for (count = 0; count < 8; count++) {
        if ((int)index < (int)(u32)mPlayerCount) {
            mKartCount[index] = *(lanInfo + (index & 0xff) + 0x3c);
        }
        else {
            mKartCount[index] = 0;
        }
        index++;
    }

    if (mTagMode != 0) {
        mMTagPane->mIsVisible = true;
    }
    else {
        mMTagPane->mIsVisible = false;
    }

    if (mMaxKartCount > 1) {
        mNECPane->mIsVisible = true;
    }
    else {
        mNECPane->mIsVisible = false;
    }

    GetGameAudioMain()->startSequenceBgm(0x1000001);

    display = *(JFWDisplay **)((u8 *)System::mspDisplay + 0x4);
    if (display != nullptr) {
        ((JUTFader *)display)->startFadeIn(0xf);
    }

    changePaneTexture(mCar1Pane, mNumberTextures[0]);
    changePaneTexture(mCNumPane, mNumberTextures[(s8)mKartCount[mLocalPlayerNo]]);
}

int LANEntry::calc()
{
    LANEntry *self;
    int state;
    int result;

    self = this;
    result = 0;
    state = self->mState;

    if (state == 1) {
        goto state_wait;
    }
    if (state >= 1) {
        goto state_ge_one;
    }
    if (state >= 0) {
        goto state_zero;
    }
    goto done;

state_ge_one:
    if (state >= 3) {
        goto done;
    }
    goto state_receipt;

state_wait:
    self->waitEntry();
    goto done;

state_zero:
    if (*(int *)((u8 *)System::mspDisplay + 0x4) != 0) {
        if (*(int *)(*(int *)((u8 *)System::mspDisplay + 0x4) + 4) == JUTFader::Status_In) {
            self->mState = 1;
        }
    }
    goto done;

state_receipt:
    if (*(int *)(*(int *)((u8 *)System::mspDisplay + 0x4) + 4) != JUTFader::Status_Out) {
        goto done;
    }
    if (self->mCanceled != 0) {
        result = 2;
        goto done;
    }

    self->setRaceInfo();

    if (self->mMaxKartCount == 4 &&
        (self->mTotalKartCount >= 7 || (self->mTotalKartCount == 6 && self->mKartCount[0] != 3))) {
        NetGameMgr::ptr()->set12ee(1);
    }
    else {
        NetGameMgr::ptr()->set12ee(0);
    }

    result = 1;

done:
    self->calcAnm();
    return result;
}


void LANEntry::calcAnm()
{
    int state;
    JFWDisplay *display;
    s16 frame;

    mBackground.calc();

    setAnmFrame(mCountAnm, mCountAnmFrame);
    setAnmFrame(mNPressAnm, mNPressAnmFrame);
    setAnmFrame(mMPressAnm, mMPressAnmFrame);
    setAnmFrame(mScreenAnm, mScreenAnmFrame);
    setAnmFrame(mECtAnm, mECtAnmFrame);
    setAnmFrame(mCt0Anm, mCt0AnmFrame);
    setAnmFrame(mScreenBpk, mCountAnmFrame);
    setAnmFrame(mScreenBrk, mScreenBrkFrame);
    setAnmFrame(mCt0Brk, mCt0BrkFrame);

    state = mMainAnmState;
    if (state == 2) {
        goto main_state_2;
    }
    if (state >= 2) {
        goto main_ge_2;
    }
    if (state == 0) {
        goto main_state_0;
    }
    if (state >= 0) {
        goto main_state_1;
    }
    goto main_done;

main_ge_2:
    if (state >= 4) {
        goto main_done;
    }

    frame = mScreenAnmFrame - 1;
    mScreenAnmFrame = frame;
    if (frame < 0x59) {
        mMainAnmState = 0;
        mScreenAnmFrame = 0x59;
    }

    frame = mMPressAnmFrame - 1;
    mMPressAnmFrame = frame;
    if (frame < 0x59) {
        mMPressAnmFrame = 0x59;
    }
    goto main_done;

main_state_1:
    frame = mScreenAnmFrame + 1;
    mScreenAnmFrame = frame;
    if (frame >= 0x68) {
        mMainAnmState = 2;
        mScreenAnmFrame = 0x67;
    }

    if (mMPressAnmFrame < 0x5e) {
        mMPressAnmFrame++;
    }
    goto main_done;

main_state_0:
    frame = mMPressAnmFrame + 1;
    mMPressAnmFrame = frame;
    if (frame >= 0x28) {
        mMPressAnmFrame = 0;
    }
    goto main_done;

main_state_2:
    if (mMPressAnmFrame < 0x5e) {
        mMPressAnmFrame++;
    }

main_done:
    state = mCountAnmState;
    if (state == 2) {
        frame = mCountAnmFrame + 1;
        mCountAnmFrame = frame;
        if (frame > 0xb3) {
            state = mCountDown - 1;
            mCountDown = state;

            if (state < 1) {
                mState = 2;

                display = *(JFWDisplay **)((u8 *)System::mspDisplay + 0x4);
                if (display != nullptr) {
                    ((JUTFader *)display)->startFadeOut(0xf);
                }

                GetGameAudioMain()->fadeOutAll(0xf);

                mCanceled = 0;
                mCountDown = 0;
            }

            state = mCountDown;
            if (state < 10) {
                changePaneTexture(mNum11Pane, mNumberTextures[state]);
                mNum11Pane->mIsVisible = true;
                mNum12Panes0->mIsVisible = false;
                mNum12Panes1->mIsVisible = false;
            }
            else {
                changePaneTexture(mNum12Panes0, mNumberTextures[state % 10]);
                changePaneTexture(mNum12Panes1, mNumberTextures[state / 10]);
                mNum11Pane->mIsVisible = false;
                mNum12Panes0->mIsVisible = true;
                mNum12Panes1->mIsVisible = true;
            }

            mCountAnmFrame = 0x78;
        }

        if (mCountRestartWait > 0) {
            mCountRestartWait--;
        }
    }
    else if (state < 2) {
        if (state > 0) {
            frame = mNPressAnmFrame + 1;
            mNPressAnmFrame = frame;
            if (frame > 0x69) {
                mNPressAnmFrame = 0x6a;
            }

            frame = mCountAnmFrame + 1;
            mCountAnmFrame = frame;
            if (frame > 0x77) {
                mCountAnmFrame = 0x78;
            }

            if (mNPressAnmFrame == 0x6a && mCountAnmFrame > 0x77) {
                mCountAnmState = 2;
            }
        }
    }
    else if (state < 4) {
        frame = mNPressAnmFrame - 1;
        mNPressAnmFrame = frame;
        if (frame < 0x5a) {
            mNPressAnmFrame = 0x59;
        }

        frame = mCountAnmFrame - 1;
        mCountAnmFrame = frame;
        if (frame < 0x5a) {
            mCountAnmFrame = 0x59;
        }
        else if (mCountAnmFrame > 0x77) {
            mCountAnmFrame = 0x77;
        }

        if (mNPressAnmFrame == 0x59 && mCountAnmFrame == 0x59) {
            mCountAnmState = 0;
        }
    }

    if (mCtAnmState == 1) {
        frame = mCt0AnmFrame + 1;
        mCt0AnmFrame = frame;
        if (frame > 0x3c) {
            mCtAnmState = 0;
            mCt0AnmFrame = 0x32;
        }

        if (mCt0AnmFrame == 0x37) {
            changePaneTexture(mCNumPane, mNumberTextures[(s8)mKartCount[mLocalPlayerNo]]);
        }
    }

    if (mCt0BrkFrame > 0) {
        frame = mCt0BrkFrame + 1;
        mCt0BrkFrame = frame;
        if (frame > 0x13) {
            mCt0BrkFrame = 0;
        }
    }

    frame = mScreenBrkFrame + 1;
    mScreenBrkFrame = frame;
    if (frame > 0x77) {
        mScreenBrkFrame = 0;
    }

    mScreen.animation();
}

void LANEntry::waitEntry()
{
    bool entryAdded;
    bool entryCanceled;
    bool cancelPressed;
    u32 buttons;
    int padOffset;
    int playerNo;

    cancelPressed = false;
    entryCanceled = false;
    entryAdded = false;
    playerNo = 0;
    padOffset = 0;
    goto loop_check;

loop_body:
    u32 playerBit = 1 << playerNo;
    if (((u32)mEntryMask & playerBit) != 0) {
            buttons = (*(KartGamePad **)((u8 *)gpaKartPad + padOffset))->mButtons.mTrigger;
            if ((buttons & KartGamePad::A) != 0) {
                if (mCountAnmState == 2 && mCountRestartWait == 0) {
                    mCountAnmFrame = 0xb3;
                    mCountRestartWait = 0x14;
                }
            }
            else if ((buttons & KartGamePad::B) != 0) {
                mEntryMask = mEntryMask & ~playerBit;
                if (playerNo == mLocalPlayerNo) {
                    unentry();
                    mBackground.unentry();
                    GetGameAudioMain()->startSystemSe(0x20004);
                }
                mEntryCount--;
                mTotalKartCount -= (s8)mKartCount[playerNo];
                changePaneTexture(mCar1Pane, mNumberTextures[mTotalKartCount]);
                entryCanceled = true;
            }
    }
    else {
        buttons = (*(KartGamePad **)((u8 *)gpaKartPad + padOffset))->mButtons.mRepeat;
        if ((buttons & KartGamePad::MAINSTICK_LEFT) != 0) {
                if ((s8)mKartCount[playerNo] > 1) {
                    mKartCount[playerNo]--;
                    if (playerNo == mLocalPlayerNo) {
                        GetGameAudioMain()->startSystemSe(0x2000c);
                        mCtAnmState = 1;
                        mCt0BrkFrame = 1;
                        mCt0AnmFrame = 0x32;
                        mCtL0Pane->setAnimation(mCt0Anm);
                        mCtL0Pane->setAnimation(mCt0Brk);
                        mCtR0Pane->setAnimation((J2DAnmTransform *)0);
                        mCtR0Pane->setAnimation((J2DAnmTevRegKey *)0);
                    }
                }
        }
        else if ((buttons & KartGamePad::MAINSTICK_RIGHT) != 0) {
                if ((s8)mKartCount[playerNo] < mMaxKartCount) {
                    mKartCount[playerNo]++;
                    if (playerNo == mLocalPlayerNo) {
                        GetGameAudioMain()->startSystemSe(0x2000c);
                        mCtAnmState = 1;
                        mCt0BrkFrame = 1;
                        mCt0AnmFrame = 0x32;
                        mCtL0Pane->setAnimation((J2DAnmTransform *)0);
                        mCtL0Pane->setAnimation((J2DAnmTevRegKey *)0);
                        mCtR0Pane->setAnimation(mCt0Anm);
                        mCtR0Pane->setAnimation(mCt0Brk);
                    }
                }
        }

        buttons = (*(KartGamePad **)((u8 *)gpaKartPad + padOffset))->mButtons.mTrigger;
        if ((buttons & KartGamePad::A) == 0) {
            if ((buttons & KartGamePad::B) != 0) {
                cancelPressed = true;
            }
        }
        else {
            mEntryMask = mEntryMask | playerBit;
            if (playerNo == mLocalPlayerNo) {
                entry();
                mBackground.entry();
                GetGameAudioMain()->startSystemSe(0x20002);
            }
            mEntryCount++;
            mTotalKartCount += (s8)mKartCount[playerNo];
            changePaneTexture(mCar1Pane, mNumberTextures[mTotalKartCount]);
            entryAdded = true;
        }
    }

    playerNo++;
    padOffset += 4;

loop_check:
    if (playerNo < (int)(u32)mPlayerCount) {
        goto loop_body;
    }

    playerNo = mEntryCount;
    if (playerNo == mPlayerCount) {
        endReceipt();
        mCanceled = 0;
    }
    else if ((int)playerNo < 2 || !entryAdded) {
        if ((int)playerNo < 2 && entryCanceled) {
            stopTimer();
        }

        if (mEntryCount == 0 && cancelPressed) {
            mCanceled = 1;
            GetGameAudioMain()->startSystemSe(0x20004);
            endReceipt();
        }
    }
    else {
        mCountDown = 0xf;
        mCountRestartWait = 0;
        if (mCountDown < 10) {
            changePaneTexture(mNum11Pane, mNumberTextures[mCountDown]);
            mNum11Pane->mIsVisible = true;
            mNum12Panes0->mIsVisible = false;
            mNum12Panes1->mIsVisible = false;
        }
        else {
            changePaneTexture(mNum12Panes0, mNumberTextures[mCountDown % 10]);
            changePaneTexture(mNum12Panes1, mNumberTextures[mCountDown / 10]);
            mNum11Pane->mIsVisible = false;
            mNum12Panes0->mIsVisible = true;
            mNum12Panes1->mIsVisible = true;
        }
        startTimer();
    }
}

void LANEntry::endReceipt()
{
    JFWDisplay *display;

    mState = 2;

    display = *(JFWDisplay **)((u8 *)System::mspDisplay + 0x4);

    if (display != nullptr) {
        ((JUTFader *)display)->startFadeOut(0xf);
    }

    GetGameAudioMain()->fadeOutAll(0xf);
}

void LANEntry::entry()
{
    mMainAnmState = 1;
    mMPressAnmFrame = 0x59;
}

void LANEntry::unentry()
{
    mMainAnmState = 3;
}

void LANEntry::startTimer()
{
    mCountAnmState = 1;
}

void LANEntry::stopTimer()
{
    mCountAnmState = 3;
}

void LANEntry::setRaceInfo()
{
    u32 backChar;
    u32 frontChar;
    ERaceMode raceMode;
    u8 kartId;
    ERaceLevel raceLevel;
    u8 *lanInfo;
    int lanMode;
    int localKartCount;
    u32 consoleNo;
    u32 playerKartNo;
    int targetKartNo;
    int netKartInfoOffset;
    int kartNo;
    int tagKartOffset;
    int kartOffset;
    int consoleSlotBase;
    u8 displayNo;
    int netGameMgr;

    netGameMgr = (int)NetGameMgr::mspNetGameMgr;
    lanInfo = (u8 *)&gLANPlayInfo;
    kartId = 0;
    localKartCount = (s8)mKartCount[mLocalPlayerNo];
    lanMode = lanInfo[0];
    raceMode = (ERaceMode)2;

    if (lanMode == 1) {
        raceMode = (ERaceMode)4;
        raceLevel = (ERaceLevel)kartId;
    }
    else {
        raceLevel = (ERaceLevel)lanInfo[1];
        if (lanMode != 0 && lanMode < 3) {
            raceLevel = (ERaceLevel)kartId;
            raceMode = (ERaceMode)7;
        }
    }

    gRaceInfo.setRace(raceMode, mTotalKartCount, mTotalKartCount, mMaxKartCount, localKartCount);
    gRaceInfo.setRaceLevel(raceLevel);

    gRaceInfo.mRandomSeed = NetGameMgr::ptr()->getRandomSeed();
    kartNo = 0;
    netKartInfoOffset = 0;
    targetKartNo = 0;
    gRaceInfo.mLapNumLAN = lanInfo[5];
    gRaceInfo.mIsLanMode = true;

    gLANPlayInfo.shuffleKart(mTotalKartCount);

    consoleSlotBase = 0;
    for (consoleNo = 0; (int)consoleNo < (int)(u32)mPlayerCount; consoleNo++) {
        if (((u32)mEntryMask & (1 << consoleNo)) != 0) {
            displayNo = mKartCount[consoleNo];
        #line 79 "LANPlayInfo.h"
            JUT_MINMAX_ASSERT(0, consoleNo, 8);
            lanInfo[(consoleNo & 0xff) + 0x3c] = displayNo;

            if (mTagMode != 0) {
                kartOffset = kartNo << 2;
                tagKartOffset = 0;

                for (playerKartNo = 0; (int)playerKartNo < (int)(s8)mKartCount[consoleNo]; playerKartNo++) {
                    kartId = lanInfo[kartOffset + 0x1c];
                    backChar = gLANPlayInfo.getBack(kartNo);
                    frontChar = gLANPlayInfo.getFront(kartNo);
                    gRaceInfo.setKart(kartNo, (EKartID)kartId, (ECharID)frontChar, gpaKartPad[netKartInfoOffset], (ECharID)backChar,
                                      gpaKartPad2P[netKartInfoOffset]);

                    if (consoleNo == mLocalPlayerNo) {
                        gRaceInfo.setConsoleTarget(playerKartNo, kartNo, false);
                    }

                    displayNo = lanInfo[kartOffset + 0x1f];
                    if (kartNo < 0 || kartNo >= 8) {
#line 95 "RaceInfo.h"
                        JUT_MINMAX_ASSERT(0, kartNo, 8);
                    }

                    sKartDisplayNo[kartNo] = displayNo;
                    *(u8 *)(netGameMgr + netKartInfoOffset + 0x12f4) = consoleSlotBase + tagKartOffset;
                    kartNo++;
                    kartOffset += 4;
                    *(u8 *)(netGameMgr + netKartInfoOffset + 0x12f5) = consoleSlotBase + tagKartOffset + 1;
                    tagKartOffset += 2;
                    netKartInfoOffset += 2;
                }

                if (consoleNo == mLocalPlayerNo) {
                    for (; (int)playerKartNo < mMaxKartCount; playerKartNo++) {
                        gRaceInfo.setConsoleTarget(playerKartNo, 0, true);
                        gRaceInfo.hideConsole(playerKartNo);
                    }
                }
            }
            else {
                kartOffset = kartNo << 2;

                for (playerKartNo = 0; (int)playerKartNo < (int)(s8)mKartCount[consoleNo]; playerKartNo++) {
                    kartId = lanInfo[kartOffset + 0x1c];
                    backChar = gLANPlayInfo.getBack(kartNo);
                    frontChar = gLANPlayInfo.getFront(kartNo);
                    gRaceInfo.setKart(kartNo, (EKartID)kartId, (ECharID)frontChar, gpaKartPad[netKartInfoOffset], (ECharID)backChar, nullptr);

                    if (consoleNo == mLocalPlayerNo) {
                        gRaceInfo.setConsoleTarget(playerKartNo, kartNo, false);
                    }

                    displayNo = lanInfo[kartOffset + 0x1f];
                    if (kartNo < 0 || kartNo >= 8) {
#line 95 "RaceInfo.h"
                        JUT_MINMAX_ASSERT(0, kartNo, 8);
                    }

                    sKartDisplayNo[kartNo] = displayNo;
                    kartNo++;
                    *(u8 *)(netGameMgr + netKartInfoOffset + 0x12f4) = playerKartNo + consoleSlotBase;
                    kartOffset += 4;
                    netKartInfoOffset++;
                }

                if (consoleNo == mLocalPlayerNo) {
                    for (; (int)playerKartNo < mMaxKartCount; playerKartNo++) {
                        gRaceInfo.setConsoleTarget(playerKartNo, 0, true);
                        gRaceInfo.hideConsole(playerKartNo);
                    }
                }
            }
        }
        else {
            if (consoleNo == mLocalPlayerNo) {
                for (playerKartNo = 0; (int)playerKartNo < mMaxKartCount; playerKartNo++) {
                    gRaceInfo.setConsoleTarget(playerKartNo, targetKartNo, true);
                }
            }

            targetKartNo++;
            if (mTotalKartCount <= targetKartNo) {
                targetKartNo = 0;
            }
        }

        consoleSlotBase += 4;
    }

    PadMgr::resetPort();
}

void LANEntry::draw(const J2DGrafContext *graf)
{
    mBackground.draw(graf);
    mScreen.draw(0.0f, 0.0f, graf);
}
