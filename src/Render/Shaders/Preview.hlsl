cbuffer Material : register(b0)
{
    float4 turn, effect, tint, marks, extra, shape, detail, style;
    float4 colors[4], decals[5];
    float4 material, transform, bounds, maps, inputs, stage, region;
    float4 weave[15];
    float4 textile[13];
};

cbuffer Skeleton : register(b1)
{
    row_major float3x4 bones[128];
};

SamplerState smoothTex : register(s0);
Texture2D studio : register(t11);

float3 probe(float3 vDirection, float fMipLevel)
{
    float2 vUv = float2(.5 + atan2(vDirection.x, -vDirection.z) * .15915494, acos(clamp(-vDirection.y, -1, 1)) * .31830989);

    return studio.SampleLevel(smoothTex, vUv, fMipLevel).rgb;
}

float3 prefilter(float3 vDirection, float fRoughness)
{
    float fMipLevel = .45 + fRoughness * 5.75;
    float3 vTangent = normalize(cross(vDirection, abs(vDirection.y) < .99 ? float3(0, 1, 0) : float3(1, 0, 0)));
    float3 vBitangent = cross(vDirection, vTangent);
    float fSpread = fRoughness * fRoughness * .92;
    float3 vRadiance = probe(vDirection, fMipLevel) * .32;

    [unroll]
    for (int iSample = 0; iSample < 6; iSample++)
    {
        float fAngle = iSample * 1.0471975512;
        float3 vOffset = cos(fAngle) * vTangent + sin(fAngle) * vBitangent;

        vRadiance += probe(normalize(vDirection + vOffset * fSpread), fMipLevel) * (.68 / 6);
    }

    return vRadiance;
}

float3 shoulder(float3 vHdr)
{
    float3 vHighlights = max(0, vHdr - .67);

    return min(.67, vHdr) + .33 * vHighlights / (vHighlights + .33);
}

Texture2D<float> castMap : register(t27);
SamplerComparisonState compareDepth : register(s1);

float3 keyVector()
{
    return normalize(shape.z == 5 ? float3(-.09, -.94, -.34) : float3(-.22, -.86, -.56));
}

float3 lightSpace(float3 vPosition)
{
    float3 vLightDirection = keyVector();
    float3 vRight = normalize(cross(vLightDirection, float3(0, 1, 0)));
    float3 vUp = cross(vLightDirection, vRight);
    float fScale = shape.z == 5 ? .86 : 1.76;

    return float3(
        dot(vPosition, vRight) * fScale,
        dot(vPosition, vUp) * fScale,
        .5 - dot(vPosition, vLightDirection) * (shape.z == 5 ? .38 : .80));
}

float visibility(float3 vPosition, float3 vNormal)
{
    float3 vLightPosition = lightSpace(vPosition + vNormal * .00125);
    float2 vShadowUv = vLightPosition.xy * float2(.5, -.5) + .5;
    float fDepthBias = .00065 + .0011 * (1 - saturate(dot(vNormal, keyVector())));
    float2 vDepthGradient = 0;
    float fTexelStep = .00125;

    if (shape.z == 5)
    {
        float2 vUvDx = ddx(vShadowUv);
        float2 vUvDy = ddy(vShadowUv);
        float fDeterminant = vUvDx.x * vUvDy.y - vUvDx.y * vUvDy.x;

        vDepthGradient = float2(vUvDy.y, -vUvDy.x) * ddx(vLightPosition.z) + float2(-vUvDx.y, vUvDx.x) * ddy(vLightPosition.z);
        vDepthGradient /= abs(fDeterminant) > 1e-13 ? fDeterminant : 1;
        vDepthGradient = clamp(vDepthGradient, -6, 6);
        fDepthBias = .00048 + .00094 * dot(abs(vDepthGradient), 1);
        fTexelStep = 1. / 1024;
    }

    float fVisibleSamples = 0;

    [unroll]
    for (int iX = -1; iX <= 1; iX++)
    {
        [unroll]
        for (int iY = -1; iY <= 1; iY++)
        {
            float2 vOffset = float2(iX, iY) * fTexelStep;

            fVisibleSamples += castMap.SampleCmpLevelZero(
                compareDepth,
                vShadowUv + vOffset,
                vLightPosition.z + dot(vDepthGradient, vOffset) - fDepthBias);
        }
    }

    return fVisibleSamples / 9;
}

Texture2D layerIndex : register(t19);
Texture2D tintIndex : register(t20);
Texture2D weavePattern : register(t21);
Texture2D surfaceDye[4] : register(t22);
Texture2D scattering : register(t26);
Texture2D yarn[4] : register(t28);
Texture2D filament[4] : register(t32);
Texture2D objectMap : register(t36);
Texture2D roughMap : register(t12);
Texture2D metalMap : register(t13);
Texture2D normalMap : register(t14);
Texture2D smoothMap : register(t15);
Texture2D satin : register(t18);
Texture2D fabric : register(t17);
Texture2D noPaint : register(t16);
Texture2D surface : register(t10);
Texture2D art : register(t0);
Texture2D paint : register(t1);
Texture2D occlusion : register(t2);
Texture2D normals : register(t3);
Texture2D masks : register(t4);
Texture2D stickers[5] : register(t5);

struct Varying
{
    float4 pos : SV_POSITION;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD0;
    float2 panel : TEXCOORD1;
    float3 world : TEXCOORD2;
};

float3 rotate3(float3 vPosition)
{
    float3 vYawPosition =
        float3(vPosition.x * turn.x + vPosition.z * turn.y, vPosition.y, vPosition.z * turn.x - vPosition.x * turn.y);

    return float3(
        vYawPosition.x,
        vYawPosition.y * turn.z - vYawPosition.z * turn.w,
        vYawPosition.z * turn.z + vYawPosition.y * turn.w);
}

Varying VS(
    float3 vPosition : POSITION,
    float3 vNormal : NORMAL,
    float2 vUv : TEXCOORD0,
    uint4 vJointIndices : BLENDINDICES,
    float4 vWeights : BLENDWEIGHT)
{
    Varying oVertex;
    float2 vRestPosition = vPosition.xy;

    if (shape.z > 0)
    {
        vWeights /= max(.001, dot(vWeights, 1));

        float3x4 oSkinMatrix = 0;

        [unroll]
        for (int iJoint = 0; iJoint < 4; iJoint++)
        {
            oSkinMatrix += bones[vJointIndices[iJoint]] * vWeights[iJoint];
        }

        vPosition = mul(oSkinMatrix, float4(vPosition, 1));
        vNormal = mul((float3x3)oSkinMatrix, vNormal);

        if (shape.z != 5)
        {
            float3 vCenter = mul(bones[1], float4(0, 1.08775, -.07248, 1));

            vPosition -= float3(vCenter.x * .99, 0, vCenter.z * .96);
            vPosition = vPosition * float3(.49, -.49, -.49) + float3(0, .483, 0);
            vNormal *= float3(1, -1, -1);
        }
    }

    float3 vRotated = rotate3(vPosition);
    float fClipW = 1 + vRotated.z * inputs.w;

    oVertex.pos = float4(vRotated.x * effect.x, -vRotated.y * effect.x * 1.5, vRotated.z * .35 + .5 * fClipW, fClipW);

    if (region.w)
        oVertex.pos = float4(lightSpace(vRotated), 1);

    oVertex.world = vRotated;
    oVertex.normal = rotate3(vNormal);
    oVertex.uv = vUv.xy;
    oVertex.panel = vRestPosition / max(shape.xy, .001) + .5;

    return oVertex;
}

float hash(float2 vCell)
{
    return frac(sin(dot(vCell, float2(41.35, 289.13))) * 17354.253);
}

