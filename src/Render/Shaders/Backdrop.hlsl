Texture2D oImage : register(t0);
SamplerState oLinear : register(s0);

cbuffer Backdrop : register(b0)
{
    float4 vBounds;
    float2 vStep;
    float fCenter;
    float fPadding;
    float4 arrWeights[2];
};

float4 Downsample(float4 vPosition : SV_POSITION, float2 vUv : TEXCOORD0) : SV_TARGET
{
    float2 vInside = clamp(vUv, vBounds.xy, vBounds.zw);

    return float4(oImage.SampleLevel(oLinear, vInside, 0).rgb, 1);
}

float4 Gaussian(float4 vPosition : SV_POSITION, float2 vUv : TEXCOORD0) : SV_TARGET
{
    float3 vColor = fCenter * oImage.SampleLevel(oLinear, vUv, 0).rgb;

    [unroll]
    for (int iTap = 0; iTap < 8; ++iTap)
    {
        float2 vOffset = (iTap + 1) * vStep;
        float3 vLeft = oImage.SampleLevel(oLinear, vUv - vOffset, 0).rgb;
        float3 vRight = oImage.SampleLevel(oLinear, vUv + vOffset, 0).rgb;

        vColor += (vLeft + vRight) * arrWeights[iTap / 4][iTap % 4];
    }

    return float4(vColor, 1);
}
