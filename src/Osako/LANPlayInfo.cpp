#include "Osako/LANPlayInfo.h"

#include "JSystem/JUtility/JUTAssert.h"
#include "Kaneshige/KartInfo.h"
#include "Osako/NetGameMgr.h"
#include "Osako/SystemRecord.h"

LANPlayInfo gLANPlayInfo;

static const ECourseID caRaceCrsID[] = {
    LUIGI_CIRCUIT, PEACH_BEACH, BABY_PARK, DRY_DRY_DESERT,
    MUSHROOM_BRIDGE, MARIO_CIRCUIT, DAISY_CRUISER, WALUIGI_STADIUM,
    SHERBET_LAND, MUSHROOM_CITY, YOSHI_CIRCUIT, DK_MOUNTAIN,
    WARIO_COLOSSEUM, DINO_DINO_JUNGLE, BOWSER_CASTLE, RAINBOW_ROAD,
};

static const ECourseID caBattleCrsID[] = {
    (ECourseID)0x3a,
    (ECourseID)0x36,
    (ECourseID)0x35,
    (ECourseID)0x3b,
    (ECourseID)0x34,
    (ECourseID)0x38,
};

static const ECharID caCharID[] = {
    BABY_MARIO, BABY_LUIGI, PARATROOPA, KOOPATROOPA,
    PEACH, DAISY, MARIO, LUIGI,
    WARIO, WALUIGI, YOSHI, BIRDO,
    DONKEY_KONG, DIDDY_KONG, BOWSER, BOWSER_JR,
    TOAD, TOADETTE,
};

static inline u32 &selectItemValue(LANSelectMode *selectMode, u32 offset)
{
    return *(u32 *)(*(u8 **)((u8 *)selectMode + offset) + 0x18);
}

static inline u32 &selectCrsValueMode(LANSelectMode *selectMode)
{
    return *(u32 *)(*(u8 **)((u8 *)selectMode + 0x268) + 0x58);
}

static inline u32 &selectCrsSubNo(LANSelectMode *selectMode)
{
    return *(u32 *)(*(u8 **)((u8 *)selectMode + 0x268) + 0x5c);
}

LANPlayInfo::LANPlayInfo() : mRnd(0) {}

void LANPlayInfo::init()
{
    NetGameMgr* netGameMgr = NetGameMgr::mspNetGameMgr;
    u16 lanFlags;

    mMode = 0;
    mPower = 0;
    mCrsMode = 0;
    mCrsNo = 0;
    mCrsSubNo = 0;
    mLapNum = 0;
    mTagMode = 0;
    mDispIdx = 0;
    mCrsValueMode = 0;
    mCrsNoCounter = 0;
    mMapID = 0;

    mBattleCrsMask = 0;
    lanFlags = netGameMgr->getLANFlags();

    if ((lanFlags & 0x80) == 0) {
        mBattleCrsMask |= 0x10;
    }

    if ((lanFlags & 0x100) == 0) {
        mBattleCrsMask |= 0x20;
    }

    mRaceCrsMask = 0;

    if ((lanFlags & 8) == 0) {
        mRaceCrsMask |= 0x1000;
        mRaceCrsMask |= 0x2000;
        mRaceCrsMask |= 0x4000;
        mRaceCrsMask |= 0x8000;
    }

    for (int i = 0; i < 8; i++) {
        mKartEntryFlags[i] = 1;
    }

    mRnd.setSeed(netGameMgr->getRandomSeed());
}

