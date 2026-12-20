#pragma once

// Offline samples. The address belongs to the documentation-only TEST-NET-1 block.
class CWatermarkPreview
{
  public:
    enum EScene
    {
        Local,
        Lobby,
        Server,
        All
    };

    inline static thread_local EScene eDemo = Local;

    struct SNetwork
    {
        bool bConnected = false, bDeliveryIssues = false, bInterrupted = false;
        int iDelay = 0, iDeviation = 0, iReceived = 0, iLead = 0;
        int iIncoming = 0, iOutgoing = 0;
        bool bLoss = false, bLate = false, bJitter = false, bRemote = false;
        int iSpeed = 0;

        int Visible(int iMask) const
        {
            if (!bConnected)
                return iMask & ~0xffe00; // All 11 network entries are absent in the lobby.

            if (!iDelay)
                iMask &= ~(1 << 9);

            if (!bDeliveryIssues)
                iMask &= ~(1 << 10);

            if (!iDeviation)
                iMask &= ~(1 << 11);

            if (!bInterrupted)
                iMask &= ~(1 << 12);

            if (!bLoss)
                iMask &= ~(1 << 13);

            if (!bLate)
                iMask &= ~(1 << 14);

            if (!bJitter)
                iMask &= ~(1 << 15);

            return iMask;
        }
    };

    static SNetwork Read(float fTime)
    {
        const auto uSecond = static_cast<unsigned>(fTime);

        switch (eDemo)
        {
        case Lobby:
            return {};
        case Local:
            return {true, false, false, 0, uSecond % 30 < 27 ? 0 : (uSecond % 30 == 28 ? 5 : 1), -5, 16, 11, 25};
        case Server:
        {
            // Short, independent warnings can be visible even at a rounded reading of 0.0%.
            const auto uPhase = uSecond % 20;

            return {true, uPhase < 4, false, 40, 0, 1, 68, 27, 17, false, uPhase < 2 || uPhase >= 18, false, true, 5};
        }
        case All:
            return {true, true, true, 86, 5, -5, 16, 11, 25, true, true, true};
        }

        return {};
    }
};
