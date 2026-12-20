#include "Render/Graphics.h"
#include <cstring>
#include "Render/Device/RenderSupport.h"
#include <DirectXMath.h>
#include <initializer_list>

class CPreviewPose final
{
    const CCatalog &oCatalog;
    std::span<BYTE> vALandmarks;

  public:
    explicit CPreviewPose(const CCatalog &oSource) : oCatalog(oSource), vALandmarks(oSource.mFiles.at("landmarks"))
    {
    }

    std::span<BYTE> Landmarks() const noexcept
    {
        return vALandmarks;
    }

    void PoseForearms(CRenderSupport::SkinMatrices &arrSkin) const
    {
        auto fnJointPosition = [&](int iJoint)
        {
            CRenderSupport::CReader oLandmarkReader{vALandmarks.subspan(iJoint * 12)};
            auto vPoint = oLandmarkReader.Next<DirectX::XMFLOAT3>();

            return DirectX::XMLoadFloat3(&vPoint);
        };

        auto fnJointMatrix = [&](int iJoint)
        {
            DirectX::XMFLOAT4X4 oJointMatrix{};

            memcpy(&oJointMatrix, arrSkin.data() + iJoint * 12, 48);
            oJointMatrix._44 = 1;

            return DirectX::XMMatrixTranspose(DirectX::XMLoadFloat4x4(&oJointMatrix));
        };

        auto fnOrthonormalize = [](DirectX::XMMATRIX oBasis)
        {
            oBasis.r[0] = DirectX::XMVector3Normalize(oBasis.r[0]);
            oBasis.r[2] = DirectX::XMVector3Normalize(DirectX::XMVector3Cross(oBasis.r[0], oBasis.r[1]));
            oBasis.r[1] = DirectX::XMVector3Cross(oBasis.r[2], oBasis.r[0]);
            oBasis.r[3] = DirectX::XMVectorSet(0, 0, 0, 1);

            return oBasis;
        };

        auto fnSplitTwist = [&](int iJoint, int iFirstTwistJoint)
        {
            auto vWristPosition = fnJointPosition(iJoint + 1);
            auto vTwistAxis = DirectX::XMVector3Normalize(DirectX::XMVectorSubtract(vWristPosition, fnJointPosition(iJoint)));
            auto oArmMatrix = fnJointMatrix(iJoint);
            auto oRelativeRotation =
                fnOrthonormalize(fnJointMatrix(iJoint + 1)) * DirectX::XMMatrixTranspose(fnOrthonormalize(oArmMatrix));
            auto vRotationQuaternion = DirectX::XMQuaternionRotationMatrix(oRelativeRotation);
            float fTwistProjection = DirectX::XMVectorGetX(DirectX::XMVector3Dot(vTwistAxis, vRotationQuaternion)),
                  fQuaternionW = DirectX::XMVectorGetW(vRotationQuaternion);

            if (fQuaternionW < 0)
            {
                fTwistProjection = -fTwistProjection;
                fQuaternionW = -fQuaternionW;
            }

            float fTwistAngle = 2 * atan2f(fTwistProjection, fQuaternionW);

            for (int iSegment = 0; iSegment < 2; ++iSegment)
            {
                auto oTwistMatrix = DirectX::XMMatrixTranslationFromVector(DirectX::XMVectorNegate(vWristPosition)) *
                                    DirectX::XMMatrixRotationNormal(vTwistAxis, fTwistAngle * (iSegment + 1) / 3.f) *
                                    DirectX::XMMatrixTranslationFromVector(vWristPosition);
                DirectX::XMFLOAT4X4 oTwistedJoint;

                DirectX::XMStoreFloat4x4(&oTwistedJoint, DirectX::XMMatrixTranspose(oTwistMatrix * oArmMatrix));
                memcpy(arrSkin.data() + (iFirstTwistJoint + iSegment) * 12, &oTwistedJoint, 48);
            }
        };

        fnSplitTwist(10, 48);
        fnSplitTwist(14, 72);
        fnSplitTwist(9, 50);
        fnSplitTwist(13, 74);
    }

