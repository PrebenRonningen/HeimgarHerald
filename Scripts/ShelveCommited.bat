@echo off
rem =====================================================================
rem  Shelve.bat - Perforce-style shelving for git
rem
rem  Captures everything on this branch that is NOT on the remote:
rem      - working tree modifications (staged and unstaged)
rem      - untracked files
rem      - commits made locally but not yet pushed
rem
rem  Copies into  <GIT_SHELVE_ROOT>\<Branch>[_<Label>]  preserving
rem  the repo-relative directory structure, plus:
rem      info.txt               branch, base ref, commit, timestamp
rem      manifest.txt           status + path for every entry
rem      shelve.patch           git diff --binary <base>  (tracked only)
rem      unpushed.bundle        real git objects for <base>..HEAD
rem      unpushed_commits.txt   readable log of those commits
rem
rem  The base ref is the branch's upstream (@{u}). With -w, or when no
rem  upstream is configured, the base falls back to HEAD and only
rem  working-tree state is captured.
rem
rem  It does NOT touch your working tree or the index. Shelving is a pure
rem  copy-out; reverting afterwards is your call.
rem
rem  Usage:
rem      Shelve.bat                       shelve everything not pushed
rem      Shelve.bat -w                    working tree only (base = HEAD)
rem      Shelve.bat -b origin/main        explicit base ref
rem      Shelve.bat -m WipCamera          shelve with a label suffix
rem      Shelve.bat -y                    overwrite existing shelf, no prompt
rem      Shelve.bat -l                    list shelves
rem      Shelve.bat -r                    restore <Branch>
rem      Shelve.bat -r main_Wip           restore a named shelf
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
set "BASEREF="
set "WORKTREEONLY=0"
set "ASSUMEYES=0"

rem ---------------------------------------------------------------- args
:parseargs
if "%~1"=="" goto argsdone
if /i "%~1"=="-m"       ( set "LABEL=%~2"      & shift & shift & goto parseargs )
if /i "%~1"=="-f"       ( set "FILTER=%~2"     & shift & shift & goto parseargs )
if /i "%~1"=="-b"       ( set "BASEREF=%~2"    & shift & shift & goto parseargs )
if /i "%~1"=="-w"       ( set "WORKTREEONLY=1" & shift & goto parseargs )
if /i "%~1"=="-y"       ( set "ASSUMEYES=1"    & shift & goto parseargs )
if /i "%~1"=="-l"       ( set "MODE=list"      & shift & goto parseargs )
if /i "%~1"=="-r"       ( set "MODE=restore"   & shift & goto parseargs )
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

rem RAWBRANCH keeps slashes (needed for refs); BRANCH is sanitised for paths
set "RAWBRANCH="
for /f "usebackq delims=" %%B in (`git symbolic-ref --short -q HEAD 2^>nul`) do set "RAWBRANCH=%%B"
if "!RAWBRANCH!"=="" (
    for /f "usebackq delims=" %%B in (`git rev-parse --short HEAD 2^>nul`) do set "RAWBRANCH=detached-%%B"
)
set "BRANCH=!RAWBRANCH!"
set "BRANCH=!BRANCH:/=_!"
set "BRANCH=!BRANCH:\=_!"

if /i "!MODE!"=="list"    goto do_list
if /i "!MODE!"=="restore" goto do_restore

rem =====================================================================
rem  Resolve the base ref
rem =====================================================================
set "CAPTURECOMMITS=1"

if "!WORKTREEONLY!"=="1" (
    set "BASEREF=HEAD"
    set "CAPTURECOMMITS=0"
)

if "!BASEREF!"=="" (
    for /f "usebackq delims=" %%U in (`git rev-parse --abbrev-ref --symbolic-full-name @{u} 2^>nul`) do set "BASEREF=%%U"
)

if "!BASEREF!"=="" (
    echo   [WARN] No upstream configured for '!RAWBRANCH!'.
    echo          Falling back to HEAD - unpushed commits will NOT be captured.
    echo          Use  -b origin/main  to set a base explicitly.
    echo.
    set "BASEREF=HEAD"
    set "CAPTURECOMMITS=0"
)

git rev-parse --verify --quiet "!BASEREF!^{commit}" >nul 2>&1
if errorlevel 1 ( echo [ERROR] Base ref '!BASEREF!' does not resolve to a commit. & exit /b 1 )

if /i "!BASEREF!"=="HEAD" set "CAPTURECOMMITS=0"

rem =====================================================================
rem  SHELVE
rem =====================================================================
set "DEST=%GIT_SHELVE_ROOT%\!BRANCH!"
if not "!LABEL!"=="" set "DEST=!DEST!_!LABEL!"

set /a AHEAD=0
for /f "usebackq delims=" %%N in (`git rev-list --count "!BASEREF!..HEAD" 2^>nul`) do set /a AHEAD=%%N

echo.
echo   repo    : !ROOT!
echo   branch  : !RAWBRANCH!
echo   base    : !BASEREF!
echo   ahead   : !AHEAD! commit(s)
echo   shelf   : !DEST!
echo.

