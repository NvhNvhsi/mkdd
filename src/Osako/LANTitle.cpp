#include "Osako/LANTitle.h"

#include "JSystem/J2D/J2DAnmLoader.h"
#include "JSystem/JKernel/JKRFileLoader.h"

static inline u64 makeSelectPaneTag(int index)
{
    return (u64)(s64)index + 0x534831;
}

static inline u64 makeTitlePaneTag(int index)
{
    return (u64)(s64)index + 0x54746c4d31;
}

LANTitle::Item::Item(int index, J2DScreen *screen, void *bck, void *brk)
{
    J2DPane *pane;

    mStateAnmTransform = J2DAnmLoaderDataBase::load(bck);
    mLoopAnmTransform = J2DAnmLoaderDataBase::load(bck);
    mAnmTevReg = J2DAnmLoaderDataBase::load(brk);
    ((J2DAnmBase *)mAnmTevReg)->searchUpdateMaterialID(screen);

    mStateFrame = 0;
    mTevRegFrame = 0;
    mLoopFrame = 0;

    mPane = screen->search(makeSelectPaneTag(index));
    mPane->setAnimation((J2DAnmTransform *)mLoopAnmTransform);
    mPane->mIsVisible = false;

    pane = screen->search(makeTitlePaneTag(index));
    pane->setAnimation((J2DAnmTransform *)mStateAnmTransform);
    pane->setAnimation((J2DAnmTevRegKey *)mAnmTevReg);
}

LANTitle::LANTitle(JKRArchive *archive)
{
    void *bck;
    void *brk;
    Item *item;
    Item *newItem;
    int itemOffset;
    u32 itemIndex;

    mScreen.setPriority("LANTitle.blo", 0x20000, archive);
    bck = JKRGetNameResource("LANTitle.bck", archive);
    brk = JKRGetNameResource("LANTitle.brk", archive);

    mAnmTevReg = J2DAnmLoaderDataBase::load(brk);
    mScreen.setAnimation((J2DAnmTevRegKey *)mAnmTevReg);

    mAnmFrame = 0;
    mSelectIndex = 0;
    itemOffset = 0;
    itemIndex = 0;
    do {
        newItem = new Item(itemIndex, &mScreen, bck, brk);
        *(Item **)((u8 *)mItems + itemOffset) = newItem;
        itemIndex++;
        itemOffset += 4;
    } while (itemIndex < 3);

    item = mItems[0];
    item->mState = 1;
    item->mLoopFrame = 0;
    item->mPane->mIsVisible = true;
    item->mTevRegFrame = 1;
}

void LANTitle::Item::calc()
{
    int state;

    *(f32 *)((u8 *)mStateAnmTransform + 8) = mStateFrame;
    *(f32 *)((u8 *)mAnmTevReg + 8) = mTevRegFrame;
    *(f32 *)((u8 *)mLoopAnmTransform + 8) = mLoopFrame;

    state = mState;
    if (state != 2) {
        if (state < 2) {
            if (state >= 1) {
                goto state_in;
            }
            goto state_done;
        }
        if (state >= 4) {
            goto state_done;
        }
        goto state_out;
    }
    goto state_done;

state_in:
    if (++mStateFrame >= 4) {
        mStateFrame = 4;
        mState = 2;
    }
    goto state_done;

state_out:
    if (--mStateFrame < 1) {
        mStateFrame = 0;
        mState = 0;
    }

state_done:
    if (++mLoopFrame >= 90) {
        mLoopFrame = 0;
    }
}
