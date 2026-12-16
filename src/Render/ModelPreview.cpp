#include "Render/Graphics.h"
#include "Render/PreviewPass.h"
#include "Render/RenderSupport.h"

using RenderSupport::Reader;

static constexpr float DefaultPerspective = .22f;

void CGraphics::DrawPart(const Part &part)
{
    auto ctx = pContext.Get();
    UINT stride = RenderSupport::VertexStride, offset = 0;
    ctx->IASetVertexBuffers(0, 1, part.pVertices.GetAddressOf(), &stride, &offset);
    ctx->IASetIndexBuffer(part.pIndices.Get(), DXGI_FORMAT_R32_UINT, 0);
    ctx->DrawIndexed(part.uCount, 0, 0);
}

void CGraphics::BeginScene(const Surface &subject, bool agent)
{
    auto ctx = pContext.Get();
    float clear[4]{};
    ctx->OMSetRenderTargets(1, pSceneView.GetAddressOf(), pDepth.Get());
    ctx->OMSetDepthStencilState(nullptr, 0);
    ctx->OMSetBlendState(nullptr, nullptr, ~0u);
    ctx->ClearRenderTargetView(pSceneView.Get(), clear);
    ctx->ClearDepthStencilView(pDepth.Get(), D3D11_CLEAR_DEPTH, 1, 0);
    D3D11_VIEWPORT viewport{0, 0, float(uSceneWidth), float(uSceneWidth * 2 / 3), 0, 1};
    ctx->RSSetViewports(1, &viewport);
    ctx->RSSetState(pRaster.Get());
    ctx->IASetInputLayout(pLayout.Get());
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->VSSetShader(pVs.Get(), nullptr, 0);
    ctx->PSSetShader(pPs.Get(), nullptr, 0);
    ctx->PSSetSamplers(0, 1, pSampler.GetAddressOf());
    ctx->VSSetConstantBuffers(0, 1, pUniform.GetAddressOf());
    ctx->PSSetConstantBuffers(0, 1, pUniform.GetAddressOf());
    float y = subject.fYaw, x = subject.fPitch;
    const bool hands = CCatalog::Hands(subject.iModel);
    if (hands || agent)
    {
        Uniform depth{};
        depth.Shape.z = hands ? 5.f : 2.f;
        depth.Region.w = 1;
        depth.Turn = {cosf(y), sinf(y), cosf(x), sinf(x)};
        D3D11_VIEWPORT light{0, 0, 1024, 1024, 0, 1};
        ID3D11ShaderResourceView *nullView = nullptr;
        ctx->PSSetShaderResources(27, 1, &nullView);
        ctx->OMSetRenderTargets(0, nullptr, pSilhouette.Get());
        ctx->ClearDepthStencilView(pSilhouette.Get(), D3D11_CLEAR_DEPTH, 1, 0);
        ctx->VSSetConstantBuffers(1, 1, pSkin.GetAddressOf());
        ctx->UpdateSubresource(pUniform.Get(), 0, nullptr, &depth, 0, 0);
        ctx->RSSetViewports(1, &light);
        ctx->PSSetShader(nullptr, nullptr, 0);
        for (const auto &part : Parts)
            DrawPart(part);
        ctx->OMSetRenderTargets(1, pSceneView.GetAddressOf(), pDepth.Get());
        ctx->RSSetViewports(1, &viewport);
        ctx->PSSetShader(pPs.Get(), nullptr, 0);
        ctx->PSSetShaderResources(27, 1, pShadow.GetAddressOf());
        ctx->PSSetSamplers(1, 1, pCompare.GetAddressOf());
    }
}

float CGraphics::FitObject(const Surface &item, Uniform &u, bool hands)
{
    float perspective = fHeight < .46f ? .49f : DefaultPerspective;
    if (hands)
    {
        perspective = item.bLarge ? .315f : .8f;
        u.Effect.x = item.bLarge ? 1.326f : 400.f / (480 * .75f);
    }
    float extent = 0;
    for (const auto &p : hands ? Posed : Positions)
    {
        float x1 = p[0] * u.Turn.x + p[2] * u.Turn.y, z1 = p[2] * u.Turn.x - p[0] * u.Turn.y;
        float y1 = p[1] * u.Turn.z - z1 * u.Turn.w, z2 = z1 * u.Turn.z + p[1] * u.Turn.w;
        float limit = std::max(fabsf(x1) / item.fLimitX, 1.5f * fabsf(y1) / item.fLimitY);
        extent = std::max(extent, limit / (1 + perspective * z2));
    }
    if (extent > 0) u.Effect.x = std::min(u.Effect.x, .966f / extent);
    return perspective;
}

