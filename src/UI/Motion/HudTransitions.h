#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

// All times are in seconds on the caller's clock. Sampling never advances a track.
// A direction change keeps the phase reached at the exact event time. The
// first sample can either adopt the stored state or start at a chosen end.
class CHudLinear
{
    double dStart = 0;
    float fPhase = 0, fDuration = 0;
    bool bShowing = false, bInitialized = false;

  public:
    CHudLinear() = default;

    explicit CHudLinear(bool bActive) : bShowing(bActive), bInitialized(true)
    {
    }

    float Sample(double dNow) const
    {
        if (fDuration <= 0)
            return bShowing ? 1.f : 0.f;

        const float fStep = std::max(0.f, float(dNow - dStart)) / fDuration;

        return std::clamp(fPhase + (bShowing ? fStep : -fStep), 0.f, 1.f);
    }

    float Update(bool bActive, double dNow, float fSeconds)
    {
        if (!bInitialized || bActive != bShowing || fDuration != fSeconds)
        {
            fPhase = bInitialized ? Sample(dNow) : float(bActive);
            dStart = dNow;
            fDuration = fSeconds;
            bShowing = bActive;
            bInitialized = true;
        }

        return Sample(dNow);
    }
};

enum class EHudEasing
{
    QuadraticOut,
    CubicOut
};

// Keep even color channels in floating point until the final sample is packed.
template <std::size_t nChannels, EHudEasing eCurve = EHudEasing::QuadraticOut> class CHudTrack
{
    using Values = std::array<float, nChannels>;
    Values arrFrom{}, arrTo{};
    double dStart = 0;
    float fDuration = 0;
    bool bReady = false;

  public:
    Values Sample(double dNow) const
    {
        if (fDuration <= 0)
            return arrTo;

        const float fProgress = std::clamp(float(dNow - dStart) / fDuration, 0.f, 1.f);
        const float fFactor = eCurve == EHudEasing::CubicOut ? 1.f - (1.f - fProgress) * (1.f - fProgress) * (1.f - fProgress)
                                                             : fProgress * (2.f - fProgress);
        Values arrResult;

        for (std::size_t nIndex = 0; nIndex < nChannels; ++nIndex)
            arrResult[nIndex] = std::lerp(arrFrom[nIndex], arrTo[nIndex], fFactor);

        return arrResult;
    }

    Values Update(Values arrTarget, double dNow, float fSeconds)
    {
        if (!bReady || fSeconds <= 0 || arrTarget != arrTo)
        {
            arrFrom = bReady ? Sample(dNow) : arrTarget;
            arrTo = arrTarget;
            dStart = dNow;
            fDuration = bReady ? fSeconds : 0;
            bReady = true;
        }

        return Sample(dNow);
    }
};

// HUD titles and indicators use the same 200 ms fade. Reversals sample
// the current opacity before changing direction, even between frames.
class CHudCubicFade
{
    CHudTrack<1, EHudEasing::CubicOut> oTrack;

  public:
    CHudCubicFade()
    {
        oTrack.Update({0.f}, 0, 0);
    }

    float Update(bool bPresent, double dNow, bool bImmediate = false)
    {
        return oTrack.Update({bPresent ? 1.f : 0.f}, dNow, bImmediate ? 0.f : .2f)[0];
    }
};

class CHudScalar
{
    CHudTrack<1> oTrack;

  public:
    float Sample(double dNow) const
    {
        return oTrack.Sample(dNow)[0];
    }

    float Update(float fTarget, double dNow, float fSeconds = .15f)
    {
        return oTrack.Update({fTarget}, dNow, fSeconds)[0];
    }

    void Reset()
    {
        *this = {};
    }
};

class CHudColorTrack
{
    CHudTrack<4> oTrack;

    static std::uint32_t Pack(std::array<float, 4> arrChannels)
    {
        std::uint32_t uPacked = 0;

        for (unsigned uIndex = 0; uIndex < 4; ++uIndex)
            uPacked |= std::uint32_t(arrChannels[uIndex] + .5f) << (8 * uIndex);

        return uPacked;
    }

  public:
    std::uint32_t Sample(double dNow) const
    {
        return Pack(oTrack.Sample(dNow));
    }

    std::uint32_t Update(std::uint32_t uTarget, double dNow, float fSeconds = .15f)
    {
        std::array<float, 4> arrChannels;

        for (unsigned uIndex = 0; uIndex < 4; ++uIndex)
            arrChannels[uIndex] = float((uTarget >> (8 * uIndex)) & 255);

        return Pack(oTrack.Update(arrChannels, dNow, fSeconds));
    }

    void Reset()
    {
        *this = {};
    }
};
