#pragma once

// The menu uses a 1000-unit working canvas. Its native 800-unit layout
// occupies 1000 screen pixels when the Menu Scale selector reads 125%.
class CMenuMetrics
{
  public:
    static constexpr float fCanvasScale = 1.25f;
    static constexpr float fBody = 18.f * fCanvasScale;
    static constexpr float fLabel = 17.706f * fCanvasScale;
    static constexpr float fHeading = 19.068f * fCanvasScale;
    static constexpr float fCaption = 13.620f * fCanvasScale;
    static constexpr float fNumeric = 14.982f * fCanvasScale;
    static constexpr float fBubble = 16.344f * fCanvasScale;
    static constexpr float fCompactRow = 31.706f * fCanvasScale;
    static constexpr float fMainRadius = 16.f * fCanvasScale;
    static constexpr float fRail = 170.f * fCanvasScale;
    static constexpr float fPageOffset = 10.f * fCanvasScale;
};