void CGraphics::DrawSurface(const Surface &item, const PreviewPass &pass, Layer layer)
{
    auto ctx = pContext.Get();
    const bool attached = layer != Layer::Subject, glove = layer == Layer::Gloves;
    const bool hands = pass.bHands;
    float y = pass.fYaw, x = pass.fPitch;
    const bool agent = CCatalog::Agent(item.iModel);
    auto &finish = pCatalog->Items.at(item.iModel).at(item.iSkin);
    auto &st = item.Stickers;
    Uniform u{};
    u.Turn = {cosf(y), sinf(y), cosf(x), sinf(x)};
    auto tint = ImGui::ColorConvertU32ToFloat4(item.uColor);
    u.Tint = {tint.x, tint.y, tint.z, tint.w};
    ctx->VSSetConstantBuffers(1, 1, pSkin.GetAddressOf());
    float zoom = std::min(1.87f, 1.24f / std::max(.01f, fHeight));
    u.Effect = {zoom, float(item.iSkin), item.fSeed, item.fWear};
    float perspective = agent || attached ? DefaultPerspective : FitObject(item, u, hands);

    u.Marks = {float(st[0]), float(st[1]), float(st[2]), float(st[3])};
    u.Extra = {float(st[4]), 0, float(finish.sPattern != "-"), 0};
    u.Shape = {fWidth, fHeight, agent ? 2.f : 0.f, 0};
    if (attached) u.Shape = {HeldBounds.x, HeldBounds.y, 3.f, 0};
    if (glove) u.Shape = {1.f, 1.f, 4.f, 0};
    if (hands) u.Shape = {1.f, 1.f, 5.f, 0};

    const auto material = BindMaterial(item, finish, u);
    size_t start = glove ? iGloveStart : attached ? iPropStart : 0;
    size_t end = Parts.size();
    if (glove)
        end = iPropStart;
    else if (agent && iGloveStart != iPropStart)
        end = iGloveStart;
    else if (!attached && pass.bAttachment)
        end = iPropStart;

    for (size_t i = start; i < end; ++i)
    {
        auto &part = Parts[i];
        if (agent && i >= iPropStart)
        {
            u.Details.w = 0;
            u.Tint = {};
            u.Style = {};
        }
        bool skip = material.bExclude && i != start;
        bool coat = material.bPearl && !skip;
        u.Region.x = 0;
        string outfit;
        if (agent && item.iModel == 110 && i < 3)
        {
            outfit = string("porcelain/110/") + (i == 1 ? "body/" : i == 2 ? "legs/" : "");
            u.Region.x = float(i + 1);
        }
        u.Details.x = float(part.sNormal != "-");
        u.Details.y = float(material.bOverrideMask || part.sMask != "-");
        u.Shape.w = part.sAo != "-" ? 1.f : 0.f;
        auto fabric = agent ? TextureFor("rough-" + part.sNormal) : nullptr;
        if (agent) u.Details.y = float(fabric != nullptr);
        if (u.Region.x == 1) fabric = TextureFor(outfit + "rough");
        ctx->PSSetShaderResources(17, 1, &fabric);
        auto face = outfit.empty() ? nullptr : TextureFor(outfit + "face");
        ctx->PSSetShaderResources(26, 1, &face);
        auto protectedArea = material.bHighResolution || coat ? nullptr : TextureFor(part.sUnpainted);
        ctx->PSSetShaderResources(16, 1, &protectedArea);
        u.Inputs = {skip ? -1.f : part.fUvSize, float(protectedArea != nullptr), float(part.sRough != "-"), perspective};

        ID3D11ShaderResourceView *tex[5]{};
        tex[0] = TextureFor(part.sBase);
        tex[1] = TextureFor(material.bHighResolution ? "fullColor" : finish.sPattern);
        tex[2] = TextureFor(material.bHighResolution && !skip ? "fullAo" : part.sAo);
        tex[3] = TextureFor(part.sNormal);
        tex[4] = TextureFor(material.bOverrideMask ? "fadeMask" : part.sMask);
        if (!outfit.empty())
        {
            tex[0] = TextureFor(outfit + "color");
            tex[2] = TextureFor(outfit + "ao");
            tex[3] = TextureFor(outfit + "normal");
            u.Shape.w = 1;
            u.Details.x = 1;
            u.Inputs.z = 1;
        }
        if (coat) tex[1] = TextureFor(material.sPrint + "color");
        if (u.Region.z) tex[1] = TextureFor("finish/rubber/pattern");
        if (item.iModel == 18 && finish.bLegacy && pCatalog->Files.contains("model18L"))
        {
            u.Inputs.y = 2;
            tex[2] = TextureFor("finish/rubber/coverage");
            u.Shape.w = 1;
        }
        if (hands && part.fUvSize < 0)
        {
            tex[0] = TextureFor("arm/skin");
            tex[3] = TextureFor("arm/layers");
            u.Details.x = 1;
            u.Shape.w = 0;
        }
        if (material.pObjectNormal && part.fUvSize >= 0)
        {
            tex[3] = material.pObjectNormal;
            u.Details.x = 1;
        }
        ctx->UpdateSubresource(pUniform.Get(), 0, nullptr, &u, 0, 0);
        auto rough = TextureFor(outfit.empty() ? part.sRough : outfit + "metal");
        ctx->PSSetShaderResources(10, 1, &rough);
        ctx->PSSetShaderResources(0, 5, tex);
        DrawPart(part);
    }
}

