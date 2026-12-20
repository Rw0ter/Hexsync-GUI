#pragma once

// Custom drawings are outside Unicode so they can coexist with icon fonts.
class CSettingGlyph
{
  public:
    enum EId : int
    {
        Tree = 0x110000,
        ArrowToLine,
        DashedSquare,
        Reticle,
        Keycap,
        Downhill,
        Jump,
        Timer,
        Hundred,
        LocalPlayer,
        Glow,
        Scale,
        Brick,
        RightAngle,
        Brightness,
        LowBrightness,
        Distance,
        AboveLine,
        BelowLine,
        Raindrops,
        Snowflakes,
        SineWave,
        Smoke,
        Flame,
        Overlap,
        DashedCircle,
        Sparkles,
        Selection,
        Offset,
        Spread
    };
};
