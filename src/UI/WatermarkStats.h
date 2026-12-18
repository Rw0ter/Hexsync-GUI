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
#include <thread>
#include <utility>
#include <vector>

struct WatermarkStats
{
    int cpuPercent = -1, cpuMHz = -1, ramPercent = -1, gpuPercent = -1;
    int maxCpuPercent = -1, maxCpuMHz = -1;
    double ramUsedGiB = 0, ramTotalGiB = 0;
    std::vector<int> corePercent; // One entry per logical processor once two samples are available.
    float low1Fps = 0;
    bool unstable = false;
};

namespace WatermarkSampler
{
namespace Detail
{
struct SystemLibrary
{
    HMODULE module;
    explicit SystemLibrary(const wchar_t *name) : module(LoadLibraryExW(name, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32)) {}
    SystemLibrary(const SystemLibrary &) = delete;
    SystemLibrary &operator=(const SystemLibrary &) = delete;
    ~SystemLibrary()
    {
        if (module) FreeLibrary(module);
    }
    template <class T> T Function(const char *name) const { return module ? std::bit_cast<T>(GetProcAddress(module, name)) : nullptr; }
};

inline int Percent(double busy, double total)
{
    return int(std::lround(std::clamp(busy / total, 0., 1.) * 100));
}

struct Cpu
{
    using Times = SYSTEM_PROCESSOR_PERFORMANCE_INFORMATION;
    using Query = decltype(&NtQuerySystemInformation);
    const Query query = std::bit_cast<Query>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQuerySystemInformation"));
    SystemLibrary power{L"powrprof.dll"};
    std::vector<Times> previous;

    void Read(WatermarkStats &out)
    {
        const auto count = GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
        if (!count) return;
        // ProcessorInformation returns one PROCESSOR_POWER_INFORMATION per logical processor.
        struct PowerInfo
        {
            ULONG number, maxMHz, currentMHz, limitMHz, maxIdleState, idleState;
        };
        auto frequency = power.Function<decltype(&CallNtPowerInformation)>("CallNtPowerInformation");
        std::vector<PowerInfo> clocks(count);
        if (frequency && frequency(ProcessorInformation, nullptr, 0, clocks.data(), ULONG(count * sizeof(PowerInfo))) == 0)
        {
            uint64_t sum = 0, valid = 0;
            for (const auto &c : clocks)
            {
                if (!c.currentMHz || c.currentMHz > INT_MAX) continue;
                out.maxCpuMHz = std::max(out.maxCpuMHz, int(c.currentMHz));
                sum += c.currentMHz;
                ++valid;
            }
            if (valid) out.cpuMHz = int((sum + valid / 2) / valid);
        }
        // Restrict the query to system processor times. Kernel time includes idle time.
        std::vector<Times> now(count);
        const auto size = ULONG(count * sizeof(Times));
        ULONG bytes = 0;
        if (!query || query(SystemProcessorPerformanceInformation, now.data(), size, &bytes) < 0 || !bytes || bytes > size ||
            bytes % sizeof(Times))
            return;
        now.resize(bytes / sizeof(Times));
        if (previous.size() == now.size())
        {
            double busySum = 0, totalSum = 0;
            out.corePercent.reserve(now.size());
            for (size_t i = 0; i < now.size(); ++i)
            {
                const auto delta = [&](auto field) { return double((now[i].*field).QuadPart - (previous[i].*field).QuadPart); };
                const double total = std::max(0., delta(&Times::KernelTime) + delta(&Times::UserTime));
                const double busy = std::clamp(total - delta(&Times::IdleTime), 0., total);
                const int load = total > 0 ? Percent(busy, total) : 0;
                out.corePercent.push_back(load);
                out.maxCpuPercent = std::max(out.maxCpuPercent, load);
                busySum += busy;
                totalSum += total;
            }
            if (totalSum > 0) out.cpuPercent = Percent(busySum, totalSum);
        }
        previous = std::move(now);
    }
};

struct Gpu
{
#if defined(NTDDI_WIN11_GE) && __has_include(<dxcore.h>) && _WIN32_WINNT >= _WIN32_WINNT_WIN10
    // This state reports total engine time on the adapter. No per-process counters are queried.
    static constexpr auto timeState = DXCoreAdapterState::AdapterEngineRunningTimeMicroseconds;
    using Clock = std::chrono::steady_clock;
    struct Engine
    {
        Microsoft::WRL::ComPtr<IDXCoreAdapter1> adapter;
        DXCoreEngineQueryInput input;
        uint64_t previous = UINT64_MAX;
    };
    SystemLibrary dxcore{L"dxcore.dll"};
    std::vector<Engine> engines;
    Clock::time_point last;

