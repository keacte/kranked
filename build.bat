@echo off
setlocal
cd /d "%~dp0"
title Tri-Circuit GT - build

where cmake >nul 2>nul
if errorlevel 1 (
  echo.
  echo  CMake was not found.
  echo  Open "x64 Native Tools Command Prompt for VS" from the Start menu,
  echo  go to this folder and run build.bat from there.
  echo.
  pause
  exit /b 1
)
where git >nul 2>nul
if errorlevel 1 (
  echo.
  echo  Git was not found. Install Git for Windows from https://git-scm.com/download/win
  echo  then open a new command prompt and run build.bat again.
  echo.
  pause
  exit /b 1
)

echo.
echo  [1/3] Configuring (the first run downloads JUCE, a few minutes)...
cmake -S . -B build -A x64 || goto :fail

echo.
echo  [2/3] Building the VST3 and the standalone app (5-15 minutes the first time)...
cmake --build build --config Release --target TriCircuitGT_VST3 TriCircuitGT_Standalone || goto :fail

echo.
echo  [3/3] Copying the plugin to %USERPROFILE%\VST3
set "DEST=%USERPROFILE%\VST3"
if not exist "%DEST%" mkdir "%DEST%"
if exist "%DEST%\Tri-Circuit GT.vst3" rmdir /s /q "%DEST%\Tri-Circuit GT.vst3"
xcopy /E /I /Y /Q "build\TriCircuitGT_artefacts\Release\VST3\Tri-Circuit GT.vst3" "%DEST%\Tri-Circuit GT.vst3" >nul || goto :fail

echo.
echo  Done.
echo    Plugin:     %DEST%\Tri-Circuit GT.vst3
echo    Standalone: %~dp0build\TriCircuitGT_artefacts\Release\Standalone\Tri-Circuit GT.exe
echo.
echo  In REAPER: Options ^> Preferences ^> Plug-ins ^> VST, add %DEST% to the VST plug-in paths,
echo  then click "Re-scan". Full steps are in README.md.
echo.
pause
exit /b 0

:fail
echo.
echo  Build failed. Scroll up for the first error message, and see "If the build fails" in README.md.
echo.
pause
exit /b 1
