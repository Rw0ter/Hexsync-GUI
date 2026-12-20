Texture2D source : register(t0);
SamplerState filtering : register(s0);

struct Quad
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

Quad VS(uint uVertexId : SV_VertexID)
{
    Quad oVertex;

    oVertex.uv = float2((uVertexId << 1) & 2, uVertexId & 2);
    oVertex.position = float4(oVertex.uv * float2(2, -2) + float2(-1, 1), 0, 1);

    return oVertex;
}

float4 Blur(float2 vUv, float2 vTexelStep)
{
    float fWeightedAlpha = 0;
    float fTotalWeight = 0;

    [unroll]
    for (int iTap = -10; iTap <= 10; iTap++)
    {
        float fWeight = exp(-.042 * iTap * iTap);

        fWeightedAlpha += fWeight * source.SampleLevel(filtering, vUv + iTap * vTexelStep, 0).a;
        fTotalWeight += fWeight;
    }

    return float4(1, 1, 1, fWeightedAlpha / fTotalWeight);
}

float4 Horizontal(Quad oInput) : SV_TARGET
{
    return Blur(oInput.uv, float2(1.0 / 480, 0));
}

float4 Vertical(Quad oInput) : SV_TARGET
{
    return Blur(oInput.uv, float2(0, 1.0 / 320));
}
