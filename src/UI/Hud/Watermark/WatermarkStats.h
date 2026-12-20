#pragma once

#include <windows.h>

// These SDK declarations require the Windows base types above.
#include <powerbase.h>
#include <winternl.h>
#if defined(NTDDI_WIN11_GE) && __has_include(<dxcore.h>) && _WIN32_WINNT >= _WIN32_WINNT_WIN10
#include <dxcore.h>
#include <wrl/client.h>
#endif
#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <mutex>
#include <numeric>
#include <optional>
#include <thread>
#include <utility>
#include <vector>

struct SWatermarkStats
{
    int iCpuPercent = -1, iCpuMHz = -1, iRamPercent = -1, iGpuPercent = -1;
    int iMaxCpuPercent = -1, iMaxCpuMHz = -1;
    double dRamUsedGiB = 0, dRamTotalGiB = 0;
    std::vector<int> vCorePercent; // One entry per logical processor once two samples are available.
    float fLow1Fps = 0;
    bool bUnstable = false;
};

// A menu owns its samples and frame history. The optional worker starts
// only for live hardware counters and is joined when its owner is released.
class CWatermarkSampler
{
    struct SSystemLibrary
    {
        HMODULE hModule;

        explicit SSystemLibrary(const wchar_t *pwszName) : hModule(LoadLibraryExW(pwszName, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32))
        {
        }

        SSystemLibrary(const SSystemLibrary &) = delete;
        SSystemLibrary &operator=(const SSystemLibrary &) = delete;

        ~SSystemLibrary()
        {
            if (hModule)
                FreeLibrary(hModule);
        }

        template <class T> T Function(const char *pszName) const
        {
            return hModule ? std::bit_cast<T>(GetProcAddress(hModule, pszName)) : nullptr;
        }
    };

    static int Percent(double dBusy, double dTotal)
    {
        return int(std::lround(std::clamp(dBusy / dTotal, 0., 1.) * 100));
    }

    struct SCpu
    {
        using Times = SYSTEM_PROCESSOR_PERFORMANCE_INFORMATION;
        using Query = decltype(&NtQuerySystemInformation);
        const Query fnQuery = std::bit_cast<Query>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQuerySystemInformation"));
        SSystemLibrary oPower{L"powrprof.dll"};
        std::vector<Times> vPrevious;

        void Read(SWatermarkStats &oOut)
        {
            const auto dwCount = GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);

            if (!dwCount)
                return;

            // ProcessorInformation returns one PROCESSOR_POWER_INFORMATION per logical processor.
            struct SPowerInfo
            {
                ULONG uNumber, uMaxMHz, uCurrentMHz, uLimitMHz, uMaxIdleState, uIdleState;
            };

            auto fnFrequency = oPower.Function<decltype(&CallNtPowerInformation)>("CallNtPowerInformation");
            std::vector<SPowerInfo> vClocks(dwCount);

            if (fnFrequency &&
                fnFrequency(ProcessorInformation, nullptr, 0, vClocks.data(), ULONG(dwCount * sizeof(SPowerInfo))) == 0)
            {
                uint64_t uSum = 0, uValid = 0;

                for (const auto &oConfig : vClocks)
                {
                    if (!oConfig.uCurrentMHz || oConfig.uCurrentMHz > INT_MAX)
                        continue;

                    oOut.iMaxCpuMHz = std::max(oOut.iMaxCpuMHz, int(oConfig.uCurrentMHz));
                    uSum += oConfig.uCurrentMHz;
                    ++uValid;
                }

                if (uValid)
                    oOut.iCpuMHz = int((uSum + uValid / 2) / uValid);
            }

            // Restrict the query to system processor times. Kernel time includes idle time.
            std::vector<Times> vNow(dwCount);
            const auto uSize = ULONG(dwCount * sizeof(Times));
            ULONG uBytes = 0;

            if (!fnQuery || fnQuery(SystemProcessorPerformanceInformation, vNow.data(), uSize, &uBytes) < 0 || !uBytes ||
                uBytes > uSize || uBytes % sizeof(Times))
                return;

            vNow.resize(uBytes / sizeof(Times));

            if (vPrevious.size() == vNow.size())
            {
                double dBusySum = 0, dTotalSum = 0;

                oOut.vCorePercent.reserve(vNow.size());

                for (size_t nIndex = 0; nIndex < vNow.size(); ++nIndex)
                {
                    const auto fnDelta = [&](auto oField)
                    {
                        return double((vNow[nIndex].*oField).QuadPart - (vPrevious[nIndex].*oField).QuadPart);
                    };

                    const double dTotal = std::max(0., fnDelta(&Times::KernelTime) + fnDelta(&Times::UserTime));
                    const double dBusy = std::clamp(dTotal - fnDelta(&Times::IdleTime), 0., dTotal);
                    const int iLoad = dTotal > 0 ? Percent(dBusy, dTotal) : 0;

                    oOut.vCorePercent.push_back(iLoad);
                    oOut.iMaxCpuPercent = std::max(oOut.iMaxCpuPercent, iLoad);
                    dBusySum += dBusy;
                    dTotalSum += dTotal;
                }

                if (dTotalSum > 0)
                    oOut.iCpuPercent = Percent(dBusySum, dTotalSum);
            }

