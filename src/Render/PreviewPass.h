#pragma once
#include "Render/Graphics.h"
#include <DirectXMath.h>

struct CGraphics::Uniform
{
    DirectX::XMFLOAT4 Turn, Effect, Tint, Marks, Extra, Shape, Details, Style;
    DirectX::XMFLOAT4 Colors[4], Decals[5], Paint, Pattern, Bounds, Maps, Inputs;
    DirectX::XMFLOAT4 Stage, Region, Weave[15], Textile[13];
};

struct CGraphics::PreviewPass
{
    float fYaw, fPitch;
    bool bHands, bAttachment;
};

struct CGraphics::Material
{
    bool bHighResolution, bPearl, bOverrideMask, bExclude;
    string sPrint;
    ID3D11ShaderResourceView *pObjectNormal;
};
