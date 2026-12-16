#include "Render/Graphics.h"
#include "Render/RenderSupport.h"
#include <DirectXMath.h>
#include <initializer_list>

using RenderSupport::Reader;
using RenderSupport::SkinMatrices;
using namespace DirectX;

namespace
{
void PoseForearms(SkinMatrices &skin, std::span<BYTE> landmarks)
{
    auto position = [&](int joint) {
        Reader points{landmarks.subspan(joint * 12)};
        auto point = points.Next<XMFLOAT3>();
        return XMLoadFloat3(&point);
    };
    auto matrix = [&](int joint) {
        XMFLOAT4X4 m{};
        memcpy(&m, skin.data() + joint * 12, 48);
        m._44 = 1;
        return XMMatrixTranspose(XMLoadFloat4x4(&m));
    };
    auto basis = [](XMMATRIX m) {
        m.r[0] = XMVector3Normalize(m.r[0]);
        m.r[2] = XMVector3Normalize(XMVector3Cross(m.r[0], m.r[1]));
        m.r[1] = XMVector3Cross(m.r[2], m.r[0]);
        m.r[3] = XMVectorSet(0, 0, 0, 1);
        return m;
    };
    auto split = [&](int joint, int first) {
        auto wrist = position(joint + 1);
        auto axis = XMVector3Normalize(wrist - position(joint));
        auto arm = matrix(joint);
        auto relative = basis(matrix(joint + 1)) * XMMatrixTranspose(basis(arm));
        auto q = XMQuaternionRotationMatrix(relative);
        float spin = XMVectorGetX(XMVector3Dot(axis, q)), w = XMVectorGetW(q);
        if (w < 0)
        {
            spin = -spin;
            w = -w;
        }
        float angle = 2 * atan2f(spin, w);
        for (int i = 0; i < 2; ++i)
        {
            auto twist = XMMatrixTranslationFromVector(XMVectorNegate(wrist)) * XMMatrixRotationNormal(axis, angle * (i + 1) / 3.f) *
                         XMMatrixTranslationFromVector(wrist);
            XMFLOAT4X4 out;
            XMStoreFloat4x4(&out, XMMatrixTranspose(twist * arm));
            memcpy(skin.data() + (first + i) * 12, &out, 48);
        }
    };
    split(10, 48);
    split(14, 72);
    split(9, 50);
    split(13, 74);
}

void LiftClosedHand(SkinMatrices &pose, std::span<BYTE> landmarks, float frame)
{
    auto basisY = [&](int bone) {
        const auto *m = pose.data() + 12 * bone;
        return XMVector3Normalize(XMVectorSet(m[1], m[5], m[9], 0));
    };
    float alignment = XMVectorGetX(XMVector3Dot(basisY(15), basisY(55)));
    float t = std::clamp((.82f - alignment) / 1.52f, 0.f, 1.f);
    t *= t * (3 - 2 * t);
    float open = std::clamp(std::min((frame - 14.f) / 14.f, (146.f - frame) / 13.f), 0.f, 1.f);
    t *= .26f + .74f * open * open * (3.f - 2.f * open);
    if (t < .001f) return;

    auto matrix = [&](int bone) {
        XMFLOAT4X4 m{};
        memcpy(&m, pose.data() + 12 * bone, 48);
        m._44 = 1;
        return XMMatrixTranspose(XMLoadFloat4x4(&m));
    };
    Reader reader{landmarks.subspan(14 * 12)};
    auto point = reader.Next<XMFLOAT3>();
    auto elbow = XMVector3TransformCoord(XMLoadFloat3(&point), matrix(14));
    auto lift = XMMatrixRotationX(.119f * t) * XMMatrixRotationY(.103f * t);
    auto delta = XMVectorSet(-.032f * t, .002f * t, 0, 0);
    auto shift = XMMatrixTranslationFromVector(-elbow) * lift * XMMatrixTranslationFromVector(elbow + delta);
    for (int bone = 13; bone <= 75; ++bone)
    {
        if (bone > 15 && bone < 53) continue;
        XMFLOAT4X4 m;
        XMStoreFloat4x4(&m, XMMatrixTranspose(matrix(bone) * shift));
        memcpy(pose.data() + 12 * bone, &m, 48);
    }
}

struct PoseSample
{
    int iPose;
    UINT uFrame;
    float fBlend;
};

void AttachProp(SkinMatrices &from, const CCatalog &catalog, const string &attachment, PoseSample sample)
{
    auto socketKey = "joint/" + attachment;
    if (!catalog.Files.contains(socketKey) && socketKey.ends_with('L')) socketKey.pop_back();
    auto matrix = [&](const string &id) {
        Reader data{catalog.Files.at(id)};
        auto mat = data.Next<XMFLOAT4X4>();
        return XMLoadFloat4x4(&mat);
    };
    Reader header{catalog.Files.at("pose" + std::to_string(sample.iPose)).subspan(4)};
    const auto socket = header.Next<UINT>();
    if (socket >= from.size() / 12) throw std::runtime_error("Invalid pose socket");
    float *at = from.data() + 12 * socket;
    auto pair = "pair/" + std::to_string(sample.iPose) + "/" + attachment;
    auto mix = [&](std::span<BYTE> source, size_t count, size_t joint, float *out) {
        size_t stride = count * 12 * sizeof(float);
        if (source.size() < (sample.uFrame + 2) * stride) throw std::runtime_error("Attachment track mismatch");
        size_t offset = sample.uFrame * stride + joint * 48;
        Reader a{source.subspan(offset)}, b{source.subspan(offset + stride)};
        for (int j = 0; j < 12; ++j)
            out[j] = std::lerp(a.Next<float>(), b.Next<float>(), sample.fBlend);
    };
    if (auto arm = catalog.Files.find("arm/" + std::to_string(sample.iPose)); arm != catalog.Files.end())
    {
        auto bytes = arm->second;
        if (bytes.empty() || bytes.size() <= bytes.front()) throw std::runtime_error("Invalid arm track");
        size_t count = bytes[0];
        for (size_t j = 0; j < count; ++j)
        {
            if (bytes[1 + j] >= from.size() / 12) throw std::runtime_error("Invalid arm joint");
            mix(bytes.subspan(1 + count), count, j, from.data() + 12 * bytes[1 + j]);
        }
    }
    if (auto i = catalog.Files.find(pair); i != catalog.Files.end())
    {
        if (socket + 1 >= from.size() / 12) throw std::runtime_error("Invalid paired pose socket");
        for (int j = 0; j < 2; ++j)
            mix(i->second, 2, j, at + 12 * j);
        return;
    }
    XMFLOAT4X4 transform{};
    memcpy(&transform, at, 12 * sizeof(float));
    transform._44 = 1;
    auto result = XMLoadFloat4x4(&transform) * matrix("offset" + std::to_string(sample.iPose)) * matrix(socketKey);
    XMStoreFloat4x4(&transform, result);
    memcpy(at, &transform, 12 * sizeof(float));
}

SkinMatrices SamplePose(const CCatalog &catalog, int pose, float seconds, const string &attachment)
{
    Reader r{catalog.Files.at("pose" + std::to_string(pose)).subspan(8)};
    auto intro = r.Next<UINT>(), loop = r.Next<UINT>();
    if (loop < 2 || size_t(intro) + loop > r.Bytes.size() / sizeof(SkinMatrices)) throw std::runtime_error("Invalid pose sequence");
    float f = std::max(seconds, 0.f) * 30;
    if (f >= intro) f = intro + fmodf(f - intro, float(loop - 1));
    UINT frame = std::min(UINT(f), intro + loop - 2);
    SkinMatrices from, to;
    auto data = r.Bytes.data() + frame * sizeof(from);
    memcpy(from.data(), data, sizeof(from));
    memcpy(to.data(), data + sizeof(from), sizeof(to));
    float t = f - floorf(f);
    for (size_t i = 0; i < from.size(); i++)
        from[i] = std::lerp(from[i], to[i], t);

    if (intro >= 6 && f > intro - 6 && f < intro)
    {
        memcpy(to.data(), r.Bytes.data() + intro * sizeof(to), sizeof(to));
        float k = (f - intro + 6) / 6;
        for (size_t i = 0; i < from.size(); i++)
            from[i] = std::lerp(from[i], to[i], k * k * (3 - 2 * k));
    }
    if (!attachment.empty()) AttachProp(from, catalog, attachment, {pose, frame, t});
    return from;
}

void PoseHead(SkinMatrices &from, std::span<BYTE> landmarks, int pose)
{
    auto tilt = [&](std::initializer_list<int> joints, int root, float yaw, float pitch, float roll) {
        Reader points{landmarks.subspan(root * 12)};
        auto pivot = points.Next<XMFLOAT3>();
        auto get = [&](int id) {
            XMFLOAT4X4 t{};
            memcpy(&t, from.data() + id * 12, 48);
            t._44 = 1;
            return XMMatrixTranspose(XMLoadFloat4x4(&t));
        };
        auto center = XMVector3TransformCoord(XMLoadFloat3(&pivot), get(root));
        auto r = XMMatrixTranslationFromVector(XMVectorNegate(center)) * XMMatrixRotationRollPitchYaw(pitch, yaw, roll) *
                 XMMatrixTranslationFromVector(center);
        for (int j : joints)
        {
            XMFLOAT4X4 t;
            XMStoreFloat4x4(&t, XMMatrixTranspose(get(j) * r));
            memcpy(from.data() + j * 12, &t, 48);
        }
    };
    float turn = pose == 29 ? -.92f : pose == 31 ? -.46f : -.12f;
    float up = pose == 31 ? -.27f : pose == 6 ? -.19f : -.16f;
    tilt({6, 7, 25, 26, 27, 28, 90}, 6, turn * .42f, up * .42f, .025f);
    tilt({7, 25, 26, 27, 28, 90}, 7, turn * .58f, up * .58f, 0);
}

} // namespace

