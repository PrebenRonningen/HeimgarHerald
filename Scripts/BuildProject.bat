@echo off
setlocal EnableExtensions DisableDelayedExpansion

rem Works from the project root or one folder below it (e.g. Scripts).
rem Builds the editor target, then launches the editor.

rem Frame cap applied at editor launch. Leave empty for no cap.
set "MAX_FPS="

rem Check this script's own folder first, then the one above.
set "ROOT=%~dp0"
if not exist "%ROOT%*.uproject" for %%I in ("%~dp0..") do set "ROOT=%%~fI\"
set "UPROJECT="
set "TARGETFILE="
set "TARGET="
set "ASSOC="
set "ENGINE="

for %%F in ("%ROOT%*.uproject") do set "UPROJECT=%%~fF"
if not defined UPROJECT (
    echo ERROR: No .uproject found in this script's folder or the one above it.
    goto :fail
)

rem ProjectName.Target.cs is the game target, ProjectNameEditor.Target.cs the editor target.
for %%F in ("%ROOT%Source\*Editor.Target.cs") do set "TARGETFILE=%%~nF"
if defined TARGETFILE for %%F in ("%TARGETFILE%") do set "TARGET=%%~nF"
if defined TARGET goto :findengine

rem Content-only project: nothing to build, unless a project plugin ships source.
dir /s /b "%ROOT%Plugins\*.Build.cs" >nul 2>&1
if not errorlevel 1 (
    echo ERROR: Plugins contain C++ source, but there is no *Editor.Target.cs in Source.
    goto :fail
)

:findengine

for /f "usebackq delims=" %%V in (`powershell -NoProfile -Command "(Get-Content -Raw -LiteralPath $env:UPROJECT | ConvertFrom-Json).EngineAssociation"`) do set "ASSOC=%%V"
if not defined ASSOC (
    echo ERROR: No EngineAssociation found in .uproject.
    goto :fail
)

rem Launcher install
for /f "tokens=2,*" %%A in ('reg query "HKLM\SOFTWARE\EpicGames\Unreal Engine\%ASSOC%" /v InstalledDirectory 2^>nul') do if "%%A"=="REG_SZ" set "ENGINE=%%B"

rem Registered source build
if not defined ENGINE for /f "tokens=2,*" %%A in ('reg query "HKCU\SOFTWARE\Epic Games\Unreal Engine\Builds" /v "%ASSOC%" 2^>nul') do if "%%A"=="REG_SZ" set "ENGINE=%%B"

if not defined ENGINE (
    echo ERROR: Unreal Engine "%ASSOC%" is not installed or registered on this machine.
    goto :fail
)
set "ENGINE=%ENGINE:/=\%"

if not defined TARGET goto :launch

tasklist /fi "imagename eq UnrealEditor.exe" 2>nul | find /i "UnrealEditor.exe" >nul
if not errorlevel 1 (
    echo ERROR: Close the Unreal Editor first, then run this again.
    goto :fail
)

echo Building %TARGET% with engine "%ENGINE%"
call "%ENGINE%\Engine\Build\BatchFiles\Build.bat" %TARGET% Win64 Development -Project="%UPROJECT%" -WaitMutex
if errorlevel 1 (
    echo.
    echo BUILD FAILED. Send a programmer the output above, or this log:
    echo %LOCALAPPDATA%\UnrealBuildTool\Log.txt
    goto :fail
)

:launch
set "EDITOR_ARGS="
if defined MAX_FPS set "EDITOR_ARGS=-ExecCmds="t.MaxFPS %MAX_FPS%""
start "" "%ENGINE%\Engine\Binaries\Win64\UnrealEditor.exe" "%UPROJECT%" %EDITOR_ARGS%
exit /b 0

:fail
echo.
pause
exit /b 1