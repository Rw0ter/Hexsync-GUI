Texture2D oBackdrop : register(t0);
SamplerState oLinear : register(s0);

cbuffer PanelStyle : register(b0)
{
    float4 vBox;    // Center and half size in framebuffer pixels
    float4 vFill;
    float4 vShadow;
    float4 vEdge;
    float4 vShape;  // Radius, outer reach, stroke width, backdrop strength
    float4 vEffect; // Layer, shadow offset and padding
};

float DistanceToBox(float2 vPoint)
{
    float2 vDelta = abs(vPoint) - vBox.zw + vShape.x;

    return length(max(vDelta, 0)) + min(max(vDelta.x, vDelta.y), 0) - vShape.x;
}

void Over(inout float4 vResult, float4 vColor, float fCoverage)
{
    float fAlpha = saturate(vColor.a * fCoverage);

    vResult = lerp(vResult, float4(vColor.rgb, 1), fAlpha);
}

// Window outlines interpolate a smoothstep sampled at half-pixel intervals.
// HUD plates use the actual pixel footprint of the curved edge instead.
float WindowEdge(float fDistance)
{
    float fPhase = saturate(.5 * fDistance + .5) * 4;
    float fIndex = floor(fPhase);

    return lerp(smoothstep(0, 4, fIndex), smoothstep(0, 4, fIndex + 1), fPhase - fIndex);
}

float4 Panel(float4 vPosition : SV_POSITION, float4 vTint : COLOR0, float2 vUv : TEXCOORD0) : SV_TARGET
{
    float2 vPoint = vPosition.xy - vBox.xy;
    float fDistance = DistanceToBox(vPoint);
    float fWidth = max(fwidth(fDistance), .001);
    float fOutside = vEffect.x == 0 ? WindowEdge(fDistance) : smoothstep(-fWidth, fWidth, fDistance);
    float fReach = max(vShape.y, .001);
    float fShadow = 1 - smoothstep(-fReach, fReach, fDistance);
    float fInside = (1 - fOutside) * vTint.a;
    float4 vResult = 0;

    if (vEffect.x == 2)
    {
        float fGradient = saturate(1 - 1.25 * abs(vPoint.y) / vBox.w);
        float fLine = fGradient * vFill.a * vTint.a;
        float fHalo = .75 * fLine * vFill.a * vTint.a * fShadow;

        return float4(vFill.rgb, lerp(fLine * (1 - fOutside), fHalo, fOutside));
    }

    if (vShape.w > 0 && fInside > 0)
        Over(vResult, float4(oBackdrop.SampleLevel(oLinear, vUv, 0).rgb, 1), fInside * vShape.w);

    if (vEffect.x == 3)
    {
        float fOffset = DistanceToBox(vPoint - vEffect.yz);
        float fGlow = 1 - smoothstep(-fReach, fReach, fOffset);
        float fRim = smoothstep(-max(vShape.z, .001), 0, fDistance);

        Over(vResult, vShadow, fOutside * fGlow * vTint.a);
        float3 vColor = lerp(vFill.rgb, vEdge.rgb, .35 * vTint.a * fRim);

        Over(vResult, float4(vColor, vFill.a), fInside);
    }
    else
    {
        float fShade = fOutside * fShadow * vTint.a;

        if (vEffect.x == 1)
            Over(vResult, vShadow, fShade);

        Over(vResult, vFill, fInside);

        if (vEffect.x == 0)
            Over(vResult, vShadow, fShade);

        if (vShape.z > 0)
        {
            float fOutline = WindowEdge(fDistance + vShape.z) - fOutside;

            Over(vResult, vEdge, fOutline * vTint.a);
        }
    }

    // Compose locally with premultiplied colors, then feed straight alpha
    // to ImGui's blend state so translucent layers only see the scene once.
    return float4(vResult.rgb / max(vResult.a, .00001), vResult.a);
}
