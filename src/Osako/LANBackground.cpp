#include "Osako/LANBackground.h"

#include "JSystem/J2D/J2DAnmLoader.h"
#include "JSystem/JKernel/JKRFileLoader.h"

void LANBackground::setup(JKRArchive *archive)
{
    void *bck;
    void *btk;
    void *bpk;

    mScreen.setPriority("Back1.blo", 0x20000, archive);

    bck = JKRGetNameResource("Back1.bck", archive);
    btk = JKRGetNameResource("Back1.btk", archive);
    bpk = JKRGetNameResource("Back1.bpk", archive);

    mAnmTransform = J2DAnmLoaderDataBase::load(bck);
    mAnmTextureSRT = J2DAnmLoaderDataBase::load(btk);
    mAnmColor = J2DAnmLoaderDataBase::load(bpk);

    mScreen.setAnimation((J2DAnmTransform *)mAnmTransform);
    mScreen.setAnimation((J2DAnmTextureSRTKey *)mAnmTextureSRT);
    mScreen.setAnimation((J2DAnmColor *)mAnmColor);
}

void LANBackground::calc()
{
    *(f32 *)((u8 *)mAnmTransform + 8) = mFrame;
    *(f32 *)((u8 *)mAnmTextureSRT + 8) = mFrameMax;

    if (++mFrame >= 97) {
        mFrame = 0;
    }

    if (++mFrameMax >= 360) {
        mFrameMax = 0;
    }

    mScreen.animation();
}

void LANBackground::entry()
{
    *(f32 *)((u8 *)mAnmColor + 8) = 1.0f;
}

void LANBackground::unentry()
{
    *(f32 *)((u8 *)mAnmColor + 8) = 0.0f;
}
