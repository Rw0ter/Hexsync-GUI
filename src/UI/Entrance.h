#pragma once
#include <cstddef>

// Reference clip, seconds from frame 0. Only the top-right corner was recorded.
namespace Entrance
{
inline constexpr float Start = 1.05661f; // Last empty frame. Sample(Start + elapsed) skips the lead-in.
inline constexpr float Complete = 10.33413f;
inline constexpr float End = 10.93565f;

struct Frame
{
    int step;          // 0 before the toast, then 4, 5, 6, 8, 9, 10.
    float scale;       // Content scale. The independently rounded outer bounds are below.
    float offsetX;     // Add after scaling, in recording pixels.
    float opacity;     // Only the toast and its glow fade.
    float glowAngle;   // Fitted direction in radians, clockwise from right.

    float Width() const { return scale < 1 ? 310.f : 388.f; }
    float Height() const { return scale < 1 ? 65.f : 81.f; }
    float Left(float viewportWidth) const { return viewportWidth - (scale < 1 ? 318.f : 398.f) + offsetX; }
    float Top() const { return scale < 1 ? 12.f : 14.f; }
};

namespace Detail
{
struct Key
{
    float time, a, b = 0;
};

template <std::size_t N> inline Key Interpolate(const Key (&keys)[N], float time)
{
    if (time <= keys[0].time) return keys[0];
    for (std::size_t i = 1; i < N; ++i)
    {
        const auto &left = keys[i - 1], &right = keys[i];
        if (time > right.time) continue;
        const float t = (time - left.time) / (right.time - left.time);
        auto mix = [t](float x, float y) { return x + t * (y - x); };
        return {time, mix(left.a, right.a), mix(left.b, right.b)};
    }
    return keys[N - 1];
}
} // namespace Detail

inline Frame Sample(float seconds)
{
    // Time, offset, contrast. The first invisible position is extrapolated to the right edge.
    static constexpr Detail::Key slide[] = {
        {Start, 318, 0},       {1.07326f, 176, .3502f}, {1.08991f, 84, .6799f},
        {1.10676f, 59, .769f}, {1.12345f, 28, .8788f}, {1.14010f, 16, .9384f},
        {1.15676f, 8, .967f},  {1.17344f, 2, .9922f},  {1.19036f, 0, 1}};

    // Use the recorded contrast of the toast alone, leaving the scene untouched.
    static constexpr Detail::Key fade[] = {
        {10.31748f, 1}, {Complete, .957f}, {10.35094f, .957f}, {10.36759f, .914f}, {10.38427f, .893f},
        {10.40094f, .886f}, {10.41794f, .841f}, {10.43485f, .809f}, {10.45183f, .807f}, {10.46849f, .777f},
        {10.48533f, .736f}, {10.50230f, .703f}, {10.51895f, .651f}, {10.53560f, .649f}, {10.55225f, .626f},
        {10.56890f, .586f}, {10.58555f, .539f}, {10.60230f, .511f}, {10.61895f, .455f}, {10.63579f, .455f},
        {10.65244f, .437f}, {10.66925f, .437f}, {10.68590f, .401f}, {10.70255f, .351f}, {10.71920f, .325f},
        {10.73585f, .298f}, {10.75250f, .255f}, {10.76915f, .255f}, {10.78580f, .231f}, {10.80245f, .114f},
        {10.81910f, .114f}, {10.83575f, .078f},
        // Keep the last three low-contrast samples monotone across both video decoders.
        {10.85240f, .02016f}, {10.86905f, .02016f}, {10.88570f, .02016f},
        {10.90235f, .013f}, {10.91900f, 0}, {End, 0}};

    // Fit from the blue-minus-red signal on the left and top edges, including the visible holds.
    static constexpr Detail::Key glow[] = {
        {Start, 0},          {3.86462f, 11.43f}, {3.88127f, 11.79f}, {4.44962f, 13.69f},
        {4.83376f, 15.26f},  {5.00088f, 16.32f}, {5.21950f, 16.32f}, {5.87123f, 19.16f},
        {6.52335f, 21.47f},  {6.77412f, 22.95f}, {7.27456f, 24.98f}, {7.72513f, 24.98f},
        {8.49596f, 27.65f},  {8.81368f, 29.53f}, {9.08148f, 30.52f}, {10.00011f, 30.52f},
        {10.01677f, 30.67f}};

    int step = 0;
    if (seconds >= Complete) step = 10;
    else if (seconds >= 7.25757f) step = 9;
    else if (seconds >= 5.20201f) step = 8;
    else if (seconds >= 3.88127f) step = 6;
    else if (seconds >= 3.73070f) step = 5;
    else if (seconds > Start) step = 4;
    const auto in = Detail::Interpolate(slide, seconds);
    const auto out = Detail::Interpolate(fade, seconds);
    return {step, step < 6 ? .8f : 1.f, in.a, in.b * out.a, Detail::Interpolate(glow, seconds).a};
}

// Optional reversible linear transition. The recording contains no Insert key timing.
// The caller chooses the full travel time (0 = immediate) independently of the startup replay.
inline float Visibility(float current, bool hidden, float deltaSeconds, float durationSeconds)
{
    if (durationSeconds <= 0) return hidden ? 0.f : 1.f;
    const float delta = deltaSeconds > 0 ? deltaSeconds / durationSeconds : 0;
    const float next = current + (hidden ? -delta : delta);
    return next <= 0 ? 0.f : next >= 1 ? 1.f : next;
}
} // namespace Entrance