void CGraphics::Animate(int pose, float seconds, const string &attachment)
{
    auto from = SamplePose(*pCatalog, pose, seconds, attachment);
    if (pose == 6 && Previous.iHeld == 8)
    {
        auto level = SamplePose(*pCatalog, 3, seconds, attachment);
        for (size_t i = 0; i < from.size(); ++i)
            from[i] = std::lerp(from[i], level[i], .395f);
    }
    auto landmarks = pCatalog->Files.at("landmarks");
    if (Previous.iHeld >= 0 && pCatalog->Items[Previous.iModel][0].sKey.starts_with("tm_")) PoseHead(from, landmarks, pose);
    PoseForearms(from, landmarks);
    pContext->UpdateSubresource(pSkin.Get(), 0, nullptr, from.data(), 0, 0);

    Reader bind{landmarks};
    auto transform = [&](int joint, XMFLOAT3 p) {
        auto at = from.data() + joint * 12;
        auto dot = [&](int i) { return at[i] * p.x + at[i + 1] * p.y + at[i + 2] * p.z + at[i + 3]; };
        return XMFLOAT3{dot(0), dot(4), dot(8)};
    };
    auto center = transform(1, {0, 1.08775f, -.07248f});
    float c = cosf(Previous.fYaw), s = sinf(Previous.fYaw);
    for (int i = 0; i < (int)Landmarks.size(); ++i)
    {
        auto p = transform(i, bind.Next<XMFLOAT3>());
        float x = (p.x - center.x * .99f) * .49f, y = .483f - p.y * .49f, z = (center.z * .96f - p.z) * .49f;
        float factor = .62f / (1 + (z * c - x * s) * .22f);
        Landmarks[i] = {(x * c + z * s) * factor, y * factor};
    }
}

