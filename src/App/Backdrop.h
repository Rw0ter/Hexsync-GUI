#pragma once
#include <memory>
#include <windows.h>

class CBackdrop
{
    struct Impl;
    std::unique_ptr<Impl> pState;

  public:
    CBackdrop();
    ~CBackdrop();
    void Update(HWND hwnd, int width, int height, float scale, bool compact);
};