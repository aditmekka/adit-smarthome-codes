@echo off
rem install_libraries.cmd - link the bundled Arduino libraries into the
rem Arduino IDE sketchbook. Windows only; no Python or other runtime needed.
rem
rem   git submodule update --init --recursive
rem   install_libraries.cmd
rem
rem Options:
rem   --sketchbook PATH   Arduino sketchbook folder (default: auto-detect)
rem   --copy              copy the libraries instead of linking them
rem   --remove            remove the links this script created
rem   --force             replace an existing library of the same name
rem   --dry-run           show what would happen
rem
rem Restart the Arduino IDE after installing or removing libraries.

setlocal EnableDelayedExpansion
set "ARGS=%*"
set "HERE=%~dp0"
set "LIB_SRC=%HERE%libraries"
set "SKETCHBOOK="
set "MODE=install"
set "COPY=0"
set "FORCE=0"
set "DRYRUN=0"

:parse
if "%~1"=="" goto parsed
if /i "%~1"=="--sketchbook" goto opt_sketchbook
if /i "%~1"=="--remove" goto opt_remove
if /i "%~1"=="--copy" goto opt_copy
if /i "%~1"=="--force" goto opt_force
if /i "%~1"=="--dry-run" goto opt_dryrun
if /i "%~1"=="--help" goto usage
if /i "%~1"=="-h" goto usage
echo Unknown option: %~1
goto usage

:opt_sketchbook
if "%~2"=="" (
    echo --sketchbook needs a path
    goto fail
)
set "SKETCHBOOK=%~2"
shift
shift
goto parse

:opt_remove
set "MODE=remove"
shift
goto parse

:opt_copy
set "COPY=1"
shift
goto parse

:opt_force
set "FORCE=1"
shift
goto parse

:opt_dryrun
set "DRYRUN=1"
shift
goto parse

:usage
echo Usage: install_libraries.cmd [--sketchbook PATH] [--copy] [--remove] [--force] [--dry-run]
goto fail

:parsed
if not exist "%LIB_SRC%" (
    echo Missing library folder: %LIB_SRC%
    goto fail
)

set "COUNT=0"
set "MISSING="
for /d %%D in ("%LIB_SRC%\*") do (
    set /a COUNT+=1
    if not exist "%%~fD\library.properties" set "MISSING=!MISSING! %%~nxD"
)
if %COUNT%==0 (
    echo No libraries found in %LIB_SRC%
    goto fail
)
if defined MISSING (
    echo Library submodules are not checked out:!MISSING!
    echo Run: git submodule update --init --recursive
    goto fail
)

if defined SKETCHBOOK goto have_sketchbook
if defined ARDUINO_SKETCHBOOK (
    set "SKETCHBOOK=%ARDUINO_SKETCHBOOK%"
    goto have_sketchbook
)
where arduino-cli >nul 2>&1
if not errorlevel 1 (
    for /f "usebackq delims=" %%I in (`arduino-cli config get directories.user 2^>nul`) do set "SKETCHBOOK=%%I"
    if defined SKETCHBOOK goto have_sketchbook
)
set "SKETCHBOOK=%USERPROFILE%\Documents\Arduino"
if defined OneDrive if exist "%OneDrive%\Documents\Arduino" set "SKETCHBOOK=%OneDrive%\Documents\Arduino"
if not exist "%SKETCHBOOK%" (
    echo Could not find the Arduino sketchbook.
    echo Pass it explicitly: install_libraries.cmd --sketchbook "C:\path\to\Arduino"
    goto fail
)

:have_sketchbook
set "DEST=%SKETCHBOOK%\libraries"
echo Sketchbook: %SKETCHBOOK%
echo Libraries:  %LIB_SRC%
echo.

if /i "%MODE%"=="remove" (
    for /d %%D in ("%LIB_SRC%\*") do call :remove_one "%%~fD" "%%~nxD"
    echo.
    echo Restart the Arduino IDE.
    goto done
)

