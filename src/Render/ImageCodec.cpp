#include "Render/Graphics.h"
#include "Render/RenderSupport.h"
#include <wincodec.h>

using RenderSupport::Check;

static ComPtr<IWICImagingFactory> Imaging()
{
    ComPtr<IWICImagingFactory> factory;
    Check(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory)));
    return factory;
}

void CGraphics::Texture::FindBounds(const vector<unsigned> &pixels, UINT width, UINT height)
{
    UINT left = width, top = height, right = 0, bottom = 0;
    for (UINT y = 0; y < height; ++y)
        for (UINT x = 0; x < width; ++x)
        {
            if ((pixels[y * width + x] >> 24) < 50) continue;
            left = std::min(left, x);
            right = std::max(right, x + 1);
            top = std::min(top, y);
            bottom = std::max(bottom, y + 1);
        }
    if (right > left && bottom > top)
    {
        Span = {float(right - left), float(bottom - top)};
        Art = {float(left) / width, float(top) / height, float(right) / width, float(bottom) / height};
    }
}

static void InvertBadge(vector<unsigned> &pixels, UINT width, UINT height)
{
    for (UINT y = 0; y < height; ++y)
        for (UINT x = 0; x < width; ++x)
        {
            auto &color = pixels[y * width + x];
            float a = x + .5f - width * .5f, b = y + .5f - height * .5f;
            float circle = clamp(width * .5f - sqrtf(a * a + b * b), 0.f, 1.f);
            color = 0xffffff | (UINT((255 - (color >> 24)) * circle) << 24);
        }
}

ID3D11ShaderResourceView *CGraphics::TextureFor(const string &key)
{
    if (key.empty() || key == "-") return nullptr;
    const int current = ImGui::GetFrameCount();
    if (auto it = Textures.find(key); it != Textures.end() && it->second.pView)
    {
        it->second.iFrame = current;
        return it->second.pView.Get();
    }
    bool avatar = key.starts_with("avatar/");
    auto at = key.starts_with("esp/") ? key.find('@') : string::npos;
    auto file = avatar ? pCatalog->Files.find("avatar") : pCatalog->Files.find(at == string::npos ? key : key.substr(0, at));
    if (file == pCatalog->Files.end()) return nullptr;
    auto &cached = Textures[key];
    cached.iFrame = current;
    auto data = file->second;
    auto factory = Imaging();
    ComPtr<IWICStream> stream;
    Check(factory->CreateStream(&stream));
    Check(stream->InitializeFromMemory(data.data(), (DWORD)data.size()));
    ComPtr<IWICBitmapDecoder> decoder;
    Check(factory->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &decoder));
    ComPtr<IWICBitmapFrameDecode> frame;
    Check(decoder->GetFrame(0, &frame));
    ComPtr<IWICFormatConverter> converter;
    Check(factory->CreateFormatConverter(&converter));
    ComPtr<IWICBitmapScaler> scaled;
    if (avatar || at != string::npos)
    {
        Check(factory->CreateBitmapScaler(&scaled));
        UINT width{}, height{};
        Check(frame->GetSize(&width, &height));
        UINT side = avatar ? clamp(std::stoi(key.substr(7)), 16, 192) : std::stoi(key.substr(at + 1));
        UINT target = avatar ? side : MulDiv(width, side, std::max(1u, height));
        Check(scaled->Initialize(frame.Get(), target, side, WICBitmapInterpolationModeFant));
    }
    auto source = scaled ? static_cast<IWICBitmapSource *>(scaled.Get()) : frame.Get();
    const auto format = GUID_WICPixelFormat32bppRGBA;
    Check(converter->Initialize(source, format, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom));
    D3D11_TEXTURE2D_DESC desc{};
    Check(converter->GetSize(&desc.Width, &desc.Height));
    vector<unsigned> pixels(desc.Width * desc.Height);
    Check(converter->CopyPixels(nullptr, desc.Width * 4, (UINT)pixels.size() * 4, (BYTE *)pixels.data()));
    if (at != string::npos)
        for (auto &pixel : pixels)
            pixel |= 0xffffff;
    if (desc.Width <= 512 && desc.Height <= 512) cached.FindBounds(pixels, desc.Width, desc.Height);
    if (key == "detach") InvertBadge(pixels, desc.Width, desc.Height);

    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.ArraySize = 1;
    desc.SampleDesc.Count = 1;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
    desc.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
    ComPtr<ID3D11Texture2D> texture;
    Check(pDevice->CreateTexture2D(&desc, nullptr, &texture));
    pContext->UpdateSubresource(texture.Get(), 0, nullptr, pixels.data(), desc.Width * 4, 0);
    Check(pDevice->CreateShaderResourceView(texture.Get(), nullptr, &cached.pView));
    pContext->GenerateMips(cached.pView.Get());
    return cached.pView.Get();
}