    Gpu()
    {
        using Microsoft::WRL::ComPtr;
        auto create = dxcore.Function<HRESULT(WINAPI *)(REFIID, void **)>("DXCoreCreateAdapterFactory");
        ComPtr<IDXCoreAdapterFactory> factory;
        if (!create || FAILED(create(IID_PPV_ARGS(&factory)))) return;
        // DXCORE_ADAPTER_ATTRIBUTE_D3D11_GRAPHICS without requiring dxguid.lib.
        constexpr GUID graphics{0x8c47866b, 0x7583, 0x450d, {0xf0, 0xf0, 0x6b, 0xad, 0xa8, 0x95, 0xaf, 0x4b}};
        ComPtr<IDXCoreAdapterList> list;
        if (FAILED(factory->CreateAdapterList(1, &graphics, list.GetAddressOf()))) return;
        for (unsigned i = 0; i < list->GetAdapterCount(); ++i)
        {
            ComPtr<IDXCoreAdapter1> adapter;
            bool hardware = false;
            unsigned physical = 0;
            if (FAILED(list->GetAdapter(i, adapter.GetAddressOf())) || !adapter->IsQueryStateSupported(timeState) ||
                FAILED(adapter->GetProperty(DXCoreAdapterProperty::IsHardware, &hardware)) || !hardware ||
                FAILED(adapter->GetProperty(DXCoreAdapterProperty::PhysicalAdapterCount, &physical)))
                continue;
            for (unsigned p = 0; p < physical; ++p)
            {
                unsigned count = 0;
                if (FAILED(adapter->GetPropertyWithInput(DXCoreAdapterProperty::AdapterEngineCount, &p, &count))) continue;
                for (unsigned j = 0; j < count; ++j)
                    engines.push_back({adapter, {{p, j}, 0}});
            }
        }
    }
    int Read()
    {
        const auto now = Clock::now();
        const auto elapsed = std::chrono::duration<double, std::micro>(now - last).count();
        last = now;
        int peak = -1;
        for (auto &engine : engines)
        {
            DXCoreEngineQueryOutput sample{};
            if (FAILED(engine.adapter->QueryState(timeState, &engine.input, &sample)))
            {
                engine.previous = UINT64_MAX;
                continue;
            }
            // Independent engines work in parallel. Summing them can exceed 100%.
            if (elapsed > 0 && sample.runningTime >= engine.previous)
                peak = std::max(peak, Percent(double(sample.runningTime - engine.previous), elapsed));
            engine.previous = sample.runningTime;
        }
        return peak;
    }
#else
    int Read() const { return -1; }
#endif
};

class Monitor
{
    std::mutex mutex;
    std::condition_variable_any wake;
    WatermarkStats pending;
    std::atomic_bool ready = false;
    bool paused = false;