if "%DRYRUN%"=="0" if not exist "%DEST%" mkdir "%DEST%"
for /d %%D in ("%LIB_SRC%\*") do call :install_one "%%~fD" "%%~nxD"
echo.
echo Restart the Arduino IDE, then open a sketch from arduino-sketch.
goto done


:install_one
set "SRC=%~1"
set "FOLDER=%~2"
set "LIBNAME=%FOLDER%"
set "LIBVER=?"
for /f "usebackq tokens=1,* delims==" %%A in ("%SRC%\library.properties") do (
    if /i "%%A"=="name" set "LIBNAME=%%B"
    if /i "%%A"=="version" set "LIBVER=%%B"
)

set "EXISTING="
set "EXVER="
for /d %%E in ("%DEST%\*") do (
    if exist "%%~fE\library.properties" (
        set "EXNAME="
        set "EXVERLOCAL=?"
        for /f "usebackq tokens=1,* delims==" %%A in ("%%~fE\library.properties") do (
            if /i "%%A"=="name" set "EXNAME=%%B"
            if /i "%%A"=="version" set "EXVERLOCAL=%%B"
        )
        if /i "!EXNAME!"=="!LIBNAME!" (
            set "EXISTING=%%~fE"
            set "EXVER=!EXVERLOCAL!"
        )
    )
)

if defined EXISTING (
    if /i "!EXVER!"=="!LIBVER!" (
        echo   %FOLDER%  v%LIBVER%  already present
        exit /b 0
    )
    if "%FORCE%"=="0" (
        echo   %FOLDER%  v%LIBVER%  version mismatch: !EXISTING! is v!EXVER!; use --force
        exit /b 0
    )
    set "TARGET=!EXISTING!"
) else (
    set "TARGET=%DEST%\%FOLDER%"
)

if "%DRYRUN%"=="1" (
    if "%COPY%"=="1" (echo   %FOLDER%  v%LIBVER%  would copy) else (echo   %FOLDER%  v%LIBVER%  would link)
    exit /b 0
)

if exist "%TARGET%" (
    fsutil reparsepoint query "%TARGET%" >nul 2>&1
    if errorlevel 1 (
        rmdir /s /q "%TARGET%"
    ) else (
        rmdir "%TARGET%"
    )
)

if "%COPY%"=="1" (
    xcopy /e /i /y /q "%SRC%" "%TARGET%" >nul
    if errorlevel 1 (
        echo   %FOLDER%  v%LIBVER%  FAILED to copy
        exit /b 1
    )
    echo   %FOLDER%  v%LIBVER%  copied
) else (
    mklink /j "%TARGET%" "%SRC%" >nul
    if errorlevel 1 (
        echo   %FOLDER%  v%LIBVER%  FAILED to link
        exit /b 1
    )
    echo   %FOLDER%  v%LIBVER%  linked
)
exit /b 0


:remove_one
set "FOLDER=%~2"
set "TARGET=%DEST%\%FOLDER%"
if not exist "%TARGET%" (
    echo   %FOLDER%  not present
    exit /b 0
)
fsutil reparsepoint query "%TARGET%" >nul 2>&1
if errorlevel 1 (
    echo   %FOLDER%  not a link; leaving it alone
    exit /b 0
)
fsutil reparsepoint query "%TARGET%" 2>nul | findstr /i /c:"%LIB_SRC%\%FOLDER%" >nul
if errorlevel 1 (
    echo   %FOLDER%  not a link to this repo; leaving it alone
    exit /b 0
)
if "%DRYRUN%"=="1" (
    echo   %FOLDER%  would remove
    exit /b 0
)
rmdir "%TARGET%"
echo   %FOLDER%  removed
exit /b 0


:done
if not defined ARGS pause
exit /b 0

:fail
if not defined ARGS pause
exit /b 1