void CGraphics::GloveAnimation(float seconds, bool large)
{
    Reader r{pCatalog->Files.at("gloveMotion")};
    UINT intro = r.Next<UINT>(), loop = r.Next<UINT>();
    SkinMatrices pose, next;
    if (!loop || (size_t(intro) + loop) * sizeof(pose) > r.Bytes.size()) throw std::runtime_error("Invalid hand sequence");
    float time = std::max(0.f, seconds) * 30;
    if (time >= intro) time = intro + fmodf(time - intro, float(loop));
    UINT index = std::min(UINT(time), intro + loop - 1);
    UINT after = index + 1 == intro + loop ? intro : index + 1;
    memcpy(pose.data(), r.Bytes.data() + index * sizeof(pose), sizeof(pose));
    memcpy(next.data(), r.Bytes.data() + after * sizeof(next), sizeof(next));
    for (size_t i = 0; i < pose.size(); i++)
        pose[i] = std::lerp(pose[i], next[i], time - index);
    auto landmarks = pCatalog->Files.at("landmarks");
    PoseForearms(pose, landmarks);
    if (large)
    {
        LiftClosedHand(pose, landmarks, time);
        for (size_t i = 0; i < pose.size(); i += 12)
        {
            pose[i + 3] += .005f;
            pose[i + 7] += .015f;
        }
    }
    pContext->UpdateSubresource(pSkin.Get(), 0, nullptr, pose.data(), 0, 0);
    Posed.resize(Positions.size());
    for (size_t i = 0; i < Posed.size(); ++i)
    {
        auto &p = Positions[i];
        auto &skin = Influences[i];
        auto &q = Posed[i];
        q = {};
        float sum = 0;
        for (int j = 0; j < 4; ++j)
        {
            if (!skin[j + 4]) continue;
            if (skin[j] >= 128) throw std::runtime_error("Invalid hand joint");
            const float *m = pose.data() + 12 * skin[j];
            sum += skin[j + 4];
            for (int k = 0; k < 3; k++, m += 4)
                q[k] += (m[0] * p[0] + m[1] * p[1] + m[2] * p[2] + m[3]) * skin[j + 4];
        }
        if (sum > 0)
            for (auto &v : q)
                v /= sum;
    }
}