static bool SameFrame(const Surface &a, const Surface &b)
{
    if (a.iModel != b.iModel || a.iSkin != b.iSkin || a.bLarge != b.bLarge) return false;
    if (a.fYaw != b.fYaw || a.fPitch != b.fPitch) return false;
    if (a.fLimitY != b.fLimitY || a.fLimitX != b.fLimitX) return false;
    if (a.fSeed != b.fSeed || a.fWear != b.fWear || a.Colors != b.Colors || a.uColor != b.uColor) return false;
    if (a.iModelStyle != b.iModelStyle || a.iOverlayStyle != b.iOverlayStyle || a.uOverlay != b.uOverlay) return false;
    auto samePosition = [](ImVec2 x, ImVec2 y) { return x.x == y.x && x.y == y.y; };
    return a.Stickers == b.Stickers && std::ranges::equal(a.Decals, b.Decals, samePosition);
}

ImTextureID CGraphics::Preview(const Surface &subject)
{
    auto &finish = pCatalog->Items.at(subject.iModel).at(subject.iSkin);
    const bool hands = CCatalog::Hands(subject.iModel);
    const char *meshType = hands ? (subject.bLarge ? "gloveView" : "glove") : "model";
    string mesh = meshType + std::to_string(subject.iModel);
    if (finish.bLegacy && pCatalog->Files.contains(mesh + "L")) mesh += "L";
    if (!pCatalog->Files.contains(mesh)) return Image(finish.sIcon);
    const bool agent = CCatalog::Agent(subject.iModel);
    // The glove panel already downsamples the 1536x1024 surface into a 720x480 view.
    ResizeScene(subject.bLarge && iWidth > 1660 ? 2304 : 1536, hands && !subject.bLarge);
    if (!agent && !hands && bRendered && SameFrame(Previous, subject)) return (ImTextureID)pPreview.Get();
    Previous = subject;
    bRendered = true;

    int pose = -1;
    if (agent)
    {
        bool team = pCatalog->Items[subject.iModel][0].sKey.starts_with("tm_");
        pose = subject.iPose >= 0 ? subject.iPose : (team ? 2 : 34);
    }
    string attachment;
    if (agent && subject.iHeld >= 0)
    {
        attachment = "model" + std::to_string(subject.iHeld);
        const auto &heldFinish = pCatalog->Items.at(subject.iHeld).at(subject.iFinish);
        if (heldFinish.bLegacy && pCatalog->Files.contains(attachment + "L")) attachment += "L";
    }
    Mesh(mesh, pose, attachment);
    if (agent) Animate(pose, subject.fTime, attachment);
    if (hands) GloveAnimation(subject.fTime, subject.bLarge);

    BeginScene(subject, agent);
    PreviewPass pass{subject.fYaw, subject.fPitch, hands, !attachment.empty()};
    if (attachment.empty() && iGloveStart == iPropStart)
        DrawSurface(subject, pass, Layer::Subject);
    else
    {
        Surface body = subject;
        body.uColor = 0;
        body.Stickers = {};
        body.fWear = 0;
        DrawSurface(body, pass, Layer::Subject);
    }
    if (iGloveStart != iPropStart)
    {
        Surface gloves{subject.iGlove, subject.iGloveSkin};
        gloves.uColor = subject.uGloveColor;
        gloves.Colors = subject.GloveColors;
        gloves.fSeed = subject.fGloveSeed;
        gloves.fWear = subject.fGloveWear;
        DrawSurface(gloves, pass, Layer::Gloves);
    }
    if (!attachment.empty() || iGloveStart != iPropStart)
    {
        Surface held = subject;
        Reader clip{pCatalog->Files.at("pose" + std::to_string(pose))};
        held.iModel = attachment.empty() ? clip.Next<int>() : subject.iHeld;
        held.iSkin = attachment.empty() ? 0 : subject.iFinish;
        DrawSurface(held, pass, Layer::Held);
    }

    auto ctx = pContext.Get();
    ctx->OMSetRenderTargets(0, nullptr, nullptr);
    if (pSamples) ctx->ResolveSubresource(pScene.Get(), 0, pSamples.Get(), 0, DXGI_FORMAT_R8G8B8A8_UNORM);
    if (Textures.size() > 110) std::erase_if(Textures, [](auto &e) { return e.second.iFrame + 2 < ImGui::GetFrameCount(); });
    return (ImTextureID)pPreview.Get();
}