            vPrevious = std::move(vNow);
        }
    };

    struct SGpu
    {
#if defined(NTDDI_WIN11_GE) && __has_include(<dxcore.h>) && _WIN32_WINNT >= _WIN32_WINNT_WIN10
        // This state reports total engine time on the adapter. No per-process counters are queried.
        static constexpr auto eTimeState = DXCoreAdapterState::AdapterEngineRunningTimeMicroseconds;
        using Clock = std::chrono::steady_clock;

        struct SEngine
        {
            Microsoft::WRL::ComPtr<IDXCoreAdapter1> pAdapter;
            DXCoreEngineQueryInput oInput;
            uint64_t uPrevious = UINT64_MAX;
        };

        SSystemLibrary oDxcore{L"dxcore.dll"};
        std::vector<SEngine> vEngines;
        Clock::time_point tLast;

        SGpu()
        {
            using Microsoft::WRL::ComPtr;
            auto fnCreate = oDxcore.Function<HRESULT(WINAPI *)(REFIID, void **)>("DXCoreCreateAdapterFactory");
            ComPtr<IDXCoreAdapterFactory> pFactory;

            if (!fnCreate || FAILED(fnCreate(IID_PPV_ARGS(&pFactory))))
                return;

            // DXCORE_ADAPTER_ATTRIBUTE_D3D11_GRAPHICS without requiring dxguid.lib.
            constexpr GUID oGraphics{0x8c47866b, 0x7583, 0x450d, {0xf0, 0xf0, 0x6b, 0xad, 0xa8, 0x95, 0xaf, 0x4b}};
            ComPtr<IDXCoreAdapterList> pList;

            if (FAILED(pFactory->CreateAdapterList(1, &oGraphics, pList.GetAddressOf())))
                return;

            for (unsigned uIndex = 0; uIndex < pList->GetAdapterCount(); ++uIndex)
            {
                ComPtr<IDXCoreAdapter1> pAdapter;
                bool bHardware = false;
                unsigned uPhysical = 0;

                if (FAILED(pList->GetAdapter(uIndex, pAdapter.GetAddressOf())) || !pAdapter->IsQueryStateSupported(eTimeState) ||
                    FAILED(pAdapter->GetProperty(DXCoreAdapterProperty::IsHardware, &bHardware)) || !bHardware ||
                    FAILED(pAdapter->GetProperty(DXCoreAdapterProperty::PhysicalAdapterCount, &uPhysical)))
                    continue;

                for (unsigned uPopup = 0; uPopup < uPhysical; ++uPopup)
                {
                    unsigned uCount = 0;

                    if (FAILED(pAdapter->GetPropertyWithInput(DXCoreAdapterProperty::AdapterEngineCount, &uPopup, &uCount)))
                        continue;

                    for (unsigned uColumn = 0; uColumn < uCount; ++uColumn)
                        vEngines.push_back({pAdapter, {{uPopup, uColumn}, 0}});
                }
            }
        }

        int Read()
        {
            const auto tNow = Clock::now();
            const auto dElapsed = std::chrono::duration<double, std::micro>(tNow - tLast).count();

            tLast = tNow;

            int iPeak = -1;

            for (auto &oEngine : vEngines)
            {
                DXCoreEngineQueryOutput oSample{};

                if (FAILED(oEngine.pAdapter->QueryState(eTimeState, &oEngine.oInput, &oSample)))
                {
                    oEngine.uPrevious = UINT64_MAX;
                    continue;
                }

                // Independent engines work in parallel. Summing them can exceed 100%.
                if (dElapsed > 0 && oSample.runningTime >= oEngine.uPrevious)
                    iPeak = std::max(iPeak, Percent(double(oSample.runningTime - oEngine.uPrevious), dElapsed));

                oEngine.uPrevious = oSample.runningTime;
            }

            return iPeak;
        }
#else
        int Read() const
        {
            return -1;
        }
#endif
    };

    class CMonitor
    {
        std::mutex oMutex;
        std::condition_variable_any oWake;
        SWatermarkStats oPending;
        std::atomic_bool oReady = false;
        bool bPaused = false;

        void Collect(std::stop_token oStop)
        {
            SCpu oCpu;
            SGpu oGpu;
            bool bFirst = true;

            while (!oStop.stop_requested())
            {
                SWatermarkStats oCurrent;

                oCpu.Read(oCurrent);
                oCurrent.iGpuPercent = oGpu.Read();

                MEMORYSTATUSEX oRam{};

                oRam.dwLength = sizeof(oRam);

                if (GlobalMemoryStatusEx(&oRam) && oRam.ullTotalPhys && oRam.ullAvailPhys <= oRam.ullTotalPhys &&
                    oRam.dwMemoryLoad <= 100)
                {
                    constexpr double dGiB = 1073741824.;

                    oCurrent.iRamPercent = int(oRam.dwMemoryLoad);
                    oCurrent.dRamTotalGiB = double(oRam.ullTotalPhys) / dGiB;
                    oCurrent.dRamUsedGiB = double(oRam.ullTotalPhys - oRam.ullAvailPhys) / dGiB;
                }

                std::unique_lock oLock(oMutex);

                oPending = std::move(oCurrent);
                oReady = true;
                oWake.wait_for(
                    oLock,
                    oStop,
                    std::chrono::milliseconds(bFirst ? 250 : 1000),
                    []
                    {
                        return false;
                    });

                // The watermark was disabled or the application stopped drawing. Drop
                // adapter handles and counter baselines before waiting for another frame.
                if (!bFirst && oReady)
                {
                    bPaused = true;

                    return;
                }

                bFirst = false;
            }
        }

        void Run(std::stop_token oStop)
        {
            while (!oStop.stop_requested())
            {
                Collect(oStop);

                if (oStop.stop_requested())
                    break;

                std::unique_lock oLock(oMutex);

                oWake.wait(
                    oLock,
                    oStop,
                    [this]
                    {
                        return !oReady;
                    });
                bPaused = false;
            }
        }

        // Declared last so shutdown joins the worker before releasing its storage.
        std::jthread oWorker{[this](std::stop_token oStop)
            {
                Run(oStop);
            }};

      public:
        // A resumed sampler has no current readings until a new interval completes.
        bool Poll(SWatermarkStats &oOut)
        {
            if (!oReady)
                return false;

            std::unique_lock oLock(oMutex, std::try_to_lock);

            if (!oLock)
                return false;

            oReady = false;

            if (bPaused)
            {
                oOut = {};
                oWake.notify_one();

                return true;
            }

            std::swap(oOut, oPending);

            return false;
        }
    };

    struct SFrames
    {
        std::array<float, 1000> arrSamples{};
        size_t nNext = 0, nCount = 0;
        float fMean = 0, fSpike = 0, fLow = 0, fElapsed = 0;

        void Add(float fSeconds)
        {
            if (!std::isfinite(fSeconds) || fSeconds <= 0)
                return;

            if (fSeconds >= 1) // A paused or minimized window starts a new measurement.
            {
                *this = {};

                return;
            }

            fSpike = std::max(0.f, fSpike - fSeconds);

            if (nCount >= 20 && fSeconds > std::max(fMean * 2, fMean + .005f))
                fSpike = .8f;

            fMean = nCount ? fMean + (fSeconds - fMean) * .05f : fSeconds;
            arrSamples[nNext] = fSeconds;
            nNext = (nNext + 1) % arrSamples.size();
            nCount = std::min(nCount + 1, arrSamples.size());
            fElapsed += fSeconds;

            if (nCount < 100 || (nCount > 100 && fElapsed < .25f))
                return;

            fElapsed = 0;

            // Reciprocal mean duration of the slowest 1% of the latest 1,000 frames.
            auto arrSorted = arrSamples;
            const size_t nWorst = (nCount + 99) / 100;

            std::nth_element(arrSorted.begin(), arrSorted.begin() + nWorst, arrSorted.begin() + nCount, std::greater<float>{});
            fLow = float(nWorst) / std::accumulate(arrSorted.begin(), arrSorted.begin() + nWorst, 0.f);
        }
    };

    SWatermarkStats oStats;
    SFrames oFrames;
    bool bFrozen = false;
    std::optional<CMonitor> oMonitor;

  public:
    CWatermarkSampler() = default;

    explicit CWatermarkSampler(const SWatermarkStats &oSnapshot) : oStats(oSnapshot), bFrozen(true)
    {
    }

    CWatermarkSampler(const CWatermarkSampler &) = delete;
    CWatermarkSampler &operator=(const CWatermarkSampler &) = delete;

    [[nodiscard]] bool Frozen() const noexcept
    {
        return bFrozen;
    }

    // Render-thread API. The returned reference remains owned by this sampler.
    [[nodiscard]] const SWatermarkStats &Sample(float fDeltaSeconds, bool bHardware = true)
    {
        if (bFrozen)
            return oStats;

        if (bHardware)
        {
            if (!oMonitor)
                oMonitor.emplace();

            if (oMonitor->Poll(oStats))
                oFrames = {};
        }

        oFrames.Add(fDeltaSeconds);
        oStats.fLow1Fps = oFrames.fLow;
        oStats.bUnstable = oFrames.fSpike > 0;

        return oStats;
    }
};
