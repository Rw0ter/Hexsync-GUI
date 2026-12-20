#include "Application.h"
#include "Backdrop.h"
#include "OnExit.h"
#include <algorithm>
#include <stdexcept>
#include <utility>

CPreviewSession CApplication::CreateSession(std::shared_ptr<CConfig> pSettings, std::shared_ptr<CGraphics> pRenderer) const
{
    if (!pSettings || !pRenderer)
        throw std::invalid_argument("A preview session needs settings and a renderer");

    if (!ImGui::GetCurrentContext())
        throw std::logic_error("A preview session needs an ImGui context");

    return CPreviewSession(std::move(pSettings), std::move(pRenderer));
}

CPreviewSession::CPreviewSession(std::shared_ptr<CConfig> pSettings, std::shared_ptr<CGraphics> pRenderer)
    : pContext(ImGui::GetCurrentContext()), pConfig(std::move(pSettings)), pGraphics(std::move(pRenderer)), oMenu(pConfig)
{
    oMenu.Init(pGraphics);
    tLastFlush = std::chrono::steady_clock::now();
}

CPreviewSession::~CPreviewSession() noexcept
{
    (void)Close();
}

bool CPreviewSession::Frame(float fDpi, bool bFocused)
{
    if (bClosed)
        throw std::logic_error("The preview session is closed");

    if (ImGui::GetCurrentContext() != pContext)
        throw std::logic_error("The preview's ImGui context is not current");

    const auto vDisplaySize = ImGui::GetIO().DisplaySize;

    if (vDisplaySize.x < 16 || vDisplaySize.y < 16)
        return false;

    pGraphics->Resize(static_cast<int>(vDisplaySize.x), static_cast<int>(vDisplaySize.y));
    ImGui::NewFrame();

    bool bRendered = false;

    const auto fnCancelFrame = [&]
    {
        if (!bRendered)
            ImGui::EndFrame();
    };

    const COnExit oCancelFrame(fnCancelFrame);

    const float fScale = std::min({oMenu.Scale(fDpi), vDisplaySize.x / 1310, vDisplaySize.y / 862});

    CBackdrop::Draw(*pGraphics, vDisplaySize);
    oMenu.Render(fScale, bFocused);
    ImGui::Render();
    bRendered = true;

    // Draw consumes callbacks that borrow the renderer before it can be released.
    pGraphics->Draw();
    pGraphics->Present();

    const auto tNow = std::chrono::steady_clock::now();

    if (tNow - tLastFlush > std::chrono::milliseconds(1500))
    {
        pConfig->Flush();
        tLastFlush = tNow;
    }

    return true;
}

bool CPreviewSession::Close() noexcept
{
    if (!bClosed)
    {
        bClosed = true;

        bool bEditsFinished = false;

        // Independent guards preserve an exception from Frame and still try
        // the final flush when an editor cannot complete.
        const auto fnFlush = [&]
        {
            pConfig->Flush();
            bSaved = bEditsFinished && !pConfig->bFailed && !pConfig->ReadOnly();
        };

        const COnExit oFlush(fnFlush);

        const auto fnFinishEdits = [&]
        {
            oMenu.ExitPreview();
            bEditsFinished = true;
        };

        const COnExit oFinishEdits(fnFinishEdits);
    }

    return bSaved;
}
