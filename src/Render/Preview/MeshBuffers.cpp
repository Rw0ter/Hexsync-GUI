#include "Render/Graphics.h"
#include <cstring>
#include "Render/Device/RenderSupport.h"

ComPtr<ID3D11Buffer> CGraphics::ImmutableBuffer(UINT uFlags, std::span<const BYTE> vBytes) const
{
    D3D11_BUFFER_DESC oBufferDesc{};

    oBufferDesc.ByteWidth = (UINT)vBytes.size();
    oBufferDesc.BindFlags = uFlags;
    oBufferDesc.Usage = D3D11_USAGE_IMMUTABLE;

    D3D11_SUBRESOURCE_DATA oInitialData{vBytes.data(), 0, 0};
    ComPtr<ID3D11Buffer> pBuffer;

    CRenderSupport::Check(pDevice->CreateBuffer(&oBufferDesc, &oInitialData, &pBuffer));

    return pBuffer;
}

void CGraphics::GatherPositions(std::span<const BYTE> vVertices, std::span<const BYTE> vIndices, bool bHands)
{
    vector<bool> vSeen(vVertices.size() / CRenderSupport::uVertexStride);

    for (size_t nOffset = 0; nOffset < vIndices.size(); nOffset += sizeof(UINT))
    {
        UINT uVertexIndex;

        memcpy(&uVertexIndex, vIndices.data() + nOffset, sizeof(uVertexIndex));

        if (uVertexIndex >= vSeen.size())
            throw std::runtime_error("Preview index exceeds vertex count");

        if (vSeen[uVertexIndex])
            continue;

        vSeen[uVertexIndex] = true;

        auto pVertex = vVertices.data() + CRenderSupport::uVertexStride * uVertexIndex;

        memcpy(vPositions.emplace_back().data(), pVertex, 3 * sizeof(float));

        if (bHands)
            memcpy(vInfluences.emplace_back().data(), pVertex + CRenderSupport::uJointOffset, 8);
    }
}

void CGraphics::LoadMesh(const string &sId, int iPose, int iSocket)
{
    CRenderSupport::CReader oReader{pCatalog->mFiles.at(sId)};
    int iPartCount = oReader.Next<int>();

    fWidth = oReader.Next<float>();
    fHeight = oReader.Next<float>();

    auto itSide = pCatalog->mFiles.find("side/" + sId);
    bool bPaired = itSide != pCatalog->mFiles.end();
    size_t nVertexIndex = 0;

    for (int iPart = 0; iPart < iPartCount; ++iPart)
    {
        SPart oPart{};

        oPart.sBase = oReader.Text();
        oPart.sAo = oReader.Text();
        oPart.sNormal = oReader.Text();
        oPart.sMask = oReader.Text();
        oPart.sRough = oReader.Text();
        oPart.sUnpainted = oReader.Text();
        oPart.fUvSize = oReader.Next<float>();

        auto vVertices = oReader.Block();

        if (vVertices.empty() || vVertices.size() % CRenderSupport::uVertexStride)
            throw std::runtime_error("Invalid vertices for " + sId);

        vector<BYTE> vAttachedVertices;

        if (iSocket >= 0)
        {
            vAttachedVertices.assign(vVertices.begin(), vVertices.end());

            for (size_t nOffset = 0; nOffset + CRenderSupport::uJointOffset < vAttachedVertices.size();
                nOffset += CRenderSupport::uVertexStride)
            {
                std::fill_n(vAttachedVertices.begin() + nOffset + CRenderSupport::uJointOffset, 8, BYTE(0));

                if (bPaired && nVertexIndex >= itSide->second.size())
                    throw std::runtime_error("Mismatched display mesh");

                const int iJoint = iSocket + (bPaired ? itSide->second[nVertexIndex++] : 0);

                if (iJoint >= 128)
                    throw std::runtime_error("Invalid display joint for " + sId);

                vAttachedVertices[nOffset + CRenderSupport::uJointOffset] = BYTE(iJoint);
                vAttachedVertices[nOffset + CRenderSupport::uWeightOffset] = 255;
            }

            vVertices = vAttachedVertices;
        }

        oPart.pVertices = ImmutableBuffer(D3D11_BIND_VERTEX_BUFFER, vVertices);

        auto vIndices = oReader.Block();

        if (vIndices.empty() || vIndices.size() % sizeof(UINT))
            throw std::runtime_error("Invalid indices for " + sId);

        if (iPose < 0 && oPart.fUvSize != -2.f)
            GatherPositions(vVertices, vIndices, sId.starts_with("glove"));

        oPart.pIndices = ImmutableBuffer(D3D11_BIND_INDEX_BUFFER, vIndices);
        oPart.uCount = UINT(vIndices.size() / sizeof(UINT));
        vParts.push_back(std::move(oPart));
    }
}

void CGraphics::Mesh(const string &sKey, int iPose, const string &sAttachment)
{
    string sMeshKey = sKey + "/" + std::to_string(iPose) + "/" + sAttachment;

    if (iPose >= 0)
        sMeshKey += "/" + std::to_string(oPrevious.iGlove);

    if (sLast == sMeshKey)
        return;

    vParts.clear();
    vPositions.clear();
    vInfluences.clear();
    LoadMesh(sKey, iPose);
    iGloveStart = vParts.size();

    if (iPose >= 0 && oPrevious.iGlove >= 77 && oPrevious.iGlove < 85)
    {
        auto uHandPartCount = pCatalog->mFiles.at("gloveMask")[oPrevious.iModel];

        if (!uHandPartCount || uHandPartCount > vParts.size())
            throw std::runtime_error("Character hand group missing");

        auto sSkinTexture = uHandPartCount > 1 ? vParts.back().sBase : string{};

        iGloveStart -= uHandPartCount;
        vParts.resize(iGloveStart);
        LoadMesh("glove" + std::to_string(oPrevious.iGlove), iPose);

        if (!sSkinTexture.empty())
            for (size_t nPart = iGloveStart; nPart < vParts.size(); nPart++)
                if (vParts[nPart].fUvSize < 0)
                    vParts[nPart].sBase = sSkinTexture;
    }

    iPropStart = vParts.size();

    if (iPose >= 0)
    {
        CRenderSupport::CReader oPoseHeader{pCatalog->mFiles.at("pose" + std::to_string(iPose))};
        auto uPropModel = oPoseHeader.Next<UINT>();
        auto sModel = sAttachment.empty() ? "model" + std::to_string(uPropModel) : sAttachment;

        LoadMesh(sModel, iPose, oPoseHeader.Next<UINT>());
        vHeldBounds = {fWidth, fHeight};
        fHeight = 1;
        fWidth = .5f;
    }

    sLast = sMeshKey;
}