    void Collect(std::stop_token stop)
    {
        Cpu cpu;
        Gpu gpu;
        bool first = true;
        while (!stop.stop_requested())
        {
            WatermarkStats current;
            cpu.Read(current);
            current.gpuPercent = gpu.Read();
            MEMORYSTATUSEX ram{};
            ram.dwLength = sizeof(ram);
            if (GlobalMemoryStatusEx(&ram) && ram.ullTotalPhys && ram.ullAvailPhys <= ram.ullTotalPhys && ram.dwMemoryLoad <= 100)
            {
                constexpr double GiB = 1073741824.;
                current.ramPercent = int(ram.dwMemoryLoad);
                current.ramTotalGiB = double(ram.ullTotalPhys) / GiB;
                current.ramUsedGiB = double(ram.ullTotalPhys - ram.ullAvailPhys) / GiB;
            }
            std::unique_lock lock(mutex);
            pending = std::move(current);
            ready = true;
            wake.wait_for(lock, stop, std::chrono::milliseconds(first ? 250 : 1000), [] { return false; });
            // The watermark was disabled or the application stopped drawing. Drop
            // adapter handles and counter baselines before waiting for another frame.
            if (!first && ready)
            {
                paused = true;
                return;
            }
            first = false;
        }
    }
    void Run(std::stop_token stop)
    {
        while (!stop.stop_requested())
        {
            Collect(stop);
            if (stop.stop_requested()) break;
            std::unique_lock lock(mutex);
            wake.wait(lock, stop, [this] { return !ready; });
            paused = false;
        }
    }
    // Declared last so shutdown joins the worker before releasing its storage.
    std::jthread worker{[this](std::stop_token stop) { Run(stop); }};

  public:
    // A resumed sampler has no current readings until a new interval completes.
    bool Poll(WatermarkStats &out)
    {
        if (!ready) return false;
        std::unique_lock lock(mutex, std::try_to_lock);
        if (!lock) return false;
        ready = false;
        if (paused)
        {
            out = {};
            wake.notify_one();
            return true;
        }
        std::swap(out, pending);
        return false;
    }
};

struct Frames
{
    std::array<float, 1000> samples{};
    size_t next = 0, count = 0;
    float mean = 0, spike = 0, low = 0, elapsed = 0;

    void Add(float seconds)
    {
        if (!std::isfinite(seconds) || seconds <= 0) return;
        if (seconds >= 1) // A paused or minimized window starts a new measurement.
        {
            *this = {};
            return;
        }
        spike = std::max(0.f, spike - seconds);
        if (count >= 20 && seconds > std::max(mean * 2, mean + .005f)) spike = .8f;
        mean = count ? mean + (seconds - mean) * .05f : seconds;
        samples[next] = seconds;
        next = (next + 1) % samples.size();
        count = std::min(count + 1, samples.size());
        elapsed += seconds;
        if (count < 100 || (count > 100 && elapsed < .25f)) return;
        elapsed = 0;
        // Reciprocal mean duration of the slowest 1% of the latest 1,000 frames.
        auto sorted = samples;
        const size_t worst = (count + 99) / 100;
        std::nth_element(sorted.begin(), sorted.begin() + worst, sorted.begin() + count, std::greater<float>{});
        low = float(worst) / std::accumulate(sorted.begin(), sorted.begin() + worst, 0.f);
    }
};
inline bool frozen = false;
inline Frames frames;
} // namespace Detail

// Call on the render thread. Freezing before the first sample never starts a worker.
inline bool Frozen()
{
    return Detail::frozen;
}
inline void Freeze(bool enabled)
{
    if (enabled != Detail::frozen) Detail::frames = {};
    Detail::frozen = enabled;
}
inline const WatermarkStats &Sample(float deltaSeconds)
{
    if (Detail::frozen)
    {
        static const WatermarkStats preview{19, 4290, 87, 32, 52, 4800, 13.9, 16, {8, 13, 22, 52, 16, 19, 7, 15}, 117, false};
        return preview;
    }
    static WatermarkStats stats;
    static Detail::Monitor monitor;
    if (monitor.Poll(stats)) Detail::frames = {};
    Detail::frames.Add(deltaSeconds);
    stats.low1Fps = Detail::frames.low;
    stats.unstable = Detail::frames.spike > 0;
    return stats;
}
} // namespace WatermarkSampler
