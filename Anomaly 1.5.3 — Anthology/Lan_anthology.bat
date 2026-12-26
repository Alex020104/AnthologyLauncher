@echo off
setlocal EnableExtensions
cd /d "%~dp0"

set "ENGINE=bin\AnomalyDX11.exe"
set "GAMEDATA=gamedata"
set "FS_CONFIG=fsgame.ltx"
set "LAN_FS_CONFIG=fsgame_lan.ltx"
set "LAN_ARCHIVE=lan_anthology\anthology_lan.xdb0"
set "LAN_CONFIG=appdata\lan_user.ltx"

rem AppID 480 (Spacewar) is only for Steamworks development/testing.
if not defined STEAM_APP_ID set "STEAM_APP_ID=480"

rem Set to 0 if the invite overlay should not open after server creation.
if not defined STEAM_AUTO_INVITE set "STEAM_AUTO_INVITE=1"

rem Use "Lan_anthology.bat --steam" to require Steam instead of silently
rem falling back to DirectPlay LAN when the client is not initialized.
set "STEAM_REQUIRED=0"
if /I "%~1"=="--steam" set "STEAM_REQUIRED=1"

if not exist "%ENGINE%" (
    echo ERROR: "%ENGINE%" was not found.
    pause
    exit /b 1
)

if not exist "%GAMEDATA%" (
    echo ERROR: "%GAMEDATA%" was not found.
    pause
    exit /b 1
)

if not exist "%FS_CONFIG%" (
    echo ERROR: "%FS_CONFIG%" was not found.
    pause
    exit /b 1
)

if not exist "%LAN_ARCHIVE%" (
    echo ERROR: "%LAN_ARCHIVE%" was not found.
    pause
    exit /b 1
)

for %%A in ("%LAN_ARCHIVE%") do if %%~zA LEQ 0 (
    echo ERROR: "%LAN_ARCHIVE%" is empty.
    pause
    exit /b 1
)

copy /y "%FS_CONFIG%" "%LAN_FS_CONFIG%" >nul
if errorlevel 1 (
    echo ERROR: Could not create "%LAN_FS_CONFIG%".
    pause
    exit /b 1
)

>>"%LAN_FS_CONFIG%" echo.
>>"%LAN_FS_CONFIG%" echo $lan_anthology$ = false ^| false ^| $fs_root$ ^| lan_anthology\

if /I "%~1"=="--check" (
    echo Unified LAN/Steam launcher check: PASS
    echo Engine:   %ENGINE%
    echo Gamedata: %GAMEDATA%
    echo Archive:  %LAN_ARCHIVE%
    echo FS LTX:   %LAN_FS_CONFIG%
    echo Steam AppID: %STEAM_APP_ID%
    echo Auto invite: %STEAM_AUTO_INVITE%
    echo Steam required mode: use --steam
    if exist "bin\steam_api64.dll" (
        echo Steam API: present
    ) else (
        echo Steam API: missing - the same engine will use DirectPlay LAN
    )
    exit /b 0
)

if not exist "bin\steam_api64.dll" (
    echo INFO: Steam runtime was not found. Starting DirectPlay LAN mode.
)

if not exist "appdata" mkdir "appdata"

> "%LAN_CONFIG%" (
    echo cfg_load user
    echo g_use_tracers on
    echo render_short_tracers 1
    echo allow_silencer_hide_tracer 0
    echo sv_no_auth_check 1
    echo sv_ignore_version_mismatch 1
    echo bind speech_menu_0 kC
    echo bind speech_menu_1 kZ
    echo bind sprint_toggle kX
    echo bind buy_menu kB
    echo bind_console buy_menu kB
)

powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -Command "$enginePath = Join-Path (Get-Location) $env:ENGINE; $engineArgs = @('-fsltx', $env:LAN_FS_CONFIG, '-ltx', 'lan_user.ltx'); if ($env:STEAM_APP_ID) { $engineArgs += @('-steam_app_id', $env:STEAM_APP_ID) }; if ($env:STEAM_AUTO_INVITE -eq '1') { $engineArgs += '-steam_auto_invite' }; if ($env:STEAM_REQUIRED -eq '1') { $engineArgs += '-steam_required' }; Start-Process -FilePath $enginePath -ArgumentList $engineArgs -WorkingDirectory (Get-Location)"
if errorlevel 1 (
    echo ERROR: Failed to start "%ENGINE%".
    pause
    exit /b 1
)

endlocal & exit /b 0
