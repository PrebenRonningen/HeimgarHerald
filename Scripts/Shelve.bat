@echo off
rem =====================================================================
rem  Shelve.bat - Perforce-style shelving for git
rem
rem  Copies every modified / added / untracked file in the working tree
rem  into  <GIT_SHELVE_ROOT>\<Branch>[_<Label>]  preserving the
rem  repo-relative directory structure, plus:
rem      info.txt      branch, commit, timestamp
rem      manifest.txt  porcelain status + path for every entry
rem      shelve.patch  git diff --binary HEAD (tracked files only)
rem
rem  It does NOT touch your working tree or the index. Shelving is a
rem  pure copy-out; reverting afterwards is your call.
rem
rem  Usage:
rem      Shelve.bat                       shelve current branch
rem      Shelve.bat -m WipCamera          shelve with a label suffix
rem      Shelve.bat -y                    overwrite existing shelf, no prompt
rem      Shelve.bat -l                    list shelves
rem      Shelve.bat -r                    restore <Branch>
rem      Shelve.bat -r main_Wip    restore a named shelf
rem      Shelve.bat -r -f CameraModifier  restore only paths matching substring
rem
rem  Shelf root defaults to %CD%\GitShelves.
rem  Override with the GIT_SHELVE_ROOT environment variable.
rem =====================================================================

setlocal EnableExtensions EnableDelayedExpansion

if not defined GIT_SHELVE_ROOT set "GIT_SHELVE_ROOT=%CD%\GitShelves"

set "MODE=shelve"
set "LABEL="
set "SHELFNAME="
set "FILTER="
set "ASSUMEYES=0"

rem ---------------------------------------------------------------- args
:parseargs
if "%~1"=="" goto argsdone
if /i "%~1"=="-m"       ( set "LABEL=%~2"     & shift & shift & goto parseargs )
if /i "%~1"=="-f"       ( set "FILTER=%~2"    & shift & shift & goto parseargs )
if /i "%~1"=="-y"       ( set "ASSUMEYES=1"   & shift & goto parseargs )
if /i "%~1"=="-l"       ( set "MODE=list"     & shift & goto parseargs )
if /i "%~1"=="-r"       ( set "MODE=restore"  & shift & goto parseargs )
if /i "%~1"=="-h"       ( goto usage )
if /i "%~1"=="--help"   ( goto usage )
if "!SHELFNAME!"=="" if /i "!MODE!"=="restore" ( set "SHELFNAME=%~1" & shift & goto parseargs )
echo [ERROR] Unrecognised argument: %~1
goto usage
:argsdone

rem ------------------------------------------------------------ git repo
where git >nul 2>&1 || ( echo [ERROR] git not found on PATH. & exit /b 1 )

set "ROOT="
for /f "usebackq delims=" %%R in (`git rev-parse --show-toplevel 2^>nul`) do set "ROOT=%%R"
if "!ROOT!"=="" ( echo [ERROR] Not inside a git working tree. & exit /b 1 )
set "ROOT=!ROOT:/=\!"

set "BRANCH="
for /f "usebackq delims=" %%B in (`git symbolic-ref --short -q HEAD 2^>nul`) do set "BRANCH=%%B"
if "!BRANCH!"=="" (
    for /f "usebackq delims=" %%B in (`git rev-parse --short HEAD 2^>nul`) do set "BRANCH=detached-%%B"
)
rem sanitise branch names containing path separators (feature/foo)
set "BRANCH=!BRANCH:/=_!"
set "BRANCH=!BRANCH:\=_!"

if /i "!MODE!"=="list"    goto do_list
if /i "!MODE!"=="restore" goto do_restore

rem =====================================================================
rem  SHELVE
rem =====================================================================
set "DEST=%GIT_SHELVE_ROOT%\!BRANCH!"
if not "!LABEL!"=="" set "DEST=!DEST!_!LABEL!"

echo.
echo   repo    : !ROOT!
echo   branch  : !BRANCH!
echo   shelf   : !DEST!
echo.

rem bail early if there is nothing to do
set "HASCHANGES=0"
for /f "usebackq delims=" %%L in (`git -c core.quotepath^=false status --porcelain -uall`) do set "HASCHANGES=1"
if "!HASCHANGES!"=="0" (
    echo   Working tree is clean - nothing to shelve.
    exit /b 0
)

if exist "!DEST!" (
    if "!ASSUMEYES!"=="0" (
        set "ANSWER="
        set /p "ANSWER=  Shelf already exists. Overwrite it? [y/N] "
        if /i not "!ANSWER!"=="y" ( echo   Aborted. & exit /b 1 )
    )
    rd /s /q "!DEST!" 2>nul
)
md "!DEST!" 2>nul
if not exist "!DEST!" ( echo [ERROR] Could not create shelf directory. & exit /b 1 )

set "MANIFEST=!DEST!\manifest.txt"
set "INFO=!DEST!\info.txt"

set "HEADSHA="
for /f "usebackq delims=" %%S in (`git rev-parse HEAD 2^>nul`) do set "HEADSHA=%%S"
> "!INFO!" (
    echo repo=!ROOT!
    echo branch=!BRANCH!
    echo commit=!HEADSHA!
    echo created=%DATE% %TIME%
)
type nul > "!MANIFEST!"

set /a COPIED=0
set /a DELETED=0
set /a FAILED=0