    void LiftClosedHand(CRenderSupport::SkinMatrices &arrPose, float fFrame) const
    {
        auto fnBasisY = [&](int iBone)
        {
            const auto *pBoneMatrix = arrPose.data() + 12 * iBone;

            return DirectX::XMVector3Normalize(DirectX::XMVectorSet(pBoneMatrix[1], pBoneMatrix[5], pBoneMatrix[9], 0));
        };

        float fAlignment = DirectX::XMVectorGetX(DirectX::XMVector3Dot(fnBasisY(15), fnBasisY(55)));
        float fLiftWeight = std::clamp((.82f - fAlignment) / 1.52f, 0.f, 1.f);

        fLiftWeight *= fLiftWeight * (3 - 2 * fLiftWeight);

        float fOpenWeight = std::clamp(std::min((fFrame - 14.f) / 14.f, (146.f - fFrame) / 13.f), 0.f, 1.f);

        fLiftWeight *= .26f + .74f * fOpenWeight * fOpenWeight * (3.f - 2.f * fOpenWeight);

        if (fLiftWeight < .001f)
            return;

        auto fnBoneMatrix = [&](int iBone)
        {
            DirectX::XMFLOAT4X4 oBoneMatrix{};

            memcpy(&oBoneMatrix, arrPose.data() + 12 * iBone, 48);
            oBoneMatrix._44 = 1;

            return DirectX::XMMatrixTranspose(DirectX::XMLoadFloat4x4(&oBoneMatrix));
        };

        CRenderSupport::CReader oLandmarkReader{vALandmarks.subspan(14 * 12)};
        auto vElbowPosition = oLandmarkReader.Next<DirectX::XMFLOAT3>();
        auto vElbowPivot = DirectX::XMVector3TransformCoord(DirectX::XMLoadFloat3(&vElbowPosition), fnBoneMatrix(14));
        auto oLiftRotation = DirectX::XMMatrixRotationX(.119f * fLiftWeight) * DirectX::XMMatrixRotationY(.103f * fLiftWeight);
        auto vLiftOffset = DirectX::XMVectorSet(-.032f * fLiftWeight, .002f * fLiftWeight, 0, 0);
        auto oLiftTransform = DirectX::XMMatrixTranslationFromVector(DirectX::XMVectorNegate(vElbowPivot)) * oLiftRotation *
                              DirectX::XMMatrixTranslationFromVector(DirectX::XMVectorAdd(vElbowPivot, vLiftOffset));

        for (int iBone = 13; iBone <= 75; ++iBone)
        {
            if (iBone > 15 && iBone < 53)
                continue;

            DirectX::XMFLOAT4X4 oBoneMatrix;

            DirectX::XMStoreFloat4x4(&oBoneMatrix, DirectX::XMMatrixTranspose(fnBoneMatrix(iBone) * oLiftTransform));
            memcpy(arrPose.data() + 12 * iBone, &oBoneMatrix, 48);
        }
    }

  private:
    struct CPoseSample
    {
        int iPose;
        UINT uFrame;
        float fBlend;
    };

