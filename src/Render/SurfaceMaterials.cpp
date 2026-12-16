#include "Render/Graphics.h"
#include "Render/PreviewPass.h"
#include "Render/RenderSupport.h"

using DirectX::XMFLOAT4;
using RenderSupport::Reader;

ID3D11ShaderResourceView *CGraphics::BindTextile(const Finish &finish, Uniform &u)
{
    auto ctx = pContext.Get();
    ID3D11ShaderResourceView *cloth[7]{}, *fiber[8]{}, *objectMap{}, *objectNormal{};
    if (auto w = pCatalog->Files.find("weave/" + finish.sKey); w != pCatalog->Files.end())
    {
        Reader data{w->second};
        for (auto &entry : u.Weave)
            entry = data.Next<XMFLOAT4>();
        for (int i = 0; i < 7; i++)
        {
            string key = data.Text();
            if (i >= 3) cloth[i] = TextureFor(key);
        }
        auto packet = pCatalog->Files.find("textile/" + finish.sKey);
        if (packet == pCatalog->Files.end()) throw std::runtime_error("Missing textile: " + finish.sKey);
        Reader layers{packet->second};
        for (int i = 0; i < 12; i++)
            u.Textile[i] = layers.Next<XMFLOAT4>();
        auto readTexture = [&]() {
            string key = layers.Text();
            auto texture = TextureFor(key);
            if (!texture) throw std::runtime_error("Incomplete textile: " + finish.sKey + " " + key);
            return texture;
        };
        objectMap = readTexture();
        cloth[2] = readTexture();
        objectNormal = readTexture();
        for (auto &part : fiber)
            part = readTexture();
        u.Textile[12] = layers.Next<XMFLOAT4>();
        cloth[0] = readTexture();
        cloth[1] = readTexture();
    }
    ctx->PSSetShaderResources(19, 7, cloth);
    ctx->PSSetShaderResources(28, 8, fiber);
    ctx->PSSetShaderResources(36, 1, &objectMap);
    return objectNormal;
}

void CGraphics::SetPalette(const Surface &item, const string &key, Uniform &u, bool blade, bool overrideMask)
{
    auto palette = pCatalog->Files.find("paint/" + key);
    u.Details.z = u.Bounds.w;
    bool gamma = key.contains("gamma_doppler") || key.contains("emerald_marbleized");
    bool fade = key.starts_with("aa_fade") || key == "aa_awp_fade";
    bool gem = key.contains("marbleized") || key.starts_with("am_doppler") || key.contains("marble_fade");
    u.Extra.y = gamma ? 1.f : 0.f;
    if (gamma)
        u.Extra.w = float(key.contains("emerald"));
    else if (fade)
        u.Extra.w = 3.f;
    else
        u.Extra.w = gem ? 2.f : 0.f;

    if (palette != pCatalog->Files.end())
    {
        auto bytes = palette->second;
        u.Details.z = bytes[0];
        for (int i = 0; i < 4; i++)
            u.Colors[i] = {bytes[i * 3 + 1] / 255.f, bytes[i * 3 + 2] / 255.f, bytes[i * 3 + 3] / 255.f, 1};
    }
    for (int j = 0; j < 8; ++j)
    {
        if (!item.Colors[j]) continue;
        auto c = ImGui::ColorConvertU32ToFloat4(item.Colors[j]);
        if (u.Weave[13].x > 0)
        {
            u.Weave[j].x = c.x;
            u.Weave[j].y = c.y;
            u.Weave[j].z = c.z;
        }
        else if (j < 4)
            u.Colors[j] = {c.x, c.y, c.z, 1};
    }

    if (fade)
    {
        bool reverse = key.starts_with("aa_fade_metallic") || key == "aa_fade_red_blue" || blade;
        u.Bounds.z = reverse ? -1.f : overrideMask ? 2.f : 1.f;
        if (key == "aa_fade_red_blue") u.Bounds.z = -2;
        u.Details.z = 5;
    }
}

CGraphics::Material CGraphics::BindMaterial(const Surface &item, const Finish &finish, Uniform &u)
{
    auto ctx = pContext.Get();
    const bool agent = CCatalog::Agent(item.iModel);
    const auto &key = finish.sKey;
    const auto &st = item.Stickers;
    ID3D11ShaderResourceView *custom[4]{};
    auto params = pCatalog->Files.find("params/" + key);
    if (params != pCatalog->Files.end())
    {
        Reader r{params->second};
        u.Paint = r.Next<XMFLOAT4>();
        u.Pattern = r.Next<XMFLOAT4>();
        u.Bounds = r.Next<XMFLOAT4>();
        for (auto &slot : custom)
            slot = TextureFor(r.Text());
        u.Maps = {float(custom[0] != nullptr), float(custom[1] != nullptr), float(custom[2] != nullptr), float(custom[3] != nullptr)};
    }
    if (key == "cu_ak47_rubber")
    {
        u.Region.z = 1;
        u.Maps = {};
        custom[0] = TextureFor("finish/rubber/rough");
        custom[1] = TextureFor("finish/rubber/wear");
    }
    bool highResolution = key == "cu_ssg08_scorpion";
    if (highResolution)
    {
        custom[2] = TextureFor("fullNormal");
        custom[3] = nullptr;
        u.Maps.z = 1;
        u.Maps.w = 0;
    }
    string print = "porcelain/" + key + "/";
    bool pearl = pCatalog->Files.contains(print + "color");
    if (pearl)
    {
        custom[0] = TextureFor(print + "rough");
        custom[1] = nullptr;
        custom[2] = TextureFor(print + "normal");
        custom[3] = TextureFor(print + "mask");
        u.Maps = {float(custom[0] != nullptr), 0, 1, 0};
        u.Region.y = key == "awp_printstream" ? 2.f : 1.f;
    }
    auto objectNormal = BindTextile(finish, u);
    ctx->PSSetShaderResources(12, 4, custom);

    bool blade = item.iModel == 22 || (item.iModel >= 56 && item.iModel <= 76);
    bool overrideMask = key == "aa_fade_m4a1s";
    SetPalette(item, key, u, blade, overrideMask);
    u.Details.w = float(item.iModelStyle);
    if (agent && item.iModelStyle == 6) u.Effect.z = item.fTime;
    auto overlay = ImGui::ColorConvertU32ToFloat4(item.uOverlay);
    u.Style = {overlay.x, overlay.y, overlay.z, float(item.iOverlayStyle)};

    ID3D11ShaderResourceView *images[5]{};
    for (int i = 0; i < 5; i++)
    {
        u.Decals[i] = {item.Decals[i].x, item.Decals[i].y, 0, 0};
        if (st[i] > 0) images[i] = TextureFor("decal" + std::to_string(st[i] - 1));
    }
    ctx->PSSetShaderResources(5, 5, images);

    int scene = agent ? 1 : (CCatalog::Hands(item.iModel) ? 2 : 0);
    ctx->PSSetShaderResources(11, 1, Probes[scene].GetAddressOf());
    auto satin = blade ? TextureFor("satin" + std::to_string(item.iModel)) : nullptr;
    ctx->PSSetShaderResources(18, 1, &satin);
    u.Stage = {float(blade), float(satin != nullptr), float(highResolution), float(key.contains("sapphire"))};
    bool exclude = finish.bLegacy && pCatalog->Files.contains("exclude/" + key);
    return {highResolution, pearl, overrideMask, exclude, print, objectNormal};
}