float noise(float2 vPosition)
{
    float2 vCell = floor(vPosition);
    float2 vBlend = frac(vPosition);

    vBlend = vBlend * vBlend * (3 - 2 * vBlend);

    return lerp(
        lerp(hash(vCell), hash(vCell + float2(1, 0)), vBlend.x),
        lerp(hash(vCell + float2(0, 1)), hash(vCell + 1), vBlend.x),
        vBlend.y);
}

float3 surfaceNormal(Varying oInput, float2 vPatternUv, float fPatternWeight, float2 vSlopes)
{
    float3 vNormal = normalize(oInput.normal);
    float3 vPositionDx = ddx(oInput.world);
    float3 vPositionDy = ddy(oInput.world);
    float2 vUvDx = ddx(oInput.uv);
    float2 vUvDy = ddy(oInput.uv);
    float fUvSign = sign(vUvDx.x * vUvDy.y - vUvDx.y * vUvDy.x);
    float3 vTangent = vUvDy.y * vPositionDx - vUvDx.y * vPositionDy;
    float3 vRawBitangent = vUvDx.x * vPositionDy - vUvDy.x * vPositionDx;
    float2 vNormalXY = normals.Sample(smoothTex, oInput.uv).rg * 2 - 1;
    float2 vPatternNormal = normalMap.Sample(smoothTex, vPatternUv).rg * 2 - 1;

    if (maps.z > 0)
        vNormalXY = lerp(vNormalXY, vPatternNormal, fPatternWeight * .88);

    vNormalXY += vSlopes;

    if (shape.z >= 4 && inputs.x >= 0)
        vNormalXY.y = -vNormalXY.y;

    if (shape.z == 5 && inputs.x < 0)
        vNormalXY *= float2(1.27, -1.27);

    vTangent -= vNormal * dot(vNormal, vTangent);
    vTangent *= fUvSign * rsqrt(max(dot(vTangent, vTangent), 1.e-20));

    float3 vBitangent = cross(vNormal, vTangent);

    vBitangent *= sign(dot(vBitangent, vRawBitangent)) * fUvSign;

    float fNormalZ = sqrt(max(.02, 1 - dot(vNormalXY, vNormalXY)));

    return normalize(vNormal * fNormalZ + detail.x * (vNormalXY.x * vTangent + vNormalXY.y * vBitangent));
}

float3 linearRGB(float3 vSrgb)
{
    return lerp(vSrgb / 12.92, pow(max(0, (vSrgb + .055) / 1.055), 2.4), step(.04045, vSrgb));
}

float3 srgb(float3 vLinear)
{
    return lerp(vLinear * 12.92, 1.055 * pow(max(0, vLinear), 1 / 2.4) - .055, step(.0031308, vLinear));
}

float3 colorMask(float3 vMask)
{
    float3 vColor = lerp(linearRGB(colors[0].rgb), linearRGB(colors[1].rgb), vMask.r);

    vColor = lerp(vColor, linearRGB(colors[2].rgb), vMask.g);

    return lerp(vColor, linearRGB(colors[3].rgb), vMask.b);
}

float seedValue(uint uSeedIndex)
{
    uint uSeed = (uint)effect.z + uSeedIndex * 747796405u;

    uSeed = ((uSeed >> 16) ^ uSeed) * 0x45d9f3bu;
    uSeed = ((uSeed >> 16) ^ uSeed) * 0x45d9f3bu;

    return float(((uSeed >> 16) ^ uSeed) & 65535) / 65535.0;
}

float2 paintUV(float2 vUv)
{
    float fAngle = radians(lerp(transform.x, transform.y, seedValue(1)));
    float2 vOffset = float2(lerp(transform.z, transform.w, seedValue(2)), lerp(bounds.x, bounds.y, seedValue(3)));
    float2 vLocalUv = (vUv - .5) * material.x * (bounds.z > 0 ? 1 : inputs.x);
    float fSin, fCos;

    sincos(fAngle, fSin, fCos);

    return float2(fCos * vLocalUv.x - fSin * vLocalUv.y, fSin * vLocalUv.x + fCos * vLocalUv.y) + .5 + vOffset;
}

float3 studioSpecular(float3 vView, float3 vNormal, float3 vLight, float fRoughness, float3 vReflectance)
{
    float3 vHalfVector = normalize(vView + vLight);
    float fNdotH = saturate(dot(vNormal, vHalfVector));
    float fNdotV = saturate(dot(vNormal, vView));
    float fNdotL = saturate(dot(vNormal, vLight));
    float fGgxAlpha = max(.018, fRoughness * fRoughness);
    float fGgxAlphaSquared = fGgxAlpha * fGgxAlpha;
    float fDenominator = fNdotH * fNdotH * (fGgxAlphaSquared - 1) + 1;
    float fDistribution = fGgxAlphaSquared / (3.141593 * fDenominator * fDenominator);
    float fVisibility = .5 / max(.001, fNdotL * lerp(fNdotV, 1, fGgxAlpha) + fNdotV * lerp(fNdotL, 1, fGgxAlpha));
    float3 vFresnel = vReflectance + (1 - vReflectance) * pow(1 - saturate(dot(vHalfVector, vView)), 5);

    return fDistribution * fVisibility * vFresnel * fNdotL;
}

float4 texelId(Texture2D oIdTexture, float2 vUv)
{
    uint uWidth, uHeight;

    oIdTexture.GetDimensions(uWidth, uHeight);

    return oIdTexture.Load(int3(int2(frac(vUv) * float2(uWidth, uHeight)), 0));
}