    void AttachProp(CRenderSupport::SkinMatrices &arrPose, const string &sAttachment, CPoseSample oSample) const
    {
        auto sSocketKey = "joint/" + sAttachment;

        if (!oCatalog.mFiles.contains(sSocketKey) && sSocketKey.ends_with('L'))
            sSocketKey.pop_back();

        auto fnLoadMatrix = [&](const string &sId)
        {
            CRenderSupport::CReader oMatrixReader{oCatalog.mFiles.at(sId)};
            auto oMatrix = oMatrixReader.Next<DirectX::XMFLOAT4X4>();

            return DirectX::XMLoadFloat4x4(&oMatrix);
        };

        CRenderSupport::CReader oPoseHeader{oCatalog.mFiles.at("pose" + std::to_string(oSample.iPose)).subspan(4)};
        const auto uSocket = oPoseHeader.Next<UINT>();

        if (uSocket >= arrPose.size() / 12)
            throw std::runtime_error("Invalid pose socket");

        float *pSocketMatrix = arrPose.data() + 12 * uSocket;
        auto sPairKey = "pair/" + std::to_string(oSample.iPose) + "/" + sAttachment;

        auto fnInterpolateJoint = [&](std::span<BYTE> vSource, size_t nJointCount, size_t nJoint, float *pJointMatrix)
        {
            size_t nFrameBytes = nJointCount * 12 * sizeof(float);

            if (vSource.size() < (oSample.uFrame + 2) * nFrameBytes)
                throw std::runtime_error("Attachment track mismatch");

            size_t nJointOffset = oSample.uFrame * nFrameBytes + nJoint * 48;
            CRenderSupport::CReader oCurrentFrame{vSource.subspan(nJointOffset)},
                oNextFrame{vSource.subspan(nJointOffset + nFrameBytes)};

            for (int iElement = 0; iElement < 12; ++iElement)
                pJointMatrix[iElement] = std::lerp(oCurrentFrame.Next<float>(), oNextFrame.Next<float>(), oSample.fBlend);
        };

        if (auto itArm = oCatalog.mFiles.find("arm/" + std::to_string(oSample.iPose)); itArm != oCatalog.mFiles.end())
        {
            auto vBytes = itArm->second;

            if (vBytes.empty() || vBytes.size() <= vBytes.front())
                throw std::runtime_error("Invalid arm track");

            size_t nJointCount = vBytes[0];

            for (size_t nJoint = 0; nJoint < nJointCount; ++nJoint)
            {
                if (vBytes[1 + nJoint] >= arrPose.size() / 12)
                    throw std::runtime_error("Invalid arm joint");

                fnInterpolateJoint(vBytes.subspan(1 + nJointCount), nJointCount, nJoint, arrPose.data() + 12 * vBytes[1 + nJoint]);
            }
        }

        if (auto itPair = oCatalog.mFiles.find(sPairKey); itPair != oCatalog.mFiles.end())
        {
            if (uSocket + 1 >= arrPose.size() / 12)
                throw std::runtime_error("Invalid paired pose socket");

            for (int iSocket = 0; iSocket < 2; ++iSocket)
                fnInterpolateJoint(itPair->second, 2, iSocket, pSocketMatrix + 12 * iSocket);

            return;
        }

        DirectX::XMFLOAT4X4 oSocketTransform{};

        memcpy(&oSocketTransform, pSocketMatrix, 12 * sizeof(float));
        oSocketTransform._44 = 1;

        auto oAttachmentTransform = DirectX::XMLoadFloat4x4(&oSocketTransform) *
                                    fnLoadMatrix("offset" + std::to_string(oSample.iPose)) * fnLoadMatrix(sSocketKey);

        DirectX::XMStoreFloat4x4(&oSocketTransform, oAttachmentTransform);
        memcpy(pSocketMatrix, &oSocketTransform, 12 * sizeof(float));
    }

  public:
    CRenderSupport::SkinMatrices SamplePose(int iPose, float fSeconds, const string &sAttachment) const
    {
        CRenderSupport::CReader oPoseReader{oCatalog.mFiles.at("pose" + std::to_string(iPose)).subspan(8)};
        auto uIntroFrames = oPoseReader.Next<UINT>(), uLoopFrames = oPoseReader.Next<UINT>();

        if (uLoopFrames < 2 ||
            size_t(uIntroFrames) + uLoopFrames > oPoseReader.vBytes.size() / sizeof(CRenderSupport::SkinMatrices))
            throw std::runtime_error("Invalid pose sequence");

        float fFrame = std::max(fSeconds, 0.f) * 30;

        if (fFrame >= uIntroFrames)
            fFrame = uIntroFrames + fmodf(fFrame - uIntroFrames, float(uLoopFrames - 1));

        UINT uFrame = std::min(UINT(fFrame), uIntroFrames + uLoopFrames - 2);
        CRenderSupport::SkinMatrices arrPose, arrNextPose;
        auto pFrameData = oPoseReader.vBytes.data() + uFrame * sizeof(arrPose);

        memcpy(arrPose.data(), pFrameData, sizeof(arrPose));
        memcpy(arrNextPose.data(), pFrameData + sizeof(arrPose), sizeof(arrNextPose));

        float fBlend = fFrame - floorf(fFrame);

        for (size_t nElement = 0; nElement < arrPose.size(); nElement++)
            arrPose[nElement] = std::lerp(arrPose[nElement], arrNextPose[nElement], fBlend);

        if (uIntroFrames >= 6 && fFrame > uIntroFrames - 6 && fFrame < uIntroFrames)
        {
            memcpy(arrNextPose.data(), oPoseReader.vBytes.data() + uIntroFrames * sizeof(arrNextPose), sizeof(arrNextPose));

            float fLoopBlend = (fFrame - uIntroFrames + 6) / 6;

            for (size_t nElement = 0; nElement < arrPose.size(); nElement++)
                arrPose[nElement] =
                    std::lerp(arrPose[nElement], arrNextPose[nElement], fLoopBlend * fLoopBlend * (3 - 2 * fLoopBlend));
        }

        if (!sAttachment.empty())
            AttachProp(arrPose, sAttachment, {iPose, uFrame, fBlend});

        return arrPose;
    }