for /f "usebackq delims=" %%L in (`git -c core.quotepath^=false status --porcelain -uall`) do (
    set "LINE=%%L"
    set "STAT=!LINE:~0,2!"
    set "REL=!LINE:~3!"

    rem rename entries look like:  R  old\path -> new\path
    rem strip through the first " -> " so we keep the path that exists on disk
    set "REL=!REL:* -> =!"

    set "WIN=!REL:/=\!"
    set "SRCFILE=!ROOT!\!WIN!"

    >> "!MANIFEST!" echo !STAT! !REL!

    if exist "!SRCFILE!" (
        set "SRCDIR=" & set "DSTDIR=" & set "FNAME="
        for %%F in ("!SRCFILE!") do (
            set "SRCDIR=%%~dpF"
            set "FNAME=%%~nxF"
        )
        for %%F in ("!DEST!\!WIN!") do set "DSTDIR=%%~dpF"

        robocopy "!SRCDIR!." "!DSTDIR!." "!FNAME!" /NJH /NJS /NP /NDL /NFL /R:1 /W:1 >nul
        if errorlevel 8 (
            set /a FAILED+=1
            echo   [FAIL] !REL!
        ) else (
            set /a COPIED+=1
            echo   [ !STAT! ] !REL!
        )
    ) else (
        rem deleted in the working tree - recorded only, nothing to copy
        set /a DELETED+=1
        echo   [ !STAT! ] !REL!  ^(deleted^)
    )
)

rem patch for tracked changes; --binary so .uasset diffs survive a round trip
git diff --binary HEAD > "!DEST!\shelve.patch" 2>nul

echo.
echo   Shelved !COPIED! file(s), !DELETED! deletion(s) recorded.
if !FAILED! gtr 0 echo   !FAILED! file(s) FAILED to copy - check the log above.
echo   -^> !DEST!
echo.
echo   Note: untracked files are NOT in shelve.patch. The copied tree is
echo         the authoritative record for those.
exit /b 0

rem =====================================================================
rem  LIST
rem =====================================================================
:do_list
if not exist "%GIT_SHELVE_ROOT%" ( echo   No shelves yet ^(%GIT_SHELVE_ROOT% does not exist^). & exit /b 0 )
echo.
echo   Shelves in %GIT_SHELVE_ROOT%:
echo.
for /d %%D in ("%GIT_SHELVE_ROOT%\*") do (
    set "CNT=0"
    if exist "%%~fD\manifest.txt" (
        for /f %%C in ('type "%%~fD\manifest.txt" ^| find /c /v ""') do set "CNT=%%C"
    )
    echo     %%~nxD   ^(!CNT! entries^)
)
echo.
exit /b 0

rem =====================================================================
rem  RESTORE
rem =====================================================================
:do_restore
if "!SHELFNAME!"=="" set "SHELFNAME=!BRANCH!"
set "SRC=%GIT_SHELVE_ROOT%\!SHELFNAME!"
if not exist "!SRC!\manifest.txt" (
    echo [ERROR] No shelf manifest at "!SRC!".
    echo         Run  Shelve.bat -l  to see what is available.
    exit /b 1
)

echo.
echo   restoring: !SRC!
echo   into     : !ROOT!
if not "!FILTER!"=="" echo   filter   : !FILTER!
echo.
if "!ASSUMEYES!"=="0" (
    set "ANSWER="
    set /p "ANSWER=  This overwrites matching files in your working tree. Continue? [y/N] "
    if /i not "!ANSWER!"=="y" ( echo   Aborted. & exit /b 1 )
)

set /a RCOPIED=0
set /a RDELETED=0
set /a RSKIPPED=0

for /f "usebackq delims=" %%L in ("!SRC!\manifest.txt") do (
    set "LINE=%%L"
    set "STAT=!LINE:~0,2!"
    set "REL=!LINE:~3!"
    set "WIN=!REL:/=\!"

    set "MATCH=1"
    if not "!FILTER!"=="" (
        set "MATCH=0"
        echo(!REL! | findstr /i /c:"!FILTER!" >nul && set "MATCH=1"
    )

    if "!MATCH!"=="1" (
        if exist "!SRC!\!WIN!" (
            set "SRCDIR=" & set "DSTDIR=" & set "FNAME="
            for %%F in ("!SRC!\!WIN!") do (
                set "SRCDIR=%%~dpF"
                set "FNAME=%%~nxF"
            )
            for %%F in ("!ROOT!\!WIN!") do set "DSTDIR=%%~dpF"

            robocopy "!SRCDIR!." "!DSTDIR!." "!FNAME!" /NJH /NJS /NP /NDL /NFL /R:1 /W:1 >nul
            if errorlevel 8 (
                echo   [FAIL] !REL!
            ) else (
                set /a RCOPIED+=1
                echo   [restored] !REL!
            )
        ) else (
            rem manifest entry with no file on the shelf = it was a deletion
            if exist "!ROOT!\!WIN!" (
                del /f /q "!ROOT!\!WIN!" >nul 2>&1
                set /a RDELETED+=1
                echo   [deleted ] !REL!
            )
        )
    ) else (
        set /a RSKIPPED+=1
    )
)

echo.
echo   Restored !RCOPIED! file(s), re-deleted !RDELETED!, skipped !RSKIPPED! by filter.
echo.
exit /b 0

rem =====================================================================
:usage
echo.
echo   Shelve.bat - Perforce-style shelving for git
echo.
echo     Shelve.bat                       shelve current branch
echo     Shelve.bat -m WipCamera          shelve with a label suffix
echo     Shelve.bat -y                    overwrite existing shelf without prompting
echo     Shelve.bat -l                    list shelves
echo     Shelve.bat -r [ShelfName]        restore a shelf (defaults to current branch)
echo     Shelve.bat -r -f Substring       restore only paths matching Substring
echo.
echo   Shelf root: %GIT_SHELVE_ROOT%
echo   Override via the GIT_SHELVE_ROOT environment variable.
echo.
exit /b 1