float3 wearable(float2 vUv, inout float fOcclusion, out float fRoughness, out float fMetallic, out float2 vSlopes, out float fCloth)
{
    bool bModern = textile[3].w > 0;
    float4 vPanel = texelId(layerIndex, vUv);
    float4 vLayerWeights = float4(saturate(1 - dot(vPanel.rgb, 1)), vPanel.rgb);

    vLayerWeights /= max(.001, dot(vLayerWeights, 1));

    float fDyeId = bModern ? texelId(tintIndex, vUv).r : vPanel.a;

    // Endpoint ramps and centered ID bins use different quantization.
    bool bRamp = textile[3].w > 1.5;
    int iDyeSlot = clamp(int(bRamp ? ceil(fDyeId * 7 - .02) : floor(fDyeId * 8)), 0, 7);
    float4 vDye = weave[iDyeSlot];
    float2 vPosition = vUv;

    if (textile[1].x > 0)
        vPosition.x = abs(vPosition.x);

    float2 vLocalUv = (vPosition - textile[0].zw) * textile[0].xy;
    float fSin, fCos;

    sincos(radians(weave[14].z), fSin, fCos);

    float2 vPatternUv =
        float2(fCos * vLocalUv.x - fSin * vLocalUv.y, fSin * vLocalUv.x + fCos * vLocalUv.y) + textile[0].zw + weave[14].xy;

    if (effect.z)
        vPatternUv += float2(seedValue(1), seedValue(2)) - .5;

    float4 vObjectSample = objectMap.SampleBias(smoothTex, vUv, -.35);
    float4 vPatternSample = weavePattern.SampleBias(smoothTex, vPatternUv, bModern ? -.78 : -.43);
    bool bReplace = ((uint)textile[12].x & (1u << iDyeSlot)) != 0;

    if (bModern)
        vLayerWeights = vLayerWeights.yzwx;

    vSlopes = 0;

    float4 vLayerInfo = 0;
    float3 vDyedColor = 0;
    float3 vYarnTint = 0;

    fRoughness = fMetallic = 0;

    float fRelief = 0;

    [unroll]
    for (int iLayer = 0; iLayer < 4; iLayer++)
    {
        float2 vLayerUv = vUv * float2(textile[4][iLayer], textile[5][iLayer]);
        float4 vGrain = yarn[iLayer].SampleBias(smoothTex, vLayerUv, -.68);
        float4 vDetail = filament[iLayer].SampleBias(smoothTex, vLayerUv, -.65);

        vLayerInfo += vDetail * vLayerWeights[iLayer];

        float2 vGrainCenter = bModern ? yarn[iLayer].SampleLevel(smoothTex, .5, 8).rg : float2(.5, .5);

        vSlopes += 2 * (vGrain.xy - vGrainCenter) * vLayerWeights[iLayer] * textile[6][iLayer];
        fRoughness += vLayerWeights[iLayer] * saturate(((vGrain.z - .5) * (1 + textile[8][iLayer]) + .5) * textile[7][iLayer]);
        fMetallic += vLayerWeights[iLayer] * vGrain.a;
        fRelief += vLayerWeights[iLayer] * textile[11][iLayer];

        if (bModern)
        {
            float3 vDyeSample = surfaceDye[iLayer].SampleBias(smoothTex, vLayerUv, -.42).rgb;
            float fLuminance = dot(vDyeSample, float3(.25, .60, .15));
            float3 vTone = saturate((lerp(fLuminance.xxx, vDyeSample, textile[9][iLayer]) - .5) * textile[10][iLayer] + .5);
            float3 vModulation = abs(weave[8 + iLayer].rgb);

            vYarnTint += vLayerWeights[iLayer] * vModulation;

            float fIntensity = max(vModulation.r, max(vModulation.g, vModulation.b));
            float fSaturation = 1 - min(vModulation.r, min(vModulation.g, vModulation.b)) / max(.001, fIntensity);
            float3 vBaseColor = linearRGB(vTone) * min(1.95, fIntensity);
            float3 vDyeLayer = vModulation * lerp(.86, 1.34, fLuminance);
            float3 vSelectedColor = lerp(vBaseColor, vDyeLayer, smoothstep(.02, .68, fSaturation));
            float3 vLayerColor = lerp(linearRGB(vTone), vSelectedColor, vDetail.w);

            if (weave[14].w > 0)
                vLayerColor = lerp(vLayerColor, linearRGB(vDye.rgb) * (.58 + .72 * fLuminance), vDye.w * vDetail.w);

            vDyedColor += vLayerWeights[iLayer] * vLayerColor;
        }
    }

    fOcclusion = saturate(vObjectSample.r * vLayerInfo.g);
    fCloth = vLayerInfo.b;

    float fBlend = bReplace ? 1 : 0;

    if (bModern)
    {
        float fOpacity = vPatternSample.a;

        if (textile[12].y > 0)
            fOpacity = smoothstep(max(0, textile[12].y - .2), min(1, textile[12].y + .17), fOpacity);

        fBlend *= fOpacity * lerp(1, vLayerInfo.a, textile[2].w);

        float3 vInk = linearRGB(vPatternSample.rgb);
        float3 vBackdrop = vDyedColor;
        bool bPaint = textile[3].y > 0;

        if (!bPaint)
        {
            float fPeak = max(vYarnTint.r, max(vYarnTint.g, vYarnTint.b));
            float3 vRatio = vYarnTint / max(fPeak, .001);
            float fTintSaturation = 1 - min(vRatio.r, min(vRatio.g, vRatio.b));
            float3 vCombined = lerp(2 * vBackdrop * vInk, 1 - 2 * (1 - vBackdrop) * (1 - vInk), step(.5, vInk));
            float fAbsorption = smoothstep(.45, .73, fTintSaturation) * (1 - smoothstep(.10, .30, fPeak));

            vInk = lerp(vInk, lerp(vCombined, vInk * vRatio * vRatio, .12) * pow(max(.12, vRatio), .77), fAbsorption);
        }

        vDyedColor = lerp(vBackdrop, vInk, fBlend);
        fRoughness = lerp(fRoughness, textile[2].z, fBlend * (bPaint ? 1 : .42));
        fCloth = lerp(fCloth, textile[12].z, fBlend);

        if (bPaint)
            vSlopes *= 1 - .32 * fBlend;
    }
    else
    {
        int4 vDyeOrder = clamp(int4(weave[12]) - 1, 0, 7);
        float3 vPaintColor = lerp(linearRGB(weave[vDyeOrder.x].rgb), linearRGB(weave[vDyeOrder.y].rgb), vPatternSample.r);

        vPaintColor = lerp(
            lerp(vPaintColor, linearRGB(weave[vDyeOrder.z].rgb), vPatternSample.g),
            linearRGB(weave[vDyeOrder.w].rgb),
            vPatternSample.b);
        vDyedColor = lerp(linearRGB(vDye.rgb), weave[13].w == 2 ? linearRGB(vPatternSample.rgb) : vPaintColor, fBlend);

        float fPurity = max(vDyedColor.r, max(vDyedColor.g, vDyedColor.b)) - min(vDyedColor.r, min(vDyedColor.g, vDyedColor.b));
        float fPrintDensity = fBlend * saturate(textile[2].x * .10);
        float fPigment = fPrintDensity * smoothstep(.28, .42, fPurity);
        float fLuminance = dot(vDyedColor, float3(.25, .63, .12));
        float3 vSaturated = max(vDyedColor * .08, (vDyedColor - fLuminance) * 1.32 + fLuminance * .84);

        vDyedColor = lerp(vDyedColor, vSaturated, fPigment);

        float fYarnContrast = .91 + fPrintDensity * 1.62;
        float fCoarse = fCloth * (1 - fPrintDensity);
        float fThreadContrast = 1 + (vLayerInfo.r - .5 - .23 * fCoarse) * fYarnContrast;

        vDyedColor *= clamp(fThreadContrast, .19, 1.82);
        vSlopes *= 1 + .07 * fPrintDensity - .49 * fCoarse;
        fCloth = max(fCloth, .82 * fPrintDensity);
        fRoughness = max(fRoughness, .57 * fCloth);
        fRoughness *= lerp(1, textile[2].z, fBlend);
    }

    fMetallic = lerp(fMetallic, textile[2].y, fBlend);

    float fContact = vObjectSample.b * .74 + .18 + .50 * saturate((vObjectSample.g - .52) * (1 + fRelief));
    float fWear = saturate(effect.w * fContact * (1.16 + .54 * (1 - vLayerInfo.r)));
    float fNeutral = dot(vDyedColor, float3(.2126, .7152, .0722));

    vDyedColor = lerp(vDyedColor, fNeutral.xxx * .63 + .054, fWear * .75);
    fRoughness = clamp(fRoughness + .24 * fWear, .21 + .16 * fCloth, .95);

    return saturate(vDyedColor);
}

