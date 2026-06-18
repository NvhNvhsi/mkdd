#ifndef LANENTRY_H
#define LANENTRY_H

#include <JSystem/J2D/J2DPane.h>
#include <JSystem/J2D/J2DScreen.h>
#include <JSystem/JKernel/JKRArchive.h>
#include <JSystem/ResTIMG.h>
#include "Osako/LANBackground.h"

class LANEntry {
public:
    LANEntry(JKRArchive *, JKRArchive *); // 0x80216cd0
    void waitEntry(); // 0x80217190
    void endReceipt(); // 0x80217660
    void setRaceInfo(); // 0x802176b4
    int calc(); // 0x80217bb0
    void calcAnm(); // 0x80217cb0
    void draw(const J2DGrafContext *); // 0x8021821c
    void start(); // 0x8021826c
    void entry(); // 0x8021843c
    void unentry(); // 0x80218450
    void startTimer(); // 0x8021845c
    void stopTimer(); // 0x80218468
    // Inline/Unused
    void changeNumberTexture(int);
    void receiptEntry(int);
    void cancelEntry(int);

private:
    int mState;            // 0x000
    int mMaxKartCount;     // 0x004
    int mTotalKartCount;   // 0x008
    int mEntryCount;       // 0x00c
    u8 mPlayerCount;       // 0x010
    u8 mLocalPlayerNo;     // 0x011
    u8 mMaxTotalKartCount; // 0x012
    u8 _013;               // 0x013
    u8 mEntryMask;         // 0x014
    u8 mKartCount[8];      // 0x015
    u8 mTagMode;           // 0x01d
    u8 mCanceled;          // 0x01e
    u8 _01f;               // 0x01f
    s16 mCountAnmFrame;    // 0x020
    u8 _022[2];            // 0x022
    int mCountDown;        // 0x024
    int mCountRestartWait; // 0x028
    int mMainAnmState;     // 0x02c
    int mCountAnmState;    // 0x030
    int mCtAnmState;       // 0x034
    u8 _038[0x3c - 0x38];
    J2DPane *mNum12Panes0; // 0x03c
    J2DPane *mNum12Panes1; // 0x040
    J2DPane *mNum11Pane;   // 0x044
    J2DPane *mCar1Pane;    // 0x048
    J2DPane *mCNumPane;    // 0x04c
    J2DPane *mMTagPane;    // 0x050
    J2DPane *mNECPane;     // 0x054
    J2DPane *mCtL0Pane;    // 0x058
    J2DPane *mCtR0Pane;    // 0x05c
    J2DScreen mScreen;     // 0x060
    J2DAnmTransform *mCountAnm;  // 0x178
    J2DAnmTransform *mNPressAnm; // 0x17c
    J2DAnmTransform *mMPressAnm; // 0x180
    J2DAnmTransform *mScreenAnm; // 0x184
    J2DAnmTransform *mECtAnm;    // 0x188
    J2DAnmTransform *mCt0Anm;    // 0x18c
    J2DAnmColor *mScreenBpk;     // 0x190
    J2DAnmTevRegKey *mScreenBrk; // 0x194
    J2DAnmTevRegKey *mCt0Brk;    // 0x198
    s16 mScreenBrkFrame;   // 0x19c
    s16 mScreenAnmFrame;   // 0x19e
    s16 mNPressAnmFrame;   // 0x1a0
    s16 mMPressAnmFrame;   // 0x1a2
    s16 mECtAnmFrame;      // 0x1a4
    s16 mCt0AnmFrame;      // 0x1a6
    s16 mCt0BrkFrame;      // 0x1a8
    u8 _1aa[0x1b0 - 0x1aa];
    LANBackground mBackground;    // 0x1b0
    ResTIMG *mNumberTextures[10]; // 0x2d8
}; // Size: 0x300
#endif // LANENTRY_H
