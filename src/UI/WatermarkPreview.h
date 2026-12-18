#pragma once

// Offline samples. The address belongs to the documentation-only TEST-NET-1 block.
namespace WatermarkPreview
{
enum Scene { Local, Lobby, Server, All };
inline Scene demo = Local;

struct Network
{
    bool connected = false, deliveryIssues = false, interrupted = false;
    int delay = 0, deviation = 0, received = 0, lead = 0;
    int incoming = 0, outgoing = 0;
    bool loss = false, late = false, jitter = false, remote = false;
    int speed = 0;

    int Visible(int mask) const
    {
        if (!connected) return mask & ~0xffe00; // All 11 network entries are absent in the lobby.
        if (!delay) mask &= ~(1 << 9);
        if (!deliveryIssues) mask &= ~(1 << 10);
        if (!deviation) mask &= ~(1 << 11);
        if (!interrupted) mask &= ~(1 << 12);
        if (!loss) mask &= ~(1 << 13);
        if (!late) mask &= ~(1 << 14);
        if (!jitter) mask &= ~(1 << 15);
        return mask;
    }
};

inline Network Read(float time)
{
    const auto second = static_cast<unsigned>(time);
    switch (demo)
    {
    case Lobby: return {};
    case Local:
        return {true, false, false, 0, second % 30 < 27 ? 0 : (second % 30 == 28 ? 5 : 1), -5, 16, 11, 25};
    case Server:
    {
        // Short, independent warnings can be visible even at a rounded reading of 0.0%.
        const auto phase = second % 20;
        return {true, phase < 4, false, 40, 0, 1, 68, 27, 17, false, phase < 2 || phase >= 18, false, true, 5};
    }
    case All: return {true, true, true, 86, 5, -5, 16, 11, 25, true, true, true};
    }
    return {};
}
} // namespace WatermarkPreview
