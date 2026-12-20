#pragma once

#include "Render/Graphics.h"

class CBackdrop final
{
    CBackdrop() = delete;

  public:
    static void Draw(CGraphics &oGraphics, ImVec2 vSize);
};
