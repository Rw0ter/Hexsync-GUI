#pragma once

#include <algorithm>
#include <cstddef>

// Reference clip, seconds from frame 0. Only the top-right corner was recorded.
class CEntrance
{
  public:
    static constexpr float fStart = 1.05661f; // Last empty frame. Sample(Start + elapsed) skips the lead-in.
    static constexpr float fComplete = 10.33413f;
    static constexpr float fEnd = 10.93565f;

    // The recording does not show the menu. Its first rise is a separate local
    // transition, independent of the user's normal show/hide action.
    static constexpr float fRevealDuration = .20f;
    static constexpr float fSettled = fEnd + fRevealDuration;

    static float Advance(float fSeconds, float fDeltaSeconds, bool bSkip)
    {
        if (bSkip)
            return fSettled;

        return std::clamp(fSeconds + (fDeltaSeconds > 0 ? fDeltaSeconds : 0.f), 0.f, fSettled);
    }

    struct SMenuFrame
    {
        float fOffsetY, fOpacity;
    };

    static SMenuFrame Reveal(float fSeconds)
    {
        const float fProgress = std::clamp((fSeconds - fEnd) / (fSettled - fEnd), 0.f, 1.f);
        const float fRemaining = 1.f - fProgress;

        return {10.f * fRemaining * fRemaining * fRemaining, fProgress * fProgress * (3.f - 2.f * fProgress)};
    }

    struct SFrame
    {
        int iStep;        // 0 before the toast, then 4, 5, 6, 8, 9, 10.
        float fScale;     // Content scale. The independently rounded outer bounds are below.
        float fOffsetX;   // Add after scaling, in recording pixels.
        float fOpacity;   // Only the toast and its glow fade.
        float fGlowAngle; // Fitted direction in radians, clockwise from right.

        bool Compact() const
        {
            return fScale < 1;
        }

        float Width() const
        {
            return Compact() ? 310.f : 388.f;
        }

        float Height() const
        {
            return Compact() ? 65.f : 81.f;
        }

        float Left(float fViewportWidth) const
        {
            return fViewportWidth - (Compact() ? 318.f : 398.f) + fOffsetX;
        }

        float Top() const
        {
            return Compact() ? 12.f : 14.f;
        }
    };

  private:
    struct SKey
    {
        float fTime, fPrimary, fSecondary = 0;
    };

    template <std::size_t nSamples> static SKey Interpolate(const SKey (&arrKeys)[nSamples], float fTime, bool bSmooth = false)
    {
        if (fTime <= arrKeys[0].fTime)
            return arrKeys[0];

        for (std::size_t nIndex = 1; nIndex < nSamples; ++nIndex)
        {
            const auto &oLeft = arrKeys[nIndex - 1], &oRight = arrKeys[nIndex];

            if (fTime > oRight.fTime)
                continue;

            if (fTime == oRight.fTime)
                return oRight;

            const float fDuration = oRight.fTime - oLeft.fTime;
            const float fProgress = (fTime - oLeft.fTime) / fDuration;

            auto fnMix = [&](float SKey::*pField)
            {
                const float fStartValue = oLeft.*pField, fEndValue = oRight.*pField;

                if (!bSmooth || fStartValue == fEndValue)
                    return fStartValue + fProgress * (fEndValue - fStartValue);

                // Shape-preserving Hermite interpolation. Tangents vanish at
                // plateaus and at rest, while every measured sample stays exact.
                auto fnSlope = [&](std::size_t nPoint)
                {
                    return (arrKeys[nPoint].*pField - arrKeys[nPoint - 1].*pField) /
                           (arrKeys[nPoint].fTime - arrKeys[nPoint - 1].fTime);
                };

                auto fnTangent = [](float fPreviousSlope, float fNextSlope)
                {
                    return fPreviousSlope * fNextSlope > 0 ? 2.f * fPreviousSlope * fNextSlope / (fPreviousSlope + fNextSlope)
                                                           : 0.f;
                };

                const float fSlope = fnSlope(nIndex);
                const float fLeftSlope = nIndex == 1 ? fSlope : fnTangent(fnSlope(nIndex - 1), fSlope);
                const float fRightSlope = nIndex + 1 == nSamples ? 0.f : fnTangent(fSlope, fnSlope(nIndex + 1));
                const float fRemaining = 1.f - fProgress;
                const float fInterpolated =
                    fStartValue + (fEndValue - fStartValue) * (fProgress * fProgress * (3.f - 2.f * fProgress)) +
                    fDuration * fProgress * fRemaining * (fRemaining * fLeftSlope - fProgress * fRightSlope);

                return fStartValue < fEndValue ? std::clamp(fInterpolated, fStartValue, fEndValue)
                                               : std::clamp(fInterpolated, fEndValue, fStartValue);
            };

            return {fTime, fnMix(&SKey::fPrimary), fnMix(&SKey::fSecondary)};
        }

        return arrKeys[nSamples - 1];
    }