ECourseID LANPlayInfo::getCrsID()
{
    u8 crsNo;

    switch (mMode) {
    case 0:
        switch (mCrsMode) {
        case 0:
            return caRaceCrsID[getRandomMap(0x10, mRaceCrsMask)];
        case 1:
            return caRaceCrsID[mCrsNo];
        case 2:
            if (0x10 <= mCrsNoCounter) {
                mCrsNoCounter = 0;
            }
            if ((NetGameMgr::ptr()->getLANFlags() & 8) == 0 && 0xc <= mCrsNoCounter) {
                mCrsNoCounter = 0;
            }
            crsNo = mCrsNoCounter++;
            return caRaceCrsID[crsNo];
        case 3:
            if (4 <= mCrsNoCounter) {
                mCrsNoCounter = 0;
            }
            crsNo = mCrsNoCounter++;
            return caRaceCrsID[crsNo];
        case 4:
            if (4 <= mCrsNoCounter) {
                mCrsNoCounter = 0;
            }
            return caRaceCrsID[mCrsNoCounter++ + 4];
        case 5:
            if (4 <= mCrsNoCounter) {
                mCrsNoCounter = 0;
            }
            return caRaceCrsID[mCrsNoCounter++ + 8];
        case 6:
            if (4 <= mCrsNoCounter) {
                mCrsNoCounter = 0;
            }
            return caRaceCrsID[mCrsNoCounter++ + 12];
        default:
            goto invalid;
        }

    case 1:
    case 2:
        switch (mCrsMode) {
        case 0:
            return caBattleCrsID[getRandomMap(6, mBattleCrsMask)];
        case 1:
            return caBattleCrsID[mCrsNo];
        case 2:
            if ((NetGameMgr::ptr()->getLANFlags() & 0x80) == 0) {
                crsNo = mCrsNoCounter;
                if (crsNo == 4) {
                    mCrsNoCounter = crsNo + 1;
                }
            }
            if ((NetGameMgr::ptr()->getLANFlags() & 0x100) == 0) {
                crsNo = mCrsNoCounter;
                if (crsNo == 5) {
                    mCrsNoCounter = crsNo + 1;
                }
            }
            if (6 <= mCrsNoCounter) {
                mCrsNoCounter = 0;
            }
            crsNo = mCrsNoCounter++;
            return caBattleCrsID[crsNo];
        default:
            goto invalid;
        }

    default:
        goto invalid;
    }

invalid:
    return CRS_ID_INV;
}
ResMgr::CourseOrder LANPlayInfo::getCrsOrder()
{
    return ResMgr::mcOrder_1;
}

void LANPlayInfo::resumeInfo(LANSelectMode *selectMode)
{
    selectItemValue(selectMode, 0x258) = mMode;
    selectItemValue(selectMode, 0x25c) = mPower;
    selectItemValue(selectMode, 0x260) = mLapNum;
    selectItemValue(selectMode, 0x264) = mCrsMode;
    selectItemValue(selectMode, 0x26c) = mTagMode;
    selectItemValue(selectMode, 0x270) = mDispIdx;
    ((LANSelectMode::SelectableItemSw *)*(u8 **)((u8 *)selectMode + 0x268))
        ->changeValueMode((LANSelectMode::SelectableItemSw::ValueMode)mCrsValueMode);
    selectItemValue(selectMode, 0x268) = mCrsNo;
    selectCrsSubNo(selectMode) = mCrsSubNo;
}

void LANPlayInfo::saveInfo(LANSelectMode *selectMode)
{
    mMode = selectItemValue(selectMode, 0x258);
    mPower = selectItemValue(selectMode, 0x25c);
    mLapNum = selectItemValue(selectMode, 0x260);
    mCrsMode = selectItemValue(selectMode, 0x264);
    mTagMode = selectItemValue(selectMode, 0x26c);
    mDispIdx = selectItemValue(selectMode, 0x270);
    mCrsValueMode = selectCrsValueMode(selectMode);
    mCrsNo = selectItemValue(selectMode, 0x268);
    mCrsSubNo = selectCrsSubNo(selectMode);
    mCrsNoCounter = 0;
    mMapID = 0xffff;
    for (int i = 0; i < 8; i++) {
        mKartEntryFlags[i] = 1;
    }
}

u8 LANPlayInfo::getRandomMap(int max, u32 map)
{
    u32 allMask = (1 << max) - 1;
    if ((mMapID & allMask) == allMask) {
        mMapID = map;
    }
    u8 ret = getMaskedRandom(max, mMapID);
    mMapID |= (1 << ret);
    return ret;
}

