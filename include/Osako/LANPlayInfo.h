#ifndef LANPLAYINFO_H
#define LANPLAYINFO_H

#include "JSystem/JMath/JMath.h"
#include "Osako/LANSelectMode.h"
#include "Osako/ResMgr.h"
#include "kartEnums.h"

class LANPlayInfo {
public:
    // Fabricated from shuffleKart/getFront/getBack. This is also read as a raw
    // byte table by LANEntry::setRaceInfo.
    struct KartEntry {
        u8 mKartID;      // 0x0
        u8 mFrontCharID; // 0x1
        u8 mBackCharID;  // 0x2
        u8 mDisplayNo;   // 0x3
    }; // Size: 0x4

    void init();                       // 0x80218580
    ECourseID getCrsID();              // 0x8021865c
    ResMgr::CourseOrder getCrsOrder(); // 0x80218904
    void resumeInfo(LANSelectMode *);  // 0x8021890c
    void saveInfo(LANSelectMode *);    // 0x802189a4
    u8 getRandomMap(int, u32);         // 0x80218a48
    void shuffleKart(int);             // 0x80218ab4
    u8 getMaskedRandom(int, u32);      // 0x80218be4
    EKartID getRideKart(u8);           // 0x80218d10
    ECharID getFront(int);             // 0x80218ec4
    ECharID getBack(int);              // 0x80218ee4
    int getDisplayNum();               // 0x80218f04
    // Inline/Unused
    LANPlayInfo();

private:
    u8 mMode;              // 0x00
    u8 mPower;             // 0x01
    u8 mCrsMode;           // 0x02
    u8 mCrsNo;             // 0x03
    u8 mCrsSubNo;          // 0x04
    u8 mLapNum;            // 0x05
    u8 mTagMode;           // 0x06
    u8 mDispIdx;           // 0x07
    u8 mCrsValueMode;      // 0x08
    u8 mCrsNoCounter;      // 0x09
    u8 _0a[0x0c - 0x0a];   //
    u32 mMapID;            // 0x0c
    u32 mBattleCrsMask;    // 0x10
    u32 mRaceCrsMask;      // 0x14
    JMath::TRandom_fast_ mRnd; // 0x18
    KartEntry mKartEntries[8]; // 0x1c
    u8 mKartEntryFlags[8];     // 0x3c
}; // Size: 0x44
extern LANPlayInfo gLANPlayInfo;

#endif // LANPLAYINFO_H
