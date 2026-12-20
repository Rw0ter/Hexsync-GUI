#include "Application.h"

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR pArguments, int)
{
    return CApplication::Mark()->Run(hInstance, pArguments ? pArguments : L"");
}
