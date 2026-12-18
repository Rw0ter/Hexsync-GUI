@echo off
setlocal
cd /d "%~dp0"
call :ready && exit /b 0

set "BASE_NAME=Hexsync-3D-assets-v1.zip"
set "BASE_URL=https://github.com/Rw0ter/Hexsync-GUI/releases/download/assets-v1/%BASE_NAME%"
set "BASE_HASH=bc2efe8aa93c20319af10c18ecc0b171a5693fe83e96fe6fcf8e54d42a371a10"
set "EXTRA_NAME=Hexsync-assets-supplement-v2.zip"
set "EXTRA_URL=https://github.com/Rw0ter/Hexsync-GUI/releases/download/assets-v1/%EXTRA_NAME%"
set "EXTRA_HASH=d879e6a97637ecfff46e5ad2dd7f38e977ecfd1054cbb8bf8226565e6bf0c43f"
if not exist build mkdir build
if not exist assets mkdir assets

if not exist "build\%BASE_NAME%" (
    echo Downloading the base Hexsync art pack ^(942 MiB^)...
    curl.exe --fail --location --retry 3 --continue-at - --progress-bar --output "build\%BASE_NAME%.part" "%BASE_URL%"
    if errorlevel 1 goto failed
    move /Y "build\%BASE_NAME%.part" "build\%BASE_NAME%" >nul || exit /b 1
)
echo Verifying the base art pack...
certutil.exe -hashfile "build\%BASE_NAME%" SHA256 | findstr.exe /i /x "%BASE_HASH%" >nul
if errorlevel 1 (
    echo Base art pack SHA256 mismatch. Remove build\%BASE_NAME% before retrying.
    exit /b 1
)
tar.exe -xf "build\%BASE_NAME%" -C assets || exit /b 1

if not exist "build\%EXTRA_NAME%" (
    echo Downloading the catalog and backdrop supplement ^(116 MiB^)...
    curl.exe --fail --location --retry 3 --continue-at - --progress-bar --output "build\%EXTRA_NAME%.part" "%EXTRA_URL%"
    if errorlevel 1 goto failed
    move /Y "build\%EXTRA_NAME%.part" "build\%EXTRA_NAME%" >nul || exit /b 1
)
echo Verifying the catalog and backdrop supplement...
certutil.exe -hashfile "build\%EXTRA_NAME%" SHA256 | findstr.exe /i /x "%EXTRA_HASH%" >nul
if errorlevel 1 (
    echo Supplement SHA256 mismatch. Remove build\%EXTRA_NAME% before retrying.
    exit /b 1
)
tar.exe -xf "build\%EXTRA_NAME%" -C assets || exit /b 1
call :ready || exit /b 1
exit /b 0

:failed
echo Download failed. Run fetch-assets.cmd again to resume or save the package in build\ and retry.
echo %BASE_URL%
echo %EXTRA_URL%
exit /b 1

:ready
for %%F in ("assets\Avatar.jpg") do if not "%%~zF"=="198208" exit /b 1
for %%F in ("assets\Backdrop.jpg") do if not "%%~zF"=="662824" exit /b 1
for %%F in ("assets\Collectibles.bin") do if not "%%~zF"=="120600739" exit /b 1
for %%F in ("assets\Detach.png") do if not "%%~zF"=="4238" exit /b 1
for %%F in ("assets\Detach.svg") do if not "%%~zF"=="5603" exit /b 1
for %%F in ("assets\Equipment.bin") do if not "%%~zF"=="89650" exit /b 1
for %%F in ("assets\Esp.bin") do if not "%%~zF"=="18730" if not "%%~zF"=="18276" exit /b 1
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
