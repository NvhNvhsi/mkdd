#ifndef LANBACKGROUND_H
#define LANBACKGROUND_H

#include <JSystem/J2D/J2DScreen.h>
#include <JSystem/JKernel/JKRArchive.h>

class LANBackground {
public:
    void setup(JKRArchive *); // 0x80212c04
    void calc();              // 0x80212ce4
    void entry();             // 0x80212d8c
    void unentry();           // 0x80212d9c

    void resetFrame()
    {
        mFrame = 0;
        mFrameMax = 0;
    }

    void draw(const J2DGrafContext *graf)
    {
        mScreen.draw(0.0f, 0.0f, graf);
    }

private:
    J2DScreen mScreen;       // 0x000
    void *mAnmTransform;     // 0x118
    void *mAnmTextureSRT;    // 0x11c
    void *mAnmColor;         // 0x120
    s16 mFrame;              // 0x124
    s16 mFrameMax;           // 0x126
}; // Size: 0x128

#endif // LANBACKGROUND_H