rem bail early if there is genuinely nothing to capture
set "HASCHANGES=0"
for /f "usebackq delims=" %%L in (`git -c core.quotepath^=false diff --name-only --no-renames "!BASEREF!" 2^>nul`) do set "HASCHANGES=1"
for /f "usebackq delims=" %%L in (`git -c core.quotepath^=false ls-files --others --exclude-standard 2^>nul`) do set "HASCHANGES=1"
if !AHEAD! gtr 0 set "HASCHANGES=1"
if "!HASCHANGES!"=="0" (
    echo   Nothing to shelve - branch matches !BASEREF! and tree is clean.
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
set "BASESHA="
for /f "usebackq delims=" %%S in (`git rev-parse HEAD 2^>nul`) do set "HEADSHA=%%S"
for /f "usebackq delims=" %%S in (`git rev-parse "!BASEREF!" 2^>nul`) do set "BASESHA=%%S"
> "!INFO!" (
    echo repo=!ROOT!
    echo branch=!RAWBRANCH!
    echo base_ref=!BASEREF!
    echo base_commit=!BASESHA!
    echo head_commit=!HEADSHA!
    echo commits_ahead=!AHEAD!
    echo created=%DATE% %TIME%
)
type nul > "!MANIFEST!"

set /a COPIED=0
set /a DELETED=0
set /a FAILED=0

rem ---- tracked paths differing from base (includes unpushed commits) ----
for /f "usebackq delims=" %%L in (`git -c core.quotepath^=false diff --name-only --no-renames "!BASEREF!" 2^>nul`) do (
    set "REL=%%L"
    call :copyone "M " "!REL!"
)

rem ---- untracked files ----
for /f "usebackq delims=" %%L in (`git -c core.quotepath^=false ls-files --others --exclude-standard 2^>nul`) do (
    set "REL=%%L"
    call :copyone "A " "!REL!"
)

rem ---- patch covering every tracked change since base ----
git diff --binary "!BASEREF!" > "!DEST!\shelve.patch" 2>nul

rem ---- real git objects for the unpushed commits ----
if "!CAPTURECOMMITS!"=="1" if !AHEAD! gtr 0 (
    git log --oneline --no-decorate "!BASEREF!..HEAD" > "!DEST!\unpushed_commits.txt" 2>nul
    git bundle create "!DEST!\unpushed.bundle" "!RAWBRANCH!" "^!BASEREF!" >nul 2>&1
    if errorlevel 1 (
        echo   [WARN] Could not write unpushed.bundle - commits are still in shelve.patch.
    )
)

echo.
echo   Shelved !COPIED! file(s), !DELETED! deletion(s) recorded.
if !FAILED! gtr 0 echo   !FAILED! file(s) FAILED to copy - check the log above.
if "!CAPTURECOMMITS!"=="1" if !AHEAD! gtr 0 echo   Bundled !AHEAD! unpushed commit(s).
echo   -^> !DEST!
echo.
echo   Recover commits with:
echo     git fetch "!DEST!\unpushed.bundle" !RAWBRANCH!:!RAWBRANCH!_shelved
echo.
exit /b 0

rem ------------------------------------------------- copy a single path
:copyone
set "CSTAT=%~1"
set "CREL=%~2"
set "CWIN=!CREL:/=\!"
set "CSRC=!ROOT!\!CWIN!"

>> "!MANIFEST!" echo !CSTAT! !CREL!

if exist "!CSRC!" (
    set "SRCDIR=" & set "DSTDIR=" & set "FNAME="
    for %%F in ("!CSRC!") do (
        set "SRCDIR=%%~dpF"
        set "FNAME=%%~nxF"
    )
    for %%F in ("!DEST!\!CWIN!") do set "DSTDIR=%%~dpF"

    robocopy "!SRCDIR!." "!DSTDIR!." "!FNAME!" /NJH /NJS /NP /NDL /NFL /R:1 /W:1 >nul
    if errorlevel 8 (
        set /a FAILED+=1
        echo   [FAIL] !CREL!
    ) else (
        set /a COPIED+=1
        echo   [ !CSTAT!] !CREL!
    )
) else (
    set /a DELETED+=1
    echo   [ D ] !CREL!  ^(deleted^)
)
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
    set "EXTRA="
    if exist "%%~fD\manifest.txt" (
        for /f %%C in ('type "%%~fD\manifest.txt" ^| find /c /v ""') do set "CNT=%%C"
    )
    if exist "%%~fD\unpushed.bundle" set "EXTRA= + commits"
    echo     %%~nxD   ^(!CNT! files!EXTRA!^)
)
echo.
exit /b 0

rem =====================================================================
rem  RESTORE  (files only - commits are recovered via git fetch)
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
if exist "!SRC!\unpushed.bundle" (
    echo.
    echo   This shelf also contains commits. Restore them with:
    echo     git fetch "!SRC!\unpushed.bundle" ^<branch^>:^<branch^>_shelved
    echo   ^(branch name is in info.txt^)
)
echo.
exit /b 0

rem =====================================================================
:usage
echo.
echo   Shelve.bat - Perforce-style shelving for git
echo.
echo     Shelve.bat                       shelve everything not pushed
echo     Shelve.bat -w                    working tree only ^(base = HEAD^)
echo     Shelve.bat -b origin/main        explicit base ref
echo     Shelve.bat -m WipCamera          shelve with a label suffix
echo     Shelve.bat -y                    overwrite existing shelf without prompting
echo     Shelve.bat -l                    list shelves
echo     Shelve.bat -r ShelfName          restore a shelf ^(defaults to current branch^)
echo     Shelve.bat -r -f Substring       restore only paths matching Substring
echo.
echo   Shelf root: %GIT_SHELVE_ROOT%
echo   Override via the GIT_SHELVE_ROOT environment variable.
echo.
exit /b 1