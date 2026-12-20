@echo off
setlocal EnableExtensions
cd /d "%~dp0"
call :ready && exit /b 0

set "PACKAGE=Hexsync-GUI-v3-assets.zip"
set "URL=https://github.com/Rw0ter/Hexsync-GUI/releases/download/v3/%PACKAGE%"
set "HASH=f0b991cf52646200d28de62159d006fadecad1bf9a46372bc0fbf8f517162b4d"
if not exist build mkdir build
if not exist assets mkdir assets
set "ARCHIVE=build\%PACKAGE%"

if exist "%ARCHIVE%" goto local
if exist "%PACKAGE%" (
    set "ARCHIVE=%PACKAGE%"
    goto local
)

for %%F in ("%ARCHIVE%.part") do if "%%~zF"=="1110492962" goto downloaded
echo Downloading the Hexsync GUI v3 assets ^(1.03 GiB^)...
curl.exe --fail --location --retry 3 --continue-at - --progress-bar --output "%ARCHIVE%.part" "%URL%"
if errorlevel 1 goto failed

:downloaded
call :verify "%ARCHIVE%.part" || goto corruptPart
move /Y "%ARCHIVE%.part" "%ARCHIVE%" >nul || exit /b 1
goto extract

:local
call :verify "%ARCHIVE%" || goto corrupt

:extract
echo Extracting the assets...
tar.exe -xf "%ARCHIVE%" -C assets || exit /b 1
call :ready && exit /b 0
echo The extracted assets are incomplete.
exit /b 1

:verify
echo Verifying %~1...
certutil.exe -hashfile "%~1" SHA256 | findstr.exe /i /x "%HASH%" >nul
exit /b %errorlevel%

:corruptPart
echo Incomplete or invalid download. Renaming the partial file so the next run can start fresh.
move /Y "%ARCHIVE%.part" "%ARCHIVE%.invalid" >nul
exit /b 1

:corrupt
echo Verification failed. Replace the file shown above with a clean copy from:
echo %URL%
exit /b 1

:failed
echo Run fetch-assets.cmd again to resume, or put the ZIP in build\ and retry.
echo %URL%
exit /b 1

:ready
rem Only files embedded by the resource compiler are required to build.
for %%F in ("assets\Avatar.jpg") do if not "%%~zF"=="198208" exit /b 1
for %%F in ("assets\Backdrop.jpg") do if not "%%~zF"=="662824" exit /b 1
for %%F in ("assets\Collectibles.bin") do if not "%%~zF"=="120600739" exit /b 1
for %%F in ("assets\Detach.png") do if not "%%~zF"=="4238" exit /b 1
for %%F in ("assets\Equipment.bin") do if not "%%~zF"=="89650" exit /b 1
for %%F in ("assets\Esp.bin") do if not "%%~zF"=="18730" exit /b 1
for %%F in ("assets\Exhibit.bin") do if not "%%~zF"=="42613068" exit /b 1
for %%F in ("assets\Finishes.bin") do if not "%%~zF"=="10711249" exit /b 1
for %%F in ("assets\GloveMotion.bin") do if not "%%~zF"=="1105947" exit /b 1
for %%F in ("assets\Gloves.bin") do if not "%%~zF"=="1393522" exit /b 1
for %%F in ("assets\Hexsync.ico") do if not "%%~zF"=="19575" exit /b 1
for %%F in ("assets\Library.bin") do if not "%%~zF"=="583772019" exit /b 1
for %%F in ("assets\NotoSans-Medium.ttf") do if not "%%~zF"=="566428" exit /b 1
for %%F in ("assets\NotoSans.ttf") do if not "%%~zF"=="569208" exit /b 1
for %%F in ("assets\Pairing.bin") do if not "%%~zF"=="7882382" exit /b 1
for %%F in ("assets\Porcelain.bin") do if not "%%~zF"=="63552767" exit /b 1
for %%F in ("assets\Semibold.ttf") do if not "%%~zF"=="572924" exit /b 1
for %%F in ("assets\Skies.bin") do if not "%%~zF"=="290768" exit /b 1
for %%F in ("assets\Solid.ttf") do if not "%%~zF"=="426112" exit /b 1
for %%F in ("assets\Studio.bin") do if not "%%~zF"=="12582948" exit /b 1
for %%F in ("assets\StudioDetails.bin") do if not "%%~zF"=="177187377" exit /b 1
for %%F in ("assets\Textile.bin") do if not "%%~zF"=="268700726" exit /b 1
for %%F in ("assets\Weave.bin") do if not "%%~zF"=="13527165" exit /b 1
exit /b 0
