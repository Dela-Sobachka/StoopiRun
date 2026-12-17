@echo off
setlocal
cd /d "%~dp0"
if not defined UE59_ROOT set "UE59_ROOT=%USERPROFILE%\Epic Games\UE_5.9"
if not exist "%UE59_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" set "UE59_ROOT=%ProgramFiles%\Epic Games\UE_5.9"
if not exist "%UE59_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" (
 echo Set UE59_ROOT to the UE_5.9 installation directory.
 pause
 exit /b 1
)
if not exist Saved\Temp mkdir Saved\Temp
set "TEMP=%~dp0Saved\Temp"
set "TMP=%TEMP%"
set "DOTNET_CLI_HOME=%TEMP%"
set "UE-LocalDataCachePath=%~dp0DerivedDataCache"
if not exist Binaries\Win64\UnrealEditor-StoopiRun.dll (
 call "%UE59_ROOT%\Engine\Build\BatchFiles\Build.bat" StoopiRunEditor Win64 Development "-Project=%~dp0StoopiRun.uproject" -WaitMutex "-Log=%TEMP%\Build.log"
 if errorlevel 1 (
  pause
  exit /b 1
 )
)
"%UE59_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0StoopiRun.uproject" -game -dx11 -windowed -ResX=1280 -ResY=720 "-DDC=(EnginePak=InstalledEnginePak,Disk=(Type=FileSystem,Path=%%GAMEDIR%%DerivedDataCache))" -NoZenAutoLaunch "-UserDir=%~dp0Saved\Local" %*
