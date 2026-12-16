#include "Render/Graphics.h"
#include "Render/RenderSupport.h"

using RenderSupport::Check;
using RenderSupport::JointOffset;
using RenderSupport::Reader;
using RenderSupport::VertexStride;

static ComPtr<ID3D11Buffer> ImmutableBuffer(ID3D11Device *device, UINT flags, std::span<const BYTE> bytes)
{
    D3D11_BUFFER_DESC desc{};
    desc.ByteWidth = (UINT)bytes.size();
    desc.BindFlags = flags;
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    D3D11_SUBRESOURCE_DATA data{bytes.data(), 0, 0};
    ComPtr<ID3D11Buffer> buffer;
    Check(device->CreateBuffer(&desc, &data, &buffer));
    return buffer;
}

void CGraphics::GatherPositions(std::span<const BYTE> vertices, std::span<const BYTE> indices, bool hands)
{
    vector<bool> seen(vertices.size() / VertexStride);
    for (size_t offset = 0; offset < indices.size(); offset += sizeof(UINT))
    {
        UINT index;
        memcpy(&index, indices.data() + offset, sizeof(index));
        if (index >= seen.size()) throw std::runtime_error("Preview index exceeds vertex count");
        if (seen[index]) continue;
        seen[index] = true;
        auto vertex = vertices.data() + VertexStride * index;
        memcpy(Positions.emplace_back().data(), vertex, 3 * sizeof(float));
        if (hands) memcpy(Influences.emplace_back().data(), vertex + JointOffset, 8);
    }
}

void CGraphics::LoadMesh(const string &id, int pose, int socket)
{
    Reader reader{pCatalog->Files.at(id)};
    int count = reader.Next<int>();
    fWidth = reader.Next<float>();
    fHeight = reader.Next<float>();
    auto side = pCatalog->Files.find("side/" + id);
    bool paired = side != pCatalog->Files.end();
    size_t vertex = 0;
    for (int i = 0; i < count; ++i)
    {
        Part part{};
        part.sBase = reader.Text();
        part.sAo = reader.Text();
        part.sNormal = reader.Text();
        part.sMask = reader.Text();
        part.sRough = reader.Text();
        part.sUnpainted = reader.Text();
        part.fUvSize = reader.Next<float>();

        auto vertices = reader.Block();
        if (vertices.empty() || vertices.size() % VertexStride) throw std::runtime_error("Invalid vertices for " + id);
        vector<BYTE> attached;
        if (socket >= 0)
        {
            attached.assign(vertices.begin(), vertices.end());
            for (size_t offset = 0; offset + JointOffset < attached.size(); offset += VertexStride)
            {
                std::fill_n(attached.begin() + offset + JointOffset, 8, BYTE(0));
                if (paired && vertex >= side->second.size()) throw std::runtime_error("Mismatched display mesh");
                const int joint = socket + (paired ? side->second[vertex++] : 0);
                if (joint >= 128) throw std::runtime_error("Invalid display joint for " + id);
                attached[offset + JointOffset] = BYTE(joint);
                attached[offset + RenderSupport::WeightOffset] = 255;
            }
            vertices = attached;
        }
        part.pVertices = ImmutableBuffer(pDevice.Get(), D3D11_BIND_VERTEX_BUFFER, vertices);
        auto indices = reader.Block();
        if (indices.empty() || indices.size() % sizeof(UINT)) throw std::runtime_error("Invalid indices for " + id);
        if (pose < 0 && part.fUvSize != -2.f) GatherPositions(vertices, indices, id.starts_with("glove"));
        part.pIndices = ImmutableBuffer(pDevice.Get(), D3D11_BIND_INDEX_BUFFER, indices);
        part.uCount = UINT(indices.size() / sizeof(UINT));
        Parts.push_back(std::move(part));
    }
}

void CGraphics::Mesh(const string &key, int pose, const string &attachment)
{
    string cache = key + "/" + std::to_string(pose) + "/" + attachment;
    if (pose >= 0) cache += "/" + std::to_string(Previous.iGlove);
    if (sLast == cache) return;
    Parts.clear();
    Positions.clear();
    Influences.clear();
    LoadMesh(key, pose);
    iGloveStart = Parts.size();
    if (pose >= 0 && Previous.iGlove >= 77 && Previous.iGlove < 85)
    {
        auto remove = pCatalog->Files.at("gloveMask")[Previous.iModel];
        if (!remove || remove > Parts.size()) throw std::runtime_error("Character hand group missing");
        auto skin = remove > 1 ? Parts.back().sBase : string{};
        iGloveStart -= remove;
        Parts.resize(iGloveStart);
        LoadMesh("glove" + std::to_string(Previous.iGlove), pose);
        if (!skin.empty())
            for (size_t i = iGloveStart; i < Parts.size(); i++)
                if (Parts[i].fUvSize < 0) Parts[i].sBase = skin;
    }
    iPropStart = Parts.size();
    if (pose >= 0)
    {
        Reader clip{pCatalog->Files.at("pose" + std::to_string(pose))};
        auto prop = clip.Next<UINT>();
        auto model = attachment.empty() ? "model" + std::to_string(prop) : attachment;
        LoadMesh(model, pose, clip.Next<UINT>());
        HeldBounds = {fWidth, fHeight};
        fHeight = 1;
        fWidth = .5f;
    }
    sLast = cache;
}