    void PoseHead(CRenderSupport::SkinMatrices &arrPose, int iPose) const
    {
        auto fnTilt = [&](std::initializer_list<int> oJoints, int iRoot, float fYaw, float fPitch, float fRoll)
        {
            CRenderSupport::CReader oLandmarkReader{vALandmarks.subspan(iRoot * 12)};
            auto vPivot = oLandmarkReader.Next<DirectX::XMFLOAT3>();

            auto fnJointMatrix = [&](int iJoint)
            {
                DirectX::XMFLOAT4X4 oJointMatrix{};

                memcpy(&oJointMatrix, arrPose.data() + iJoint * 12, 48);
                oJointMatrix._44 = 1;

                return DirectX::XMMatrixTranspose(DirectX::XMLoadFloat4x4(&oJointMatrix));
            };

            auto vPivotPosition = DirectX::XMVector3TransformCoord(DirectX::XMLoadFloat3(&vPivot), fnJointMatrix(iRoot));
            auto oTiltTransform = DirectX::XMMatrixTranslationFromVector(DirectX::XMVectorNegate(vPivotPosition)) *
                                  DirectX::XMMatrixRotationRollPitchYaw(fPitch, fYaw, fRoll) *
                                  DirectX::XMMatrixTranslationFromVector(vPivotPosition);

            for (int iJoint : oJoints)
            {
                DirectX::XMFLOAT4X4 oJointMatrix;

                DirectX::XMStoreFloat4x4(&oJointMatrix, DirectX::XMMatrixTranspose(fnJointMatrix(iJoint) * oTiltTransform));
                memcpy(arrPose.data() + iJoint * 12, &oJointMatrix, 48);
            }
        };

        float fHeadYaw = iPose == 29 ? -.92f : iPose == 31 ? -.46f : -.12f;
        float fHeadPitch = iPose == 31 ? -.27f : iPose == 6 ? -.19f : -.16f;

        fnTilt({6, 7, 25, 26, 27, 28, 90}, 6, fHeadYaw * .42f, fHeadPitch * .42f, .025f);
        fnTilt({7, 25, 26, 27, 28, 90}, 7, fHeadYaw * .58f, fHeadPitch * .58f, 0);
    }
};

void CGraphics::Animate(int iPose, float fSeconds, const string &sAttachment)
{
    const CPreviewPose oPose(*pCatalog);
    auto arrPose = oPose.SamplePose(iPose, fSeconds, sAttachment);

    if (iPose == 6 && oPrevious.iHeld == 8)
    {
        auto arrLevelPose = oPose.SamplePose(3, fSeconds, sAttachment);

        for (size_t nElement = 0; nElement < arrPose.size(); ++nElement)
            arrPose[nElement] = std::lerp(arrPose[nElement], arrLevelPose[nElement], .395f);
    }

    if (oPrevious.iHeld >= 0 && pCatalog->vItems[oPrevious.iModel][0].sKey.starts_with("tm_"))
        oPose.PoseHead(arrPose, iPose);

    oPose.PoseForearms(arrPose);
    pContext->UpdateSubresource(pSkin.Get(), 0, nullptr, arrPose.data(), 0, 0);

    CRenderSupport::CReader oLandmarkReader{oPose.Landmarks()};

    auto fnTransform = [&](int iJoint, DirectX::XMFLOAT3 vPosition)
    {
        auto pJointMatrix = arrPose.data() + iJoint * 12;

        auto fnTransformRow = [&](int iRowOffset)
        {
            return pJointMatrix[iRowOffset] * vPosition.x + pJointMatrix[iRowOffset + 1] * vPosition.y +
                   pJointMatrix[iRowOffset + 2] * vPosition.z + pJointMatrix[iRowOffset + 3];
        };

        return DirectX::XMFLOAT3{fnTransformRow(0), fnTransformRow(4), fnTransformRow(8)};
    };

    auto vCenter = fnTransform(1, {0, 1.08775f, -.07248f});
    float fCosYaw = cosf(oPrevious.fYaw), fSinYaw = sinf(oPrevious.fYaw);

    for (int iLandmark = 0; iLandmark < (int)arrLandmarks.size(); ++iLandmark)
    {
        auto vPosition = fnTransform(iLandmark, oLandmarkReader.Next<DirectX::XMFLOAT3>());
        float fX = (vPosition.x - vCenter.x * .99f) * .49f, fY = .483f - vPosition.y * .49f,
              fZ = (vCenter.z * .96f - vPosition.z) * .49f;
        float fProjectionScale = .62f / (1 + (fZ * fCosYaw - fX * fSinYaw) * .22f);

        arrLandmarks[iLandmark] = {(fX * fCosYaw + fZ * fSinYaw) * fProjectionScale, fY * fProjectionScale};
    }
}