float4 PS(Varying oInput) : SV_Target
{
    if (detail.w == 2 && style.w == 0)
        return tint;

    float2 vPanelUv = oInput.panel;
    float3 vOriginalColor = art.Sample(smoothTex, oInput.uv).rgb;
    float3 vBaseColor = vOriginalColor;
    int iSkin = (int)effect.y;
    int iFinishFamily = (int)detail.z;
    float2 vNoiseUv = vPanelUv * float2(8, 5) + effect.z * .053;
    float fWearNoise = noise(vNoiseUv + noise(3 * vNoiseUv) + .4 * noise(7 * vNoiseUv)) + .17 * noise(19 * vNoiseUv);
    float fGrain = hash(floor(oInput.uv * 1700));
    float fLuminance = dot(vOriginalColor, float3(.3, .57, .13));
    float fOcclusion = shape.w ? occlusion.Sample(smoothTex, oInput.uv).r : 1;
    float3 vMask = masks.Sample(smoothTex, oInput.uv).rgb;
    float fProtection = inputs.y ? noPaint.Sample(smoothTex, oInput.uv).r : 0;
    float2 vPaintUv = paintUV(oInput.uv);

    if (iFinishFamily == 2)
        vPaintUv = paintUV(oInput.panel * float2(1, shape.y / shape.x));

    bool bFade = extra.w == 3;
    bool bJewel = extra.w == 2;

    if (bFade)
    {
        float fFadeAngle = lerp(transform.x, transform.y, seedValue(1));
        float fFadeShift = lerp(transform.z, transform.w, seedValue(2)) - .5 * (transform.z + transform.w);
        float fFadeSlope = sin(radians(fFadeAngle + 60)) * shape.y;
        float fFadeSpan = clamp(.78 / material.x, .59, .9);
        float fFadeAxis = bounds.z < 0 ? 1 - vPanelUv.x : vPanelUv.x;
        float fFadeCoord = (bounds.z == 2 ? .47 : .548) + (fFadeAxis - .5) * fFadeSpan + (vPanelUv.y - .5) * (fFadeSlope - .105) +
                           fFadeShift * .36 + (fFadeAngle + 60) * .005;

        if (bounds.z == -2)
            fFadeCoord = .5 - (fFadeAxis - .5) * .86 + (vPanelUv.y - .5) * .19 + fFadeShift * .07;

        if (stage.x)
            fFadeCoord = .876 - vPanelUv.x * 1.115 + (vPanelUv.y - .5) * .103 + fFadeShift * .12 + (fFadeAngle + 60) * .003;
        else if (bounds.z < 0 && shape.y < .32)
            fFadeCoord += .12;

        vPaintUv = float2(clamp(fFadeCoord, .025, .975), vPanelUv.y * .69 + .16 + seedValue(3) * .12);
    }

    if (region.y > 0 || region.z)
        vPaintUv = oInput.uv;

    if (inputs.y == 2 || region.z)
    {
        float4 vCoverageMap = occlusion.Sample(smoothTex, oInput.uv);

        fOcclusion = vCoverageMap.g;
        fProtection = vCoverageMap.a;
    }

    float4 vPaintSample = paint.SampleBias(smoothTex, vPaintUv, region.z ? -.55 : 0);
    float fPaintAlpha = maps.w ? smoothMap.Sample(smoothTex, vPaintUv).r : vPaintSample.a;
    float2 vSubstrate = surface.Sample(smoothTex, oInput.uv).rg;
    float fRoughness = inputs.z ? vSubstrate.r : .55;
    float fMetallic = inputs.z ? vSubstrate.g : 0;
    bool bGamma = extra.y > 0;
    float2 vSlopes = 0;
    float fCloth = 0;
    float fPaintWeight = 0;
    float fPearl = 0;

    if (shape.z > 0 && shape.z < 3)
    {
        fRoughness = vSubstrate.g < .01 ? .5 : vSubstrate.g;
        fMetallic = 0;
    }

    if (shape.z == 2)
    {
        fRoughness = detail.y ? fabric.Sample(smoothTex, oInput.uv).r : .51;
        fMetallic = inputs.z ? vSubstrate.g : 0;
    }

    if (region.x == 1)
        fRoughness = dot(fabric.Sample(smoothTex, oInput.uv).rg, .5);

    if (region.x > 1)
        fRoughness = normals.Sample(smoothTex, oInput.uv).a;

    if ((iSkin > 0 || tint.w > 0) && inputs.x >= 0)
    {
        float3 vCoat = linearRGB(vOriginalColor);
        float fCoverage = 1 - fProtection;
        float fCoatRoughness = material.y;
        float fCoatMetallic = 0;

        if (iFinishFamily == 1)
            vCoat = colorMask(vMask);

        if (iFinishFamily == 2)
            vCoat = colorMask(vPaintSample.rgb);

        if (iFinishFamily == 3)
            vCoat = linearRGB(colors[0].rgb);

        if (iFinishFamily == 4 || iFinishFamily == 5)
        {
            vCoat = colorMask(vPaintSample.rgb);
            fCoatRoughness = fPaintAlpha < .5 ? 1 - fPaintAlpha * 2 : fCoatRoughness;

            if (detail.y)
                fCoverage *= smoothstep(.02, .98, vMask.r);
        }

        if (iFinishFamily >= 3 && iFinishFamily <= 5)
            fCoatMetallic = 1;

        if (iFinishFamily >= 6 && iFinishFamily <= 8)
        {
            vCoat = linearRGB(vPaintSample.rgb);

            if (iFinishFamily == 7 || iFinishFamily == 8)
                fCoatMetallic = fPaintAlpha;

            if (iFinishFamily == 7 && detail.y)
                fCoverage *= vMask.r;

            if (iFinishFamily == 6 && fPaintAlpha < .5)
                fCoatRoughness = 1 - fPaintAlpha * 2;
        }

        if (iFinishFamily == 9)
        {
            float3 vRegions =
                detail.y
                    ? vMask
                    : float3(smoothstep(.14, .4, fLuminance), smoothstep(.4, .68, fLuminance), smoothstep(.46, .66, fWearNoise));

            vCoat = colorMask(vRegions) * (extra.z ? .35 + .95 * vPaintSample.rgb : .62 + fLuminance);
            fCoatRoughness = .7;
        }

        if (maps.x > 0)
            fCoatRoughness = roughMap.Sample(smoothTex, vPaintUv).r;

        if (maps.y > 0)
            fCoatMetallic = metalMap.Sample(smoothTex, vPaintUv).r;

        if (region.z)
        {
            vCoat = linearRGB(vPaintSample.rgb);
            fCoatRoughness = .50 + .19 * (roughMap.Sample(smoothTex, vPaintUv).r - .5);
            fCoatMetallic = .018;
        }

        if (weave[13].x > 0)
        {
            vCoat = wearable(oInput.uv, fOcclusion, fCoatRoughness, fCoatMetallic, vSlopes, fCloth);
            fCoverage = 1;
        }

        if (region.y > 0)
        {
            vCoat = linearRGB(vPaintSample.rgb);
            fCoatRoughness = maps.x > 0 ? fCoatRoughness : material.y;
            fCoatMetallic = .055;
            fCoverage = 1;
        }

        vCoat *= max(material.z, .1);

        float fWear = effect.w * (.7 + .24 * fGrain + .22 * fWearNoise + .23 * (1 - fOcclusion));

        fPaintWeight = weave[13].x > 0 ? 1 : saturate(fCoverage) * (1 - smoothstep(.73, 1, fWear));

        if (region.z)
        {
            float fWearMap = metalMap.Sample(smoothTex, vPaintUv).r;

            fPaintWeight = fCoverage * (1 - smoothstep(.45, .94, fWear + .58 * (.62 - fWearMap)));
        }

        if (bGamma)
        {
            float fCoatLuminance = dot(vCoat, float3(.2126, .7152, .0722));

            vCoat = max(0, lerp(fCoatLuminance.xxx, vCoat, 1.39)) * float3(.133, .333, .377);

            float fCoolTint = smoothstep(.54, .92, vCoat.b / max(.005, vCoat.g));

            vCoat.r += fCoolTint * vCoat.g * .028;
            vCoat.b = lerp(vCoat.b, .61 * vCoat.g + .17 * vCoat.b, fCoolTint * .49);

            if (extra.w)
                vCoat *= float3(.85, 1.36, 1.1);
            else if (!stage.x)
            {
                float fGreenTint = smoothstep(.03, .18, vCoat.g - vCoat.b);

                vCoat.b = lerp(vCoat.b, vCoat.g, fGreenTint * .13);
                vCoat.r = lerp(vCoat.r, .045 * vCoat.g, .32);
            }

            vCoat *= lerp(.52, 1.32, smoothstep(.022, .25, fCoatLuminance));
            vBaseColor = vOriginalColor * float3(.55, .58, .65) * (.92 + .55 * fLuminance + .11 * fGrain);
            fCoatRoughness = lerp(fCoatRoughness, material.y, .24);
        }

        if (bFade || bJewel)
        {
            float fBrightness = dot(vCoat, float3(.2126, .7152, .0722));

            vCoat = max(0, lerp(fBrightness.xxx, vCoat, bFade ? 1.29 : 1.18));

            if (bFade)
                vCoat = pow(vCoat, 1.24) * float3(.33, .315, .315);
            else
                vCoat *= stage.w ? float3(.24, .43, .56) : float3(.48, .397, .46);

            vBaseColor = vOriginalColor * (.62 + .21 * fLuminance);
        }

        if (tint.w > 0)
        {
            vCoat = lerp(vCoat, linearRGB(tint.rgb) * (.43 + fLuminance), .79);
            fPaintWeight = max(fPaintWeight, .85);
        }

        vBaseColor = lerp(vBaseColor, srgb(vCoat), fPaintWeight);
        fMetallic = lerp(fMetallic, fCoatMetallic, fPaintWeight);
        fRoughness = lerp(fRoughness, fCoatRoughness, fPaintWeight);
        fPearl = material.w * fPaintWeight;

        if (region.y > 0)
        {
            float fPearlMask = smoothMap.Sample(smoothTex, oInput.uv).r;

            fPearl *= region.y == 1 ? fPearlMask : smoothstep(.1, .58, vPaintSample.r);
        }
    }

    float3 vNormal = surfaceNormal(oInput, vPaintUv, fPaintWeight, vSlopes);
    float fPatina = stage.y ? satin.SampleBias(smoothTex, oInput.uv, -.46).r : vSubstrate.r;

    if (stage.x)
    {
        float fDetailWeight = fPaintWeight * saturate(fMetallic);

        fRoughness = lerp(fPatina, fRoughness, fPaintWeight);
        fRoughness += fDetailWeight * (fPatina - .44) * .37;

        float fFineDetail = fPatina - satin.SampleBias(smoothTex, oInput.uv, 2.1).r;
        float2 vMaskGradient =
            float2(ddx(vPaintSample.r + vPaintSample.g - vPaintSample.b), ddy(vPaintSample.r + vPaintSample.g - vPaintSample.b));
        float2 vMicroSlope = clamp(float2(ddx(fFineDetail), ddy(fFineDetail)) * .058 + vMaskGradient * .12, -.024, .024);

        vNormal = normalize(vNormal + float3(vMicroSlope, 0) * fDetailWeight);
    }

    [unroll]
    for (int iDecal = 0; iDecal < 5; iDecal++)
    {
        float fStickerId = iDecal == 4 ? extra.x : marks[min(iDecal, 3)];
        float2 vDecalOffset =
            (vPanelUv - float2(.22 + .139 * iDecal, .135) - decals[iDecal].xy) * float2(1, max(.16, shape.y) / shape.x);
        float4 vDecal = stickers[iDecal].Sample(smoothTex, vDecalOffset * 9 + .5);

        if (fStickerId > 0 && max(abs(vDecalOffset.x), abs(vDecalOffset.y)) < .055)
            vBaseColor = lerp(vBaseColor, vDecal.rgb, vDecal.a);
    }

    bool bAgent = shape.z > 0 && shape.z < 3;
    float3 vView = normalize(float3(0, 0, -1 / inputs.w) - oInput.world);
    float3 vReflection = reflect(-vView, vNormal);
    float fFacing = saturate(dot(vNormal, vView));
    float fEdge = pow(1 - fFacing, 4);
    float3 vAlbedo = shape.z == 1 ? pow(saturate(vBaseColor), 2.2) : linearRGB(vBaseColor);

    if (region.y > 0)
    {
        float3 vColorShift = cos(float3(.9, 3.1, 5.3) + fFacing * 8.3 + vReflection.y * 2.2);

        vAlbedo *= 1 + saturate(fPearl * .105) * (.12 + .25 * (1 - fFacing)) * vColorShift;
    }
    else
        vAlbedo *= 1 + clamp(fPearl, -2, 2) * float3(.115, -.074, .097) * (1 - fFacing);

    fRoughness = clamp(fRoughness + .12 * effect.w, .13, .93);

    float3 vAmbient = probe(vNormal, 7.1);
    float3 vEnvironment = bAgent ? probe(vReflection, 1.2 + 6.7 * fRoughness) : prefilter(vReflection, fRoughness);
    float3 vKeyDirection = normalize(bAgent ? float3(-.55, -.75, -.36) : float3(-.42, -.85, -.68));
    float3 vBackDirection = normalize(bAgent ? float3(.32, -.86, .78) : float3(.19, -.67, .74));
    float fKeyLight = saturate(dot(vNormal, vKeyDirection));
    float fFillLight = saturate(dot(vNormal, normalize(float3(.9, -.39, -.26))));
    float fKickLight = pow(saturate(dot(vNormal, vBackDirection)), 2);
    float fSpecular = pow(saturate(dot(vNormal, normalize(vView + vKeyDirection))), lerp(122, 12, fRoughness * fRoughness));
    float3 vLight = .304 + fKeyLight * 1.05 + fFacing * .18 + min(vAmbient, .65) * .42;

    vLight += float3(.96, .89, .82) * fFillLight * .21 + 1.9 * fKickLight;

    if (bAgent)
    {
        vLight = .10 + .93 * min(vAmbient, .31) + float3(.62, .78, 1) * (fKeyLight * 1.55 + fKickLight * 1.84);
        vLight += float3(1, .843, .718) * fFillLight * 1.68;
        vLight += float3(.42, .69, 1.06) * pow(saturate(dot(vNormal, normalize(float3(-.93, -.17, .32)))), 3);
        vLight *= .82 + .28 * smoothstep(-.46, .2, -oInput.world.y);
    }

    if (shape.z == 2)
    {
        vKeyDirection = normalize(float3(.16, -1, .43));
        fKeyLight = saturate(dot(vNormal, vKeyDirection));
        fSpecular = pow(saturate(dot(vNormal, normalize(vView + vKeyDirection))), lerp(160, 11, fRoughness * fRoughness));

        float fSoftLight = saturate(dot(vNormal, normalize(float3(-.59, -.52, -.76))));

        vLight = .052 + .16 * min(vAmbient, .26) + float3(1, .98, .955) * fKeyLight * 2.61;
        vLight += float3(.89, .927, 1) * fSoftLight * .53 + float3(1, .87, .78) * fFillLight * .36;

        float fHeightFactor = smoothstep(-.32, .32, -oInput.world.y);

        vLight *= .69 + .41 * fHeightFactor;

        float fShadowFactor = 1 - .58 * exp(-120 * pow(abs(oInput.world.y + .034), 2)) * (1 - fKeyLight);

        vLight *= fShadowFactor;
    }

    if (detail.w == 7)
        fMetallic = .65;

    float3 vSpecularColor = lerp(.033, max(bGamma ? .012 : .035, vAlbedo), fMetallic);
    float3 vFresnel = vSpecularColor + (1 - vSpecularColor) * fEdge * (1 - fRoughness * .78);
    float3 vLinearColor = vAlbedo * vLight * (.16 + .84 * fOcclusion * fOcclusion);
    float fStripLight = pow(saturate(1 - abs(vReflection.y + .87) * 2.2), lerp(19, 5, fRoughness));
    float3 vGlossy = (.64 * vEnvironment + fSpecular * 1.65 + fStripLight * 1.94) * vFresnel * (1 - .58 * fRoughness) * fOcclusion;

    if (bAgent)
    {
        vGlossy = vGlossy * .29 + float3(.036, .069, .12) * fEdge * (.4 + fKeyLight);
    }

    if (shape.z == 2)
    {
        float fRimLight = pow(saturate(dot(vNormal, normalize(float3(.78, -.41, .69)))), 3);
        float fGlint = pow(saturate(dot(vReflection, vKeyDirection)), lerp(440, 14, fRoughness * fRoughness));
        float fSoftbox = pow(saturate(dot(vReflection, normalize(float3(-.43, -.74, -.52)))), 220);

        vGlossy = .003 * vEnvironment * fOcclusion + (.18 + fEdge * .08) * fSpecular * (1 - fRoughness) + fEdge * .017 * fKeyLight +
                  .013 * fRimLight;
        vGlossy += fGlint * (1 - fRoughness) * .55;

        float fPolishedWeight = fMetallic * (1 - smoothstep(.14, .32, fRoughness));
        float3 vReflected = probe(vReflection, .27 + fRoughness * 4.2);
        float3 vGlassFresnel = lerp(float3(.16, .21, .29), .89, pow(1 - fFacing, 5));
        float3 vGlassColor = vReflected * vGlassFresnel;

        vGlassColor = vGlassColor / (1 + 1.9 * vGlassColor);
        vGlassColor += float3(1, .83, .63) * studioSpecular(vView, vNormal, vKeyDirection, max(.145, fRoughness), .048) * .92;
        vGlossy = lerp(vGlossy, vGlassColor + .016 * fEdge + 2.6 * fGlint + 1.58 * fSoftbox, fPolishedWeight);
        vLinearColor = pow(max(vLinearColor, 0), 1.14) * 1.28 * (1 - .98 * fPolishedWeight) * (.34 + .66 * fOcclusion);
    }

    if (region.x > 0)
    {
        float3 vLightDirection = keyVector();
        float fVisibility = visibility(oInput.world, normalize(oInput.normal));
        float fIncidence = saturate(dot(vNormal, vLightDirection));
        float fBroadLight = saturate(dot(vNormal, normalize(float3(.24, -.43, -.87))));
        float3 vScattering = scattering.Sample(smoothTex, oInput.uv).rgb;
        float fFabricAmount = surface.Sample(smoothTex, oInput.uv).b;
        float fIrradiance =
            .025 + .11 * min(1, vAmbient.g) + (.45 + 1.36 * fVisibility) * fIncidence + (.13 + .32 * fVisibility) * fBroadLight;
        float fOcclusionFactor = lerp(.20, 1, fOcclusion * fOcclusion);
        float3 vFabricLight = float3(1.04, .965, .88) * fIrradiance;
        float fDressWeight = smoothstep(.12, .58, fLuminance);
        float3 vDetailLight = vAlbedo * vFabricLight * fOcclusionFactor * lerp(.50, .95, fDressWeight);
        float3 vSheen = studioSpecular(vView, vNormal, vLightDirection, max(.39, fRoughness), .032);
        float3 vGlints =
            (vGlossy * .25 + vSheen * (.36 + .26 * fFabricAmount) + fEdge * .02 * fKeyLight) * (.22 + .78 * fVisibility);

        if (region.x == 1)
        {
            float3 vSkinLight = lerp(
                vFabricLight,
                float3(1.12, .91, .82) * (.19 + (fIncidence * 1.42 + fBroadLight * .53) * (.11 + .89 * fVisibility)),
                vScattering.g);

            vDetailLight = vAlbedo * vSkinLight * fOcclusionFactor * lerp(1.0, .88, vScattering.r);
            vGlints += fVisibility * (vSheen * (.55 + vScattering.g * 1.3) + .016 * fIncidence * vScattering.r);

            float fGlassWeight = smoothstep(.35, .75, fMetallic) * (1 - smoothstep(.29, .4, fRoughness));
            float3 vMirror = probe(vReflection, 1.25);
            float fHotspot = pow(saturate(dot(vReflection, vLightDirection)), 180);
            float3 vTintedGlass = vMirror * .004 + float3(.76, .91, 1) * smoothstep(.3, .95, 1 - fFacing) * .7;

            vTintedGlass += 2.25 * fHotspot + .42 * pow(saturate(dot(vReflection, normalize(float3(-.67, -.60, -.38)))), 162);
            vDetailLight *= 1 - fGlassWeight;
            vGlints = lerp(vGlints, vTintedGlass, fGlassWeight);
        }

        if (region.x == 2)
        {
            float fCotton =
                (1 - smoothstep(.055, .2, max(vOriginalColor.r, vOriginalColor.b) - min(vOriginalColor.r, vOriginalColor.b))) *
                fDressWeight;

            vDetailLight *= .80 + .16 * fIncidence;
            vDetailLight += vAlbedo * fCotton * fOcclusionFactor * (1 - fVisibility) * float3(.53, .50, .46);
            vGlints *= .76 + .31 * fVisibility;
        }

        if (region.x == 3)
        {
            vDetailLight *= lerp(.43, .89, smoothstep(.09, .86, fIncidence * fVisibility + .27 * fBroadLight));
            vGlints *= .55 + .28 * fVisibility;
        }

        vLinearColor = vDetailLight;
        vGlossy = vGlints;
    }

    if (shape.z == 2 && !region.x)
    {
        float fVisibility = visibility(oInput.world, normalize(oInput.normal));

        vLinearColor *= .79 + .21 * fVisibility;
        vGlossy *= .95 + .05 * fVisibility;
    }

    if (!bAgent)
    {
        float3 vFirstLightDir = normalize(float3(10, -66.03886, 73) - oInput.world * 24);
        float3 vSecondLightDir = normalize(float3(20, -66.03886, 73) - oInput.world * 24);
        float3 vOverhead = normalize(vFirstLightDir + vSecondLightDir);
        float fBackLight = .5 * (saturate(dot(vNormal, vFirstLightDir)) + saturate(dot(vNormal, vSecondLightDir)));
        float fFrontLight = saturate(dot(vNormal, normalize(float3(-.32, -.85, -.44))));
        float fSkyWeight = 1 - smoothstep(-.60, .86, vNormal.y);
        float3 vBounceLight = lerp(float3(.16, .14, .13), float3(.38, .42, .51), fSkyWeight);
        float3 vDiffuse = vBounceLight + min(vAmbient, .88) * .36 + .76 * fFrontLight + 2.61328 * fBackLight;
        float3 vReflectance = lerp(.035, vAlbedo, saturate(fMetallic));
        float3 vViewFresnel = vReflectance + (1 - vReflectance) * pow(1 - fFacing, 5);
        float3 vIndirect = vEnvironment * vViewFresnel * (1 - .70 * fRoughness);
        float3 vLit = vAlbedo * vDiffuse * (1 - .45 * fMetallic);
        float3 vFirstHalfVector = normalize(vView + vFirstLightDir);
        float3 vSecondHalfVector = normalize(vView + vSecondLightDir);
        float fLightArea = 37.482834 / 198;
        float fLobeWidth = fLightArea * fLightArea + fRoughness * fRoughness * .57;
        float fLobe = exp2(-max(0, 1 - dot(vNormal, vFirstHalfVector)) * 3.7 / fLobeWidth) +
                      exp2(-max(0, 1 - dot(vNormal, vSecondHalfVector)) * 3.7 / fLobeWidth);
        float fBandLight =
            exp2(-abs(vReflection.z - vOverhead.z) * 9.5 / max(.1, fRoughness)) * smoothstep(.28, .65, -vReflection.y);
        float3 vClearCoat = float3(.88, .94, 1.0) * (fLobe * .47 + fBandLight * .30) * (1 - fRoughness * .85);
        float3 vSpecular = 2.61328 * vClearCoat * (.53 + .47 * fMetallic);
        float fBand = pow(saturate(1 - abs(vReflection.y + .935) * 2.3), lerp(35, 6, fRoughness));

        vSpecular += float3(.78, .86, 1) * fBand * (.06 + .41 * fMetallic) * (1 - fRoughness);

        float fShadeFactor = lerp(.16, 1, fOcclusion * fOcclusion);

        vLinearColor = vLit * fShadeFactor;
        vGlossy = (vIndirect + vSpecular) * fOcclusion;

        if (region.z)
        {
            float3 vDye = vAlbedo;
            float fDyeLuminance = dot(vDye, float3(.213, .715, .072));
            float fBlueWeight = step(vDye.r, vDye.b) * saturate((vDye.b - vDye.r) * 3.6);
            float3 vCoating = lerp(vDye, max(0, vDye * 1.22 - fDyeLuminance * .22), fBlueWeight);
            float fPaintDepth = lerp(.235, 1.05, smoothstep(.012, .33, fDyeLuminance));
            float fBrightness = smoothstep(.08, .36, fDyeLuminance);

            vCoating *= lerp(1 + fBrightness * float3(.11, .13, .17), float3(.62, .54, .68), fBlueWeight);

            float3 vDiffusePaint = float3(.88, .966, 1.12) * (.36 + .71 * fFrontLight + 2.4 * fBackLight);

            vLinearColor = vCoating * fPaintDepth * vDiffusePaint * fShadeFactor;

            float3 vVarnishGlint = studioSpecular(vView, vNormal, vOverhead, max(.24, fRoughness * .68), .027);
            float3 vVarnish = float3(.77, .87, 1.09) * (vVarnishGlint * 3.65 + .61 * fBandLight);

            vGlossy = fOcclusion * (vIndirect * .28 + vVarnish + fEdge * .034 * fSkyWeight);
        }

        if (stage.z)
        {
            vLinearColor *= lerp(float3(.36, .448, .57), float3(1.48, 1.13, .86), fPaintWeight);
            vGlossy *= lerp(.42, .71, fPaintWeight);
        }

        if (stage.x)
        {
            float3 vSunDirection = normalize(float3(.5627, -.5737, -.5950));
            float3 vSunColor = float3(.9911, .7913, .5583) * 2.254902;
            float3 vSunSpecular = studioSpecular(vView, vNormal, vSunDirection, fRoughness, lerp(.038, vAlbedo, fMetallic));
            float3 vClearSpecular = studioSpecular(vView, vNormal, vSunDirection, .13 + fRoughness * .27, .041);
            float3 vReflected = prefilter(vReflection, fRoughness * .69);
            float3 vCoatFresnel = lerp(.033, .66, pow(1 - fFacing, 5));
            float3 vSheen = lerp(vViewFresnel, vCoatFresnel, .24);
            float3 vReflectedLight = vReflected * (vSheen * 2.4 + vCoatFresnel * .33);
            float3 vDiffuseLight = (.23 + min(.44, vAmbient) * .38 + vSunColor * max(0, dot(vNormal, vSunDirection)) * .67);
            float3 vPolishedColor = vAlbedo * vDiffuseLight * .73;
            float3 vHighlight = (vSunSpecular + vClearSpecular * .28) * vSunColor + vReflectedLight;
            float fBlend = fPaintWeight * saturate(fMetallic * 1.4);

            vLinearColor = lerp(vLinearColor, vPolishedColor * fShadeFactor, fBlend);
            vGlossy = lerp(vGlossy, vHighlight * fOcclusion, fBlend);
        }

        if (bGamma || bJewel || bFade)
        {
            float fAlbedoLuminance = dot(vAlbedo, float3(.2126, .7152, .0722));
            float fTintDepth = lerp(.59, 1.45, smoothstep(.023, .22, fAlbedoLuminance));

            vLinearColor *= lerp(1, fTintDepth, fPaintWeight);

            if (!stage.x)
                vGlossy += fPaintWeight * (fEdge * .16 + .09 * fBand) * float3(.69, .85, 1);

            if (bGamma && !stage.x)
            {
                float fStripTop = smoothstep(.55, .84, -vReflection.y) * smoothstep(-.32, .10, vReflection.z);
                float fClearWeight = saturate(.94 - fRoughness) * fPaintWeight;

                vGlossy *= lerp(.80, 1, fPaintWeight);
                vGlossy += (fClearWeight * fStripTop * 2.45 + fClearWeight * fLobe * 1.14) * float3(.98, .99, 1);
            }
        }
    }

    if (shape.z == 5)
    {
        bool bSkinSurface = inputs.x < 0;
        float3 vRearLightDir = normalize(float3(.008, -.639, .769));
        float3 vMainLightDir = keyVector();
        float fKeyVisibility = visibility(oInput.world, normalize(oInput.normal));
        float fNdotL = saturate(dot(vNormal, vMainLightDir));
        float fBackLight = saturate(dot(vNormal, vRearLightDir));
        float fFalloff = dot(vNormal, normalize(float3(-.4, -.84, -.36)));
        float fSoftLight = saturate(fFalloff * .86 + .14);
        float3 vSkyTint = float3(.76, .88, 1.08);
        float3 vHorizon = vSkyTint * (.027 + min(.49, vAmbient) * .33);
        float fCavity = pow(saturate(fOcclusion), 1.27);
        float3 vDirect = float3(.84, 1, 1.10) * (1.38 * fNdotL + 1.10 * fSoftLight * fSoftLight);
        float3 vIndirect = vHorizon * .38 + .048 * fFillLight;
        float3 vSurfaceColor = vAlbedo;

        if (bSkinSurface)
        {
            float2 vSkinMap = normals.SampleBias(smoothTex, oInput.uv, -.45).ba;

            fRoughness = vSkinMap.x;

            float fLightWrap = .07 + .22 * vSkinMap.y;
            float fTransmission = saturate((dot(vNormal, vMainLightDir) + fLightWrap) / (1 + fLightWrap));

            vDirect = float3(4.15, 3.88, 4.6) * pow(fTransmission, 2.46);
            vIndirect = float3(.082, .055, .046) + min(vAmbient, .41) * .15;
            vSurfaceColor *= float3(1.14, 1.02, .98);
        }

        float3 vIllumination = vDirect * (.055 + .945 * fKeyVisibility) + vIndirect + fBackLight * 2.7;

        vLinearColor = vSurfaceColor * vIllumination * (.04 + .96 * fCavity);

        float fGrazing = pow(1 - fFacing, 5);
        float fSmoothness = 1 - fRoughness;
        float3 vReflectance = lerp(bSkinSurface ? .029 : .041 - .014 * fCloth, vAlbedo, fMetallic);
        float3 vViewFresnel = vReflectance + (max(vReflectance, fSmoothness) - vReflectance) * fGrazing;
        float3 vRadiance = vEnvironment * vViewFresnel * (1.28 - fRoughness * .83);
        float fPolish = bSkinSurface ? 0 : saturate(1.24 - fRoughness) * (1 - fMetallic);

        fRoughness *= 1 - .31 * fPolish * (1 - fCloth);

        if (!bSkinSurface)
            vLinearColor *= 1 - .28 * (1 - smoothstep(.009, .038, dot(vAlbedo, .333)));

        float3 vKeyHighlight = studioSpecular(vView, vNormal, vMainLightDir, fRoughness, vReflectance) * float3(.81, .96, 1.07);
        float3 vBackHighlight = studioSpecular(vView, vNormal, vRearLightDir, fRoughness, vReflectance) * float3(.78, .97, 1);
        float fFuzz = bSkinSurface ? .06 : (.055 + .17 * fCloth) * textile[1].y;
        float3 vSheen = vSkyTint * fFuzz * fGrazing * (fNdotL * fKeyVisibility + fBackLight);

        vGlossy = (vRadiance * .69 + vKeyHighlight * fKeyVisibility * 1.28 + vBackHighlight * 2.82 + vSheen) * fCavity;

        if (bSkinSurface)
            vGlossy *= .88;
        else
        {
            float fWoven = fCloth * saturate(textile[2].x * .10);

            vGlossy *= 1 - .35 * fCloth;
            vGlossy += vSkyTint * fKeyVisibility * pow(fNdotL, 3) * fWoven * .061 * fCavity;
        }
    }

    if (shape.z == 4)
    {
        bool bBare = inputs.x < 0;
        float3 vTopLightDir = keyVector();
        float fTopLight = saturate(dot(vNormal, vTopLightDir));
        float fSoftLight = saturate(dot(vNormal, normalize(float3(-.45, -.67, -.52))));
        float fTopVisibility = visibility(oInput.world, vNormal);
        float3 vSky = float3(.78, .86, 1) * (.16 + min(.56, vAmbient) * .23 + .79 * fSoftLight) + .31 * fFillLight;
        float3 vDirect = fTopLight * 2.42 * (.15 + .85 * fTopVisibility) + vSky;

        if (!bBare)
        {
            float fBounceLight = saturate(dot(vNormal, normalize(float3(-.07, .83, -.76))));
            float fSoftbox = saturate(dot(vNormal, normalize(float3(.16, -.48, -.83))));
            float3 vIndirect = float3(.64, .74, 1) * (.15 + .14 * fSoftbox) + float3(.29, .27, .23) * fBounceLight;
            float fSheenScale = saturate(textile[1].y * .71);
            float fFabricWeight = saturate(1 - dot(vAlbedo, float3(.25, .63, .12)) * 1.7);
            float fAlbedoEnergy = length(vAlbedo);
            float fInk = (1 - .64 * fCloth) * fFabricWeight;

            vDirect += vIndirect * (.55 + fInk + fSheenScale * .48) +
                       float3(.95, .99, 1) * (fInk * (.29 + .62 * fSoftbox) + .47 * fSoftLight * fSheenScale);
            vDirect += float3(.97, 1, 1.2) * fTopLight * fTopLight * 1.7;

            if (textile[3].w > 0)
                vDirect *= 1.04 - .30 * smoothstep(.25, .76, fAlbedoEnergy);
            else
            {
                float fFiber = saturate((1 - textile[1].y) * 2.4) * fCloth;
                float fMatte = smoothstep(.2, .6, fAlbedoEnergy);

                vDirect *= 1 - .14 * fFiber - .18 * fMatte;
                vDirect *= 1 + .82 * fTopLight * fTopLight;
            }
        }

        if (!bBare)
        {
            float fIncidentLuminance = dot(vDirect, float3(.2126, .7152, .0722));
            float fExcessLuminance = max(0, fIncidentLuminance - 1.18);
            float fCompressedLuminance = fIncidentLuminance - fExcessLuminance + fExcessLuminance * .72 / (.72 + fExcessLuminance);

            vDirect *=
                fCompressedLuminance / max(.001, fIncidentLuminance); // Preserve fabric contrast before the display shoulder.
        }

        vLinearColor =
            vAlbedo * vDirect * (bBare ? .14 + .86 * fOcclusion * fOcclusion : .12 + .88 * pow(saturate(fOcclusion), .88));

        float fFiber = bBare ? 0 : saturate((1 - textile[1].y) * 2.4) * fCloth;
        float fPrinted = bBare ? 0 : saturate(textile[2].x * .1);
        float fWeaveLight = lerp(.92 + .12 * fTopLight, .50 + .40 * fTopLight, fPrinted);

        vLinearColor *= lerp(1, fWeaveLight, fFiber);

        if (bBare)
            vLinearColor *= float3(1.03, .91, .79);

        float3 vFabricReflectance = lerp(.028 - .015 * fCloth, vAlbedo, fMetallic);
        float3 vSpecular = studioSpecular(vView, vNormal, vTopLightDir, fRoughness, vFabricReflectance);
        float fFresnelEdge = pow(1 - fFacing, 4);
        float3 vMargin = float3(.56, .72, 1) * fFresnelEdge * fTopLight;
        float3 vSheen = fCloth * (.045 + .20 * textile[1].y) * vMargin;
        float3 vFillSpecular =
            studioSpecular(vView, vNormal, normalize(float3(-.52, -.75, -.53)), max(.47, fRoughness), vFabricReflectance);
        float3 vGlow = smoothstep(.12, .62, fTopLight) * pow(saturate(dot(vNormal, normalize(vView + vTopLightDir))), 28) *
                       float3(.065, .086, .15);
        float3 vReflected = vEnvironment * (vFabricReflectance + .20 * fFresnelEdge) * (.48 - .26 * fRoughness);

        vGlossy = fOcclusion * (vReflected + fTopVisibility * (vSpecular * 2.3 + vSheen + .09 * vMargin) +
                                   (bBare ? 0 : vGlow + vFillSpecular * (.56 - .41 * fFiber)));
        vGlossy *= lerp(1, .49 + .84 * fTopLight, fFiber);
    }

    if (shape.z == 3)
    {
        vLinearColor *= float3(1.66, 1.52, 1.23);
        vGlossy *= .82;
    }

    float3 vToneMapped = shoulder(max(0, vLinearColor + vGlossy));

    vBaseColor = shape.z == 1 ? pow(vToneMapped, 1 / 2.2) : srgb(vToneMapped);

    float fRim = pow(1 - fFacing, 3);
    float fOpacity = 1;

    if (detail.w > 0)
    {
        float3 vWave = .55 + .45 * cos(float3(0, 2, 4) + 6.28 * fFacing + oInput.world.y * 4);
        float fRipple = .65 + .35 * sin(oInput.uv.y * 83 + sin(oInput.uv.x * 41 + effect.z) * 4 + effect.z * 2);

        if (detail.w == 1)
            vBaseColor = tint.rgb * (.21 + .60 * fKeyLight + .27 * fFillLight + .13 * fFacing);

        if (detail.w == 2)
            vBaseColor = tint.rgb;

        if (detail.w == 3)
            vBaseColor = tint.rgb * (.34 + 1.1 * fEdge);

        if (detail.w == 4)
            vBaseColor = lerp(vBaseColor, tint.rgb, saturate(3.4 * fRim));

        if (detail.w == 5)
            vBaseColor = lerp(tint.rgb, vWave, .58) * (.71 + .27 * fKeyLight);

        if (detail.w == 6)
            vBaseColor = tint.rgb * (.57 + .6 * fRipple) + .12 * fRim;

        if (detail.w == 7)
            vBaseColor = lerp(vBaseColor, tint.rgb, .34) + .24 * vEnvironment + .4 * fSpecular;

        fOpacity = tint.w * (detail.w == 3 ? .69 : 1);
    }

    if (style.w > 0)
    {
        float fOverlayStrength = style.w == 2 ? .62 : style.w == 4 ? fRim : style.w == 3 ? .1 + fRim * .78 : .24 + fRim * .61;

        vBaseColor = lerp(vBaseColor, style.rgb, fOverlayStrength);
    }

    return float4(vBaseColor, fOpacity);
}
