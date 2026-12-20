@echo off
setlocal EnableExtensions
cd /d "%~dp0"
if /I "%VSCMD_ARG_TGT_ARCH%"=="x64" goto ready
set "VSROOT="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "VSQUERY=-latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" %VSQUERY%`) do set "VSROOT=%%i"
rem A pending IDE restart can hide a usable command-line toolchain.
if not defined VSROOT for /f "usebackq delims=" %%i in (`"%VSWHERE%" -all %VSQUERY%`) do if exist "%%i\VC\Auxiliary\Build\vcvars64.bat" set "VSROOT=%%i"

if not defined VSROOT (
    echo Missing Visual Studio x64 C++ tools.
    exit /b 1
)
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
:ready
if not exist build mkdir build
if not exist Release mkdir Release
call "%~dp0fetch-assets.cmd" || exit /b 1
set "FLAGS=/nologo /std:c++23 /permissive- /EHsc /utf-8 /O2 /MT /MP4 /DNDEBUG /DUNICODE /D_UNICODE /DNOMINMAX /I. /Isrc /Ithird_party\imgui /Ithird_party\imgui\backends /Fo:build\ /c"
cl %FLAGS% third_party\imgui\*.cpp third_party\imgui\backends\*.cpp || exit /b 1
lib /nologo /out:build\imgui.lib build\imgui.obj build\imgui_draw.obj build\imgui_stdlib.obj build\imgui_tables.obj build\imgui_widgets.obj build\imgui_impl_dx11.obj build\imgui_impl_win32.obj || exit /b 1
fxc /nologo /T vs_5_0 /E VS /O3 /Fo build\PreviewVS.bin src\Render\Shaders\Preview.hlsl || exit /b 1
fxc /nologo /T ps_5_0 /E PS /O3 /Fo build\PreviewPS.bin src\Render\Shaders\Preview.hlsl || exit /b 1
fxc /nologo /T vs_5_0 /E VS /O3 /Fo build\GlowVS.bin src\Render\Shaders\Glow.hlsl || exit /b 1
fxc /nologo /T ps_5_0 /E Horizontal /O3 /Fo build\GlowX.bin src\Render\Shaders\Glow.hlsl || exit /b 1
fxc /nologo /T ps_5_0 /E Vertical /O3 /Fo build\GlowY.bin src\Render\Shaders\Glow.hlsl || exit /b 1
fxc /nologo /T ps_5_0 /E Downsample /O3 /Fo build\BackdropCrop.bin src\Render\Shaders\Backdrop.hlsl || exit /b 1
fxc /nologo /T ps_5_0 /E Gaussian /O3 /Fo build\BackdropBlur.bin src\Render\Shaders\Backdrop.hlsl || exit /b 1
fxc /nologo /T ps_5_0 /E Panel /O3 /Fo build\RoundedPanel.bin src\Render\Shaders\RoundedPanel.hlsl || exit /b 1
rc /nologo /fo build\Hexsync.res src\Assets\Hexsync.rc || exit /b 1
if not defined HEX_OUTPUT set "HEX_OUTPUT=Release\Hexsync.exe"
set "OUTPUT=%HEX_OUTPUT%"
for %%F in ("%OUTPUT%") do if not exist "%%~dpF" mkdir "%%~dpF"

>build\sources.rsp (for /R "%~dp0src" %%f in (*.cpp) do @echo "%%f")
>build\objects.rsp (for /R "%~dp0src" %%f in (*.cpp) do @echo "build\%%~nf.obj")
cl %FLAGS% /W4 /wd4244 /wd4267 /wd4305 @build\sources.rsp || exit /b 1
link /nologo /out:"%OUTPUT%" /subsystem:windows /opt:ref /opt:icf @build\objects.rsp build\Hexsync.res build\imgui.lib user32.lib gdi32.lib d3d11.lib dxgi.lib d3dcompiler.lib windowscodecs.lib ole32.lib imm32.lib || exit /b 1
copy /Y third_party\imgui\LICENSE.txt Release\ImGui-LICENSE.txt >nul || exit /b 1
copy /Y third_party\*-LICENSE.txt Release\ >nul || exit /b 1
echo "%OUTPUT%"
exit /b 0
