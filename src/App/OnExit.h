#pragma once

#include <exception>
#include <type_traits>
#include <utility>
#include <windows.h>

// Arm each cleanup only after its matching initialization succeeded.
template <class F> class COnExit
{
    F fnAction;

  public:
    explicit COnExit(F fnCleanup) noexcept(std::is_nothrow_move_constructible_v<F>) : fnAction(std::move(fnCleanup))
    {
    }

    COnExit(const COnExit &) = delete;
    COnExit &operator=(const COnExit &) = delete;

    ~COnExit() noexcept
    {
        try
        {
            fnAction();
        }
        catch (const std::exception &oError)
        {
            OutputDebugStringA(oError.what());
        }
        catch (...)
        {
            OutputDebugStringW(L"Hexsync cleanup failed");
        }
    }
};
