@echo off
setlocal
cd /d "%~dp0"
call :ready && exit /b 0

set "NAME=Hexsync-3D-assets-v1.zip"
set "URL=https://github.com/Rw0ter/Hexsync-GUI/releases/download/assets-v1/%NAME%"
set "HASH=bc2efe8aa93c20319af10c18ecc0b171a5693fe83e96fe6fcf8e54d42a371a10"
if not exist build mkdir build
if not exist assets mkdir assets
if not exist "build\%NAME%" (
    echo Downloading the Hexsync 3D art pack ^(942 MiB^)...
    curl.exe --fail --location --retry 3 --continue-at - --progress-bar --output "build\%NAME%.part" "%URL%"
    if errorlevel 1 goto failed
    move /Y "build\%NAME%.part" "build\%NAME%" >nul || exit /b 1
)
echo Verifying the 3D art pack...
certutil.exe -hashfile "build\%NAME%" SHA256 | findstr.exe /i /x "%HASH%" >nul
if errorlevel 1 (
    echo SHA256 mismatch. Remove build\%NAME% before retrying.
    exit /b 1
)
tar.exe -xf "build\%NAME%" -C assets || exit /b 1
call :ready || exit /b 1
exit /b 0

:failed
echo Download failed. Run build.cmd to resume or save the following file in build\ and retry.
echo %URL%
exit /b 1

:ready
for %%F in ("assets\Detach.png") do if not "%%~zF"=="4238" exit /b 1
for %%F in ("assets\Esp.bin") do if not "%%~zF"=="18730" exit /b 1
for %%F in ("assets\Exhibit.bin") do if not "%%~zF"=="42613068" exit /b 1
for %%F in ("assets\Finishes.bin") do if not "%%~zF"=="10711249" exit /b 1
for %%F in ("assets\GloveMotion.bin") do if not "%%~zF"=="1105947" exit /b 1
for %%F in ("assets\Gloves.bin") do if not "%%~zF"=="1393522" exit /b 1
for %%F in ("assets\Library.bin") do if not "%%~zF"=="583772019" exit /b 1
for %%F in ("assets\Pairing.bin") do if not "%%~zF"=="7882382" exit /b 1
for %%F in ("assets\Porcelain.bin") do if not "%%~zF"=="63552767" exit /b 1
for %%F in ("assets\Skies.bin") do if not "%%~zF"=="290768" exit /b 1
for %%F in ("assets\Studio.bin") do if not "%%~zF"=="12582948" exit /b 1
for %%F in ("assets\StudioDetails.bin") do if not "%%~zF"=="177187377" exit /b 1
for %%F in ("assets\Textile.bin") do if not "%%~zF"=="268700726" exit /b 1
for %%F in ("assets\Weave.bin") do if not "%%~zF"=="13527165" exit /b 1
exit /b 0