void CGraphics::GloveAnimation(float fSeconds, bool bLarge)
{
    CRenderSupport::CReader oMotionReader{pCatalog->mFiles.at("gloveMotion")};
    UINT uIntroFrames = oMotionReader.Next<UINT>(), uLoopFrames = oMotionReader.Next<UINT>();
    CRenderSupport::SkinMatrices arrPose, arrNextPose;

    if (!uLoopFrames || (size_t(uIntroFrames) + uLoopFrames) * sizeof(arrPose) > oMotionReader.vBytes.size())
        throw std::runtime_error("Invalid hand sequence");

    float fFrame = std::max(0.f, fSeconds) * 30;

    if (fFrame >= uIntroFrames)
        fFrame = uIntroFrames + fmodf(fFrame - uIntroFrames, float(uLoopFrames));

    UINT uFrame = std::min(UINT(fFrame), uIntroFrames + uLoopFrames - 1);
    UINT uNextFrame = uFrame + 1 == uIntroFrames + uLoopFrames ? uIntroFrames : uFrame + 1;

    memcpy(arrPose.data(), oMotionReader.vBytes.data() + uFrame * sizeof(arrPose), sizeof(arrPose));
    memcpy(arrNextPose.data(), oMotionReader.vBytes.data() + uNextFrame * sizeof(arrNextPose), sizeof(arrNextPose));

    for (size_t nElement = 0; nElement < arrPose.size(); nElement++)
        arrPose[nElement] = std::lerp(arrPose[nElement], arrNextPose[nElement], fFrame - uFrame);

    const CPreviewPose oPose(*pCatalog);

    oPose.PoseForearms(arrPose);

    if (bLarge)
    {
        oPose.LiftClosedHand(arrPose, fFrame);

        for (size_t nMatrixOffset = 0; nMatrixOffset < arrPose.size(); nMatrixOffset += 12)
        {
            arrPose[nMatrixOffset + 3] += .005f;
            arrPose[nMatrixOffset + 7] += .015f;
        }
    }

    pContext->UpdateSubresource(pSkin.Get(), 0, nullptr, arrPose.data(), 0, 0);
    vPosed.resize(vPositions.size());

    for (size_t nVertex = 0; nVertex < vPosed.size(); ++nVertex)
    {
        auto &arrBindPosition = vPositions[nVertex];
        auto &arrInfluences = vInfluences[nVertex];
        auto &arrPosedPosition = vPosed[nVertex];

        arrPosedPosition = {};

        float fTotalWeight = 0;

        for (int iInfluence = 0; iInfluence < 4; ++iInfluence)
        {
            if (!arrInfluences[iInfluence + 4])
                continue;

            if (arrInfluences[iInfluence] >= 128)
                throw std::runtime_error("Invalid hand joint");

            const float *pBoneRow = arrPose.data() + 12 * arrInfluences[iInfluence];

            fTotalWeight += arrInfluences[iInfluence + 4];

            for (int iAxis = 0; iAxis < 3; iAxis++, pBoneRow += 4)
                arrPosedPosition[iAxis] += (pBoneRow[0] * arrBindPosition[0] + pBoneRow[1] * arrBindPosition[1] +
                                               pBoneRow[2] * arrBindPosition[2] + pBoneRow[3]) *
                                           arrInfluences[iInfluence + 4];
        }

        if (fTotalWeight > 0)
            for (auto &fComponent : arrPosedPosition)
                fComponent /= fTotalWeight;
    }
}
