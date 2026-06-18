#ifndef NETGAMEMGR_H
#define NETGAMEMGR_H

#include "types.h"
#include "dolphin/vi.h"
#include "JSystem/JKernel/JKRHeap.h"
#include "Osako/PadMgr.h"

struct NetPkt;
struct NetPadPkt;
struct SOInAddr;
struct SSDPSearchInfo;

class NetGameMgr
{
public:
    enum NetActionType
    {
    };

    struct NetPkt
    {
    };

    static void create(JKRHeap *);
    NetGameMgr();
    void constructFifo();
    void initPadConv();
    void start();
    void end(bool);
    void doStart();
    void startSearch();
    void doLink();
    void finishLink();
    void recvLink();
    void recvSync();
    void distributePadData(NetPadPkt &);
    void appendPadData(unsigned char, NetPadPkt *);
    void recv();
    void recvTask(void *);
    void sendTask(void *);
    void framework();
    void syncwork();
    static void retraceCallback(u32);
    void callbackNotify(const char *, const SOInAddr *);
    void callbackSearch(const char *, const SOInAddr *, const SSDPSearchInfo *);
    void appendGCInfo(const SOInAddr *);
    void removeGCInfo(const SOInAddr *);
    void getKartPad(unsigned char, KartPadData *);
    void getPadData(unsigned char, KartPadData *);
    void adjustFrame();
    void progressReadData();
    void fetchPadData();
    void sleep();
    void awake();
    void handleError();
    void initLogBuffer();
    void logNet(NetActionType, NetPkt &);

    static NetGameMgr *mspNetGameMgr;

    static NetGameMgr *ptr() { return mspNetGameMgr; }

    void setState(int state) { mState = state; }
    int getState() { return mState; }
    int getNetworkNum() { return mNetworkNum; }

    u8 getNetworkCubes() { return mNetworkCubes; }
    u8 getRandomSeed() { return mRandomSeed; }
    u16 getSecretKartFlags() { return mSecretKartFlags; }
    u16 getLANFlags() { return mLANFlags; }

    // Compatibility with upstream LANSelectMode
    u16 get12ec() { return mLANFlags; }
    u8 get12ee() { return m12EE; }
    void set12ee(int val) { m12EE = val; }

    // Fabricated
    u8 getPadConvNum(u8 idx)
    {
        int temp = mPadConvData[idx];
        return (temp / 4);
    }

    u8 getPadConvPort(u8 idx)
    {
        int temp = mPadConvData[idx];
        return (temp % 4);
    }

private:
    u8 _0[0x96c];
    int mState;                // 96C
    u8 _970[0xC58 - 0x970];
    u8 mNetworkNum;            // C58
    u8 _C59[0x12e8 - 0xC59];
    u8 mNetworkCubes;          // 12e8
    u8 mRandomSeed;            // 12e9
    u16 mSecretKartFlags;      // 12ea
    u16 mLANFlags;             // 12ec
    u8 m12EE;                  // 12ee
    u8 _12EF[0x12f4 - 0x12EF];
    u8 mPadConvData[16];
    u8 _1304[0x1308 - 0x1304];

}; // size: 0x1308

#endif // NETGAMEMGR_H