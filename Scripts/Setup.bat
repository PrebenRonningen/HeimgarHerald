@echo off
setlocal enabledelayedexpansion

echo =========================================
echo * Unreal Engine 5.8.4 Build Tools Setup *
echo =========================================
echo.
echo This will install the latest compatible versions of:
echo - Visual Studio 2022 Build Tools
echo - MSVC C++ Compiler (14.44)
echo - Windows 11 SDK (26100)
echo - .NET Framework 4.8 SDK
echo.
echo Total download size: ~8-10 GB
echo Installation time: 15-30 minutes
echo.

REM Check if running as administrator
REM net session >nul 2>&1
REM if %errorLevel% neq 0 (
REM     echo ERROR: This script requires administrator privileges.
REM     echo Please right-click setup.bat and select "Run as administrator"
REM     echo.
REM     pause
REM     exit /b 1
REM )

REM Create and enter temp directory
set "TempDir=%~dp0TempDir"
if not exist "%TempDir%" mkdir "%TempDir%"
cd /d "%TempDir%"

set "MSVC_ID=Microsoft.VisualStudio.Component.VC.14.44.17.14.x86.x64"
set "NETFX_ID=Microsoft.Net.Component.4.8.SDK"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "REBOOT="

echo [1/2] Preparing Visual Studio Build Tools 2022 installer...
echo.

REM Download VS Build Tools installer
set "VS_INSTALLER=vs_buildtools.exe"
set "VS_URL=https://aka.ms/vs/17/release/vs_BuildTools.exe"

if not exist "%VS_INSTALLER%" (
    echo Downloading Visual Studio Build Tools installer...
    curl -f -L -o "%VS_INSTALLER%" "%VS_URL%" --progress-bar
    if !errorLevel! neq 0 (
        echo ERROR: Failed to download Visual Studio Build Tools installer
        pause
        exit /b 1
    )
    echo Download complete.
    echo.
)

echo [2/2] Installing Visual Studio Build Tools 2022...
echo (Visual Studio Installer window may appear - this is normal)
echo.

REM If Build Tools 2022 is already installed, update it and add the components to it
set "VS_MODE="
set "EXISTING="
if exist "%VSWHERE%" for /f "usebackq delims=" %%i in (`call "%VSWHERE%" -latest -products Microsoft.VisualStudio.Product.BuildTools -version "[17.0,18.0)" -property installationPath`) do set "EXISTING=%%i"
if defined EXISTING (
    echo Existing Build Tools found, updating...
    "%VS_INSTALLER%" update --installPath "!EXISTING!" --quiet --wait --norestart
    if !errorLevel! equ 3010 set "REBOOT=1"
    set VS_MODE=modify --installPath "!EXISTING!" --channelId VisualStudio.17.Release
)

REM Install VS Build Tools for UE 5.8.4
"%VS_INSTALLER%" !VS_MODE! --quiet --wait --norestart ^
    --add Microsoft.MSBuild ^
    --add Microsoft.VisualStudio.Workload.VCTools ^
    --add Microsoft.VisualStudio.Workload.MSBuildTools ^
    --add Microsoft.VisualStudio.Component.CoreBuildTools ^
    --add Microsoft.VisualStudio.Component.Windows10SDK ^
    --add Microsoft.VisualStudio.Component.Windows11SDK.26100 ^
    --add Microsoft.VisualStudio.Component.VC.CoreBuildTools ^
    --add Microsoft.VisualStudio.ComponentGroup.NativeDesktop.Core ^
    --add %MSVC_ID% ^
    --add %NETFX_ID% ^
    --includeRecommended

set "CODE=!errorLevel!"
if "!CODE!"=="3010" (
    set "REBOOT=1"
    set "CODE=0"
)
if !CODE! neq 0 (
    echo ERROR: Visual Studio Build Tools installation failed with exit code !CODE!
    echo.
    echo Possible reasons:
    echo - Installation was cancelled
    echo - Insufficient disk space
    echo - Network connection issues
    echo - Not running as administrator
    echo.
    pause
    goto :cleanup
)

echo Visual Studio Build Tools installed successfully.
echo.

echo.
echo =========================================
echo *       Verifying Installation...       *
echo =========================================
echo.

REM Verify MSVC 14.44 is installed
call :find_component %MSVC_ID%
if defined FOUND (
    echo [OK] MSVC compiler installed
    for /d %%i in ("!FOUND!\VC\Tools\MSVC\*") do (
        echo     Version: %%~nxi
    )
) else (
    echo [WARNING] Could not verify MSVC installation
    pause
)

REM Verify Windows SDK 26100 is installed
set "WINSDK_BASE=%ProgramFiles(x86)%\Windows Kits\10\Include"
if exist "!WINSDK_BASE!\10.0.26100.0" (
    echo [OK] Windows SDK installed
    for /d %%i in ("%WINSDK_BASE%\10.0.*") do (
        echo     Version: %%~nxi
    )
) else (
    echo [WARNING] Could not verify Windows SDK installation
    pause
)

REM Verify .NET Framework 4.8 SDK is installed
call :find_component %NETFX_ID%
if defined FOUND (
    echo [OK] .NET Framework 4.8 SDK installed
) else (
    echo [WARNING] Could not verify .NET Framework 4.8 SDK installation
    pause
)

echo.
echo =========================================
echo *            Setup Complete!            *
echo =========================================
echo Your system is now configured for Unreal Engine 5.8.4 development.
echo.
echo All components are using versions compatible with UE 5.8.4.
echo.
if defined REBOOT echo Restart your PC before building.

pause

echo.
echo =========================================
echo *            Instructions               *
echo =========================================
echo.
echo Next steps:
echo     1. Open your Unreal Engine project (.uproject file)
echo     2. If prompted to rebuild modules, click "Yes"
echo     3. The editor will compile automatically using the installed tools
echo.
echo Note: First compile may take 5-10 minutes.
echo.

pause

echo.
echo Cleaning up...
echo.

cd /d "%~dp0"
rmdir /s /q "%TempDir%"

echo Temporary files deleted.
echo.

choice /c YN /m "Setup complete! Delete setup script? (Y/N)"
if errorlevel 2 goto :no_delete
if errorlevel 1 goto :do_delete

:do_delete

echo.
echo This script will now delete itself.
echo.

for /F "tokens=1 delims=# " %%a in ('
  "prompt #$H# & echo on & for %%b in (1) do rem"
') do set "BS=%%a"

<nul set /p "=3.."
timeout /t 1 /nobreak >nul
<nul set /p "=%BS%%BS%%BS%2.."
timeout /t 1 /nobreak >nul
<nul set /p "=%BS%%BS%%BS%1.."
timeout /t 1 /nobreak >nul
<nul set /p "=%BS%%BS%%BS%Goodbye, World!"
timeout /t 1 /nobreak >nul

(goto) 2>nul & del "%~f0"

:no_delete
exit /b 0

:cleanup
cd /d "%~dp0"
rmdir /s /q "%TempDir%"
exit /b 1

REM Sets FOUND to a VS 2022 install path that has the given component
:find_component
set "FOUND="
if not exist "%VSWHERE%" exit /b 1
for /f "usebackq delims=" %%i in (`call "%VSWHERE%" -latest -products * -version "[17.0,18.0)" -requires %~1 -property installationPath`) do set "FOUND=%%i"
exit /b 0