  public:
    static SFrame Sample(float fSeconds)
    {
        // Time, offset, contrast. The first invisible position is extrapolated to the right edge.
        static constexpr SKey arrSlide[] = {
            {fStart, 318, 0},
            {1.07326f, 176, .3502f},
            {1.08991f, 84, .6799f},
            {1.10676f, 59, .769f},
            {1.12345f, 28, .8788f},
            {1.14010f, 16, .9384f},
            {1.15676f, 8, .967f},
            {1.17344f, 2, .9922f},
            {1.19036f, 0, 1}
        };

        // Use the recorded contrast of the toast alone, leaving the scene untouched.
        static constexpr SKey arrFade[] = {
            {10.31748f, 1},
            {fComplete, .957f},
            {10.35094f, .957f},
            {10.36759f, .914f},
            {10.38427f, .893f},
            {10.40094f, .886f},
            {10.41794f, .841f},
            {10.43485f, .809f},
            {10.45183f, .807f},
            {10.46849f, .777f},
            {10.48533f, .736f},
            {10.50230f, .703f},
            {10.51895f, .651f},
            {10.53560f, .649f},
            {10.55225f, .626f},
            {10.56890f, .586f},
            {10.58555f, .539f},
            {10.60230f, .511f},
            {10.61895f, .455f},
            {10.63579f, .455f},
            {10.65244f, .437f},
            {10.66925f, .437f},
            {10.68590f, .401f},
            {10.70255f, .351f},
            {10.71920f, .325f},
            {10.73585f, .298f},
            {10.75250f, .255f},
            {10.76915f, .255f},
            {10.78580f, .231f},
            {10.80245f, .114f},
            {10.81910f, .114f},
            {10.83575f, .078f},
            // Keep the last three low-contrast samples monotone across both video decoders.
            {10.85240f, .02016f},
            {10.86905f, .02016f},
            {10.88570f, .02016f},
            {10.90235f, .013f},
            {10.91900f, 0},
            {fEnd, 0}
        };

        // Fit from the blue-minus-red signal on the left and top edges, including the visible holds.
        static constexpr SKey arrGlow[] = {
            {fStart, 0},
            {3.86462f, 11.43f},
            {3.88127f, 11.79f},
            {4.44962f, 13.69f},
            {4.83376f, 15.26f},
            {5.00088f, 16.32f},
            {5.21950f, 16.32f},
            {5.87123f, 19.16f},
            {6.52335f, 21.47f},
            {6.77412f, 22.95f},
            {7.27456f, 24.98f},
            {7.72513f, 24.98f},
            {8.49596f, 27.65f},
            {8.81368f, 29.53f},
            {9.08148f, 30.52f},
            {10.00011f, 30.52f},
            {10.01677f, 30.67f}
        };

        int iStep = 0;

        if (fSeconds >= fComplete)
            iStep = 10;
        else if (fSeconds >= 7.25757f)
            iStep = 9;
        else if (fSeconds >= 5.20201f)
            iStep = 8;
        else if (fSeconds >= 3.88127f)
            iStep = 6;
        else if (fSeconds >= 3.73070f)
            iStep = 5;
        else if (fSeconds > fStart)
            iStep = 4;

        const auto oIn = Interpolate(arrSlide, fSeconds, true);
        const auto oOut = Interpolate(arrFade, fSeconds, true);

        return {
            iStep,
            iStep < 6 ? .8f : 1.f,
            oIn.fPrimary,
            oIn.fSecondary * oOut.fPrimary,
            Interpolate(arrGlow, fSeconds).fPrimary
        };
    }
};
