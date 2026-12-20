#include "Render/Graphics.h"
#include "Render/Device/RenderSupport.h"
#include <wincodec.h>

void CGraphics::STexture::FindBounds(const vector<unsigned> &vPixels, UINT uWidth, UINT uHeight)
{
    UINT uLeft = uWidth, uTop = uHeight, uRight = 0, uBottom = 0;

    for (UINT uY = 0; uY < uHeight; ++uY)
        for (UINT uX = 0; uX < uWidth; ++uX)
        {
            if ((vPixels[uY * uWidth + uX] >> 24) < 50)
                continue;

            uLeft = std::min(uLeft, uX);
            uRight = std::max(uRight, uX + 1);
            uTop = std::min(uTop, uY);
            uBottom = std::max(uBottom, uY + 1);
        }

    if (uRight > uLeft && uBottom > uTop)
    {
        vSpan = {float(uRight - uLeft), float(uBottom - uTop)};
        vArt = {float(uLeft) / uWidth, float(uTop) / uHeight, float(uRight) / uWidth, float(uBottom) / uHeight};
    }
}

void CGraphics::STexture::InvertBadge(vector<unsigned> &vPixels, UINT uWidth, UINT uHeight)
{
    for (UINT uY = 0; uY < uHeight; ++uY)
        for (UINT uX = 0; uX < uWidth; ++uX)
        {
            auto &uColor = vPixels[uY * uWidth + uX];
            float fOffsetX = uX + .5f - uWidth * .5f, fOffsetY = uY + .5f - uHeight * .5f;
            float fCoverage = clamp(uWidth * .5f - sqrtf(fOffsetX * fOffsetX + fOffsetY * fOffsetY), 0.f, 1.f);

            uColor = 0xffffff | (UINT((255 - (uColor >> 24)) * fCoverage) << 24);
        }
}

ID3D11ShaderResourceView *CGraphics::TextureFor(const string &sKey)
{
    if (sKey.empty() || sKey == "-")
        return nullptr;

    const int iCurrentFrame = ImGui::GetFrameCount();

    if (auto itEntry = mTextures.find(sKey); itEntry != mTextures.end() && itEntry->second.pView)
    {
        itEntry->second.iFrame = iCurrentFrame;

        return itEntry->second.pView.Get();
    }

    bool bAvatar = sKey.starts_with("avatar/");
    auto nHeightSeparator = sKey.starts_with("esp/") ? sKey.find('@') : string::npos;
    auto itFile = bAvatar ? pCatalog->mFiles.find("avatar")
                          : pCatalog->mFiles.find(nHeightSeparator == string::npos ? sKey : sKey.substr(0, nHeightSeparator));

    if (itFile == pCatalog->mFiles.end())
        return nullptr;

    auto &oCached = mTextures[sKey];

    oCached.iFrame = iCurrentFrame;

    auto vImageBytes = itFile->second;
    ComPtr<IWICImagingFactory> pFactory;

    CRenderSupport::Check(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pFactory)));

    ComPtr<IWICStream> pStream;

    CRenderSupport::Check(pFactory->CreateStream(&pStream));
    CRenderSupport::Check(pStream->InitializeFromMemory(vImageBytes.data(), (DWORD)vImageBytes.size()));

    ComPtr<IWICBitmapDecoder> pDecoder;

    CRenderSupport::Check(pFactory->CreateDecoderFromStream(pStream.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &pDecoder));

    ComPtr<IWICBitmapFrameDecode> pBitmapFrame;

    CRenderSupport::Check(pDecoder->GetFrame(0, &pBitmapFrame));

    ComPtr<IWICFormatConverter> pConverter;

    CRenderSupport::Check(pFactory->CreateFormatConverter(&pConverter));

    ComPtr<IWICBitmapScaler> pScaler;

    if (bAvatar || nHeightSeparator != string::npos)
    {
        CRenderSupport::Check(pFactory->CreateBitmapScaler(&pScaler));

        UINT uWidth{}, uHeight{};

        CRenderSupport::Check(pBitmapFrame->GetSize(&uWidth, &uHeight));

        UINT uTargetHeight = bAvatar ? clamp(std::stoi(sKey.substr(7)), 16, 192) : std::stoi(sKey.substr(nHeightSeparator + 1));
        UINT uTargetWidth = bAvatar ? uTargetHeight : MulDiv(uWidth, uTargetHeight, std::max(1u, uHeight));

        CRenderSupport::Check(pScaler->Initialize(pBitmapFrame.Get(), uTargetWidth, uTargetHeight, WICBitmapInterpolationModeFant));
    }

    auto pSource = pScaler ? static_cast<IWICBitmapSource *>(pScaler.Get()) : pBitmapFrame.Get();
    const auto oFormat = GUID_WICPixelFormat32bppRGBA;

    CRenderSupport::Check(
        pConverter->Initialize(pSource, oFormat, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom));

    D3D11_TEXTURE2D_DESC oTextureDesc{};

    CRenderSupport::Check(pConverter->GetSize(&oTextureDesc.Width, &oTextureDesc.Height));

    vector<unsigned> vPixels(oTextureDesc.Width * oTextureDesc.Height);

    CRenderSupport::Check(
        pConverter->CopyPixels(nullptr, oTextureDesc.Width * 4, (UINT)vPixels.size() * 4, (BYTE *)vPixels.data()));

    if (nHeightSeparator != string::npos)
        for (auto &uPixel : vPixels)
            uPixel |= 0xffffff;

    if (oTextureDesc.Width <= 512 && oTextureDesc.Height <= 512)
        oCached.FindBounds(vPixels, oTextureDesc.Width, oTextureDesc.Height);

    if (sKey == "detach")
        STexture::InvertBadge(vPixels, oTextureDesc.Width, oTextureDesc.Height);

    oTextureDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    oTextureDesc.ArraySize = 1;
    oTextureDesc.SampleDesc.Count = 1;
    oTextureDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
    oTextureDesc.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;

    ComPtr<ID3D11Texture2D> pTexture;

    CRenderSupport::Check(pDevice->CreateTexture2D(&oTextureDesc, nullptr, &pTexture));
    pContext->UpdateSubresource(pTexture.Get(), 0, nullptr, vPixels.data(), oTextureDesc.Width * 4, 0);
    CRenderSupport::Check(pDevice->CreateShaderResourceView(pTexture.Get(), nullptr, &oCached.pView));
    pContext->GenerateMips(oCached.pView.Get());

    return oCached.pView.Get();
}
