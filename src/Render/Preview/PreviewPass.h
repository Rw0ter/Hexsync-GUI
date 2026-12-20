#pragma once

#include "Render/Graphics.h"
#include <DirectXMath.h>

struct CGraphics::SUniform
{
    DirectX::XMFLOAT4 vTurn, vEffect, vTint, vMarks, vExtra, vShape, vDetails, vStyle;
    DirectX::XMFLOAT4 vColors[4], vDecals[5], vPaint, vPattern, vBounds, vMaps, vInputs;
    DirectX::XMFLOAT4 vStage, vRegion, vWeave[15], vTextile[13];
};

struct CGraphics::SPreviewPass
{
    float fYaw, fPitch;
    bool bHands, bAttachment;
};

struct CGraphics::SMaterial
{
    bool bHighResolution, bPearl, bOverrideMask, bExclude;
    string sPrint;
    ID3D11ShaderResourceView *pObjectNormal;
};