void LANPlayInfo::shuffleKart(int count)
{
    u8 random;
    u8 frontWeight;
    u8 backWeight;
    u32 charMask;
    u32 displayMask;
    int index;

    charMask = 0;
    displayMask = 0;

    if ((NetGameMgr::ptr()->getLANFlags() & 1) == 0) {
        charMask |= 0x30000;
    }

    index = 0;

    while (index < count) {
        random = getMaskedRandom(0x12, charMask);
        mKartEntries[index].mFrontCharID = random;
        charMask |= 1 << random;

        random = getMaskedRandom(0x12, charMask);
        mKartEntries[index].mBackCharID = random;
        charMask |= 1 << random;

        frontWeight = KartInfo::getDriverWeight(caCharID[mKartEntries[index].mFrontCharID]);
        backWeight = KartInfo::getDriverWeight(caCharID[mKartEntries[index].mBackCharID]);

        if (frontWeight < backWeight) {
            mKartEntries[index].mKartID = getRideKart(mKartEntries[index].mBackCharID);
        } else {
            mKartEntries[index].mKartID = getRideKart(mKartEntries[index].mFrontCharID);
        }

        random = getMaskedRandom(count, displayMask);
        mKartEntries[index].mDisplayNo = random;
        displayMask |= 1 << random;

        index++;
    }
}

u8 LANPlayInfo::getMaskedRandom(int max, u32 mask)
{
#line 324
   JUT_ASSERT(!(((mask) & (( 1 << max ) - 1) ) == (( 1 << max ) - 1)));

    u8 ret = 0;
    int n = max * mRnd.get_ufloat_1() + 1;

    for (int i = 0; i < n; i++) {
        do {
            if (++ret >= max) {
                ret = 0;
            }
        } while (mask & (1 << ret));
    }
    return ret;
}

EKartID LANPlayInfo::getRideKart(u8 charId)
{
    switch (charId) {
    case 1:
        if (SystemRecord::tstSecretKart(RATTLE_BUGGY, NetGameMgr::ptr()->getSecretKartFlags())) {
            return RATTLE_BUGGY;
        }
    case 0:
        return GOO_GOO_BUGGY;
    case 2:
        if (SystemRecord::tstSecretKart(PARA_WING, NetGameMgr::ptr()->getSecretKartFlags())) {
            return PARA_WING;
        }
    case 3:
        return KOOPA_DASHER;
    case 5:
        if (SystemRecord::tstSecretKart(BLOOM_COACH, NetGameMgr::ptr()->getSecretKartFlags())) {
            return BLOOM_COACH;
        }
    case 4:
        return HEART_COACH;
    case 9:
        if (SystemRecord::tstSecretKart(WALUIGI_RACER, NetGameMgr::ptr()->getSecretKartFlags())) {
            return WALUIGI_RACER;
        }
    case 7:
        if (SystemRecord::tstSecretKart(GREEN_FIRE, NetGameMgr::ptr()->getSecretKartFlags())) {
            return GREEN_FIRE;
        }
        return RED_FIRE;
    case 8:
        return WARIO_CAR;
    case 11:
        if (SystemRecord::tstSecretKart(TURBO_BIRDO, NetGameMgr::ptr()->getSecretKartFlags())) {
            return TURBO_BIRDO;
        }
    case 10:
        return TURBO_YOSHI;
    case 12:
        return DK_JUMBO;
    case 13:
        if (SystemRecord::tstSecretKart(BARREL_TRAIN, NetGameMgr::ptr()->getSecretKartFlags())) {
            return BARREL_TRAIN;
        }
        return GOO_GOO_BUGGY;
    case 14:
        return KOOPA_KING;
    case 15:
        if (SystemRecord::tstSecretKart(BULLET_BLASTER, NetGameMgr::ptr()->getSecretKartFlags())) {
            return BULLET_BLASTER;
        }
        return KOOPA_DASHER;
    case 17:
        if (SystemRecord::tstSecretKart(TOADETTE_KART, NetGameMgr::ptr()->getSecretKartFlags())) {
            return TOADETTE_KART;
        }
    case 16:
        return TOAD_KART;
    default:
        return RED_FIRE;
    }
}

ECharID LANPlayInfo::getFront(int index)
{
    return caCharID[mKartEntries[index].mFrontCharID];
}

ECharID LANPlayInfo::getBack(int index)
{
    return caCharID[mKartEntries[index].mBackCharID];
}

int LANPlayInfo::getDisplayNum()
{
    switch (mDispIdx) {
    case 0:
        return 1;
    case 1:
        return 2;
    case 2:
        return 4;
    default:
        return 0;
    }
}

#include "JSystem/JAudio/JASFakeMatch2.h"
