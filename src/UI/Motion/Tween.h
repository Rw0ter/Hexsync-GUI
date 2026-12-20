#pragma once

#include <algorithm>
#include <cmath>

// Share a single sample between the label, background and icon even when
// they are painted in different passes of the same frame.
class CTween
{
    float fFrom, fTo, fShown;
    float fElapsed = 0;
    int iFrame = -1;

  public:
    explicit CTween(float fInitial = 0) : fFrom(fInitial), fTo(fInitial), fShown(fInitial)
    {
    }

    static float EaseOut(float fProgress)
    {
        const float fLeft = 1.f - std::clamp(fProgress, 0.f, 1.f);

        return 1.f - fLeft * fLeft * fLeft;
    }

    float Value() const
    {
        return fShown;
    }

    int Frame() const
    {
        return iFrame;
    }

    float Update(float fTarget, int iCurrentFrame, float fDelta, float fDuration = .2f)
    {
        if (fTarget != fTo)
        {
            fFrom = fShown;
            fTo = fTarget;
            fElapsed = 0;
        }

        if (iFrame != iCurrentFrame)
        {
            iFrame = iCurrentFrame;
            fElapsed += std::max(0.f, fDelta);
        }

        return fShown = fDuration <= 0 || fElapsed >= fDuration ? fTo : std::lerp(fFrom, fTo, EaseOut(fElapsed / fDuration));
    }
};
