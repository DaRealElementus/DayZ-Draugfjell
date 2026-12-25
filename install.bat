@echo off
rem Puts packed\DFB_Scripts.pbo into the built mod, signs it and copies the mod to the game and the server. Takes seconds.
rem Run build.bat once before this. Close the game and the server first.
setlocal
cd /d "%~dp0"
call "%~dp0find_tools.cmd"
if errorlevel 1 echo DayZ Tools not found. Set DAYZ_TOOLS to its folder.& exit /b 1
set "DS=%DAYZ_TOOLS%\Bin\DsUtils"
set "COMMON=%DAYZ_TOOLS%\.."
set "OUT=%~dp0build\@DraugfjellBunker"
if not exist "%OUT%\addons\DFB.pbo" echo The mod is not built yet. Run build.bat first.& exit /b 1
findstr /m /c:"gameScriptModule" "%OUT%\addons\DFB.pbo" >nul
if not errorlevel 1 echo DFB.pbo is from an older version that still has the scripts inside. Run build.bat once.& exit /b 1
if not exist "%~dp0build\Draugfjell.biprivatekey" echo The signing key is missing. Run build.bat first.& exit /b 1

copy /y "%~dp0packed\DFB_Scripts.pbo" "%OUT%\addons\" >nul
if errorlevel 1 echo Could not copy DFB_Scripts.pbo. Are the game and the server closed?& exit /b 1
del /q "%OUT%\addons\DFB_Scripts.pbo.*.bisign" 2>nul
"%DS%\DSSignFile.exe" "%~dp0build\Draugfjell.biprivatekey" "%OUT%\addons\DFB_Scripts.pbo"
if not exist "%OUT%\addons\DFB_Scripts.pbo.Draugfjell.bisign" echo Signing DFB_Scripts.pbo failed.& exit /b 1

set "FAILED="
call :deploy "%COMMON%\DayZ"
call :deploy "%COMMON%\DayZServer"
if exist "%COMMON%\DayZServer\keys" copy /y "%OUT%\keys\Draugfjell.bikey" "%COMMON%\DayZServer\keys\" >nul
if defined FAILED exit /b 1
echo Done. Start the server, then the game.
exit /b 0

:deploy
if not exist "%~1" echo Not found, copy build\@DraugfjellBunker there yourself: "%~1"& exit /b 0
robocopy "%OUT%" "%~1\@DraugfjellBunker" /MIR /NJH /NJS /NDL /NFL >nul
if errorlevel 8 echo Copy failed, close the game and the server: "%~1"& set "FAILED=1"& exit /b 0
echo Copied to "%~1\@DraugfjellBunker"
exit /b 0
