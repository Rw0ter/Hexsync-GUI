#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

// All times are in seconds on the caller's clock. Sampling never advances a track.
namespace Hud
{
struct Style
{
    float enter = .18f, exit = .14f;
    float scale = .92f, x = -12, y = 0;
};

struct Pose
{
    float alpha, scale, x, y;
};

class Transition
{
    Style style{};
    double start = 0;
    float phase = 0;
    bool showing = false;

    float Phase(double now) const
    {
        const float duration = showing ? style.enter : style.exit;
        if (duration <= 0) return showing ? 1.f : 0.f;
        const float elapsed = std::max(0.f, float(now - start));
        const float step = elapsed / duration;
        return std::clamp(phase + (showing ? step : -step), 0.f, 1.f);
    }

  public:
    Pose Sample(double now) const
    {
        const float t = Phase(now);
        const float a = t * t * (3.f - 2.f * t);
        return {a, std::lerp(style.scale, 1.f, a), (1.f - a) * style.x, (1.f - a) * style.y};
    }

    Pose Update(bool present, double now, Style next = {})
    {
        // Reverse from the exact phase at the event time, even between rendered frames.
        if (present != showing || next.enter != style.enter || next.exit != style.exit)
        {
            phase = Phase(now);
            start = now;
            showing = present;
        }
        style = next;
        return Sample(now);
    }

    bool Finished(double now) const { return !showing && Phase(now) == 0; }
    void Reset() { *this = {}; }
};

namespace Detail
{
// Keep even color channels in floating point until the final sample is packed.
template <std::size_t N> class Track
{
    using Values = std::array<float, N>;
    Values from{}, to{};
    double start = 0;
    float duration = 0;
    bool ready = false;

  public:
    Values Sample(double now) const
    {
        if (duration <= 0) return to;
        const float t = std::clamp(float(now - start) / duration, 0.f, 1.f);
        const float k = t * (2.f - t);
        Values result;
        for (std::size_t i = 0; i < N; ++i)
            result[i] = std::lerp(from[i], to[i], k);
        return result;
    }

    Values Update(Values target, double now, float seconds)
    {
        if (!ready || seconds <= 0 || target != to)
        {
            from = ready ? Sample(now) : target;
            to = target;
            start = now;
            duration = ready ? seconds : 0;
            ready = true;
        }
        return Sample(now);
    }
};
} // namespace Detail

class Scalar
{
    Detail::Track<1> track;

  public:
    float Sample(double now) const { return track.Sample(now)[0]; }
    float Update(float target, double now, float seconds = .15f) { return track.Update({target}, now, seconds)[0]; }
    void Reset() { *this = {}; }
};

class ColorTrack
{
    Detail::Track<4> track;

    static std::uint32_t Pack(std::array<float, 4> channels)
    {
        std::uint32_t packed = 0;
        for (unsigned i = 0; i < 4; ++i)
            packed |= std::uint32_t(channels[i] + .5f) << (8 * i);
        return packed;
    }

  public:
    std::uint32_t Sample(double now) const { return Pack(track.Sample(now)); }
    std::uint32_t Update(std::uint32_t target, double now, float seconds = .15f)
    {
        std::array<float, 4> channels;
        for (unsigned i = 0; i < 4; ++i)
            channels[i] = float((target >> (8 * i)) & 255);
        return Pack(track.Update(channels, now, seconds));
    }
    void Reset() { *this = {}; }
};
} // namespace Hud
