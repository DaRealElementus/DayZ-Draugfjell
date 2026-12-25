@echo off
rem Packs and signs the mod. Needs DayZ Tools (Steam) and a mounted P: drive.
rem   build.bat                      -> build\@DraugfjellBunker
setlocal
cd /d "%~dp0"
if "%DAYZ_TOOLS%"=="" set "DAYZ_TOOLS=C:\Program Files (x86)\Steam\steamapps\common\DayZ Tools"
set "AB=%DAYZ_TOOLS%\Bin\AddonBuilder\AddonBuilder.exe"
set "DS=%DAYZ_TOOLS%\Bin\DsUtils"
set "OUT=%~dp0build\@DraugfjellBunker"
if not exist "%AB%" echo DayZ Tools not found. Set DAYZ_TOOLS to its folder.& exit /b 1
if not exist P:\ echo P: is not mounted. Start DayZ Tools and use Setup Workdrive / Mount P:.& exit /b 1

rem the models point at P:\DFB, binarize has to find the textures there
robocopy "%~dp0DFB" "P:\DFB" /MIR /NJH /NJS /NDL /NFL
if errorlevel 8 echo Copy to P:\DFB failed.& exit /b 1

if not exist "%OUT%\addons" mkdir "%OUT%\addons"
if not exist "%OUT%\keys" mkdir "%OUT%\keys"
"%AB%" "P:\DFB" "%OUT%\addons" -clear -project=P:\ -prefix=DFB -include="%~dp0include.txt"
if not exist "%OUT%\addons\DFB.pbo" echo No PBO was written. See README, "Packing by hand".& exit /b 1

if not exist "%~dp0build\Draugfjell.biprivatekey" (pushd "%~dp0build" & "%DS%\DSCreateKey.exe" Draugfjell & popd)
"%DS%\DSSignFile.exe" "%~dp0build\Draugfjell.biprivatekey" "%OUT%\addons\DFB.pbo"
copy /y "%~dp0build\Draugfjell.bikey" "%OUT%\keys\" >nul
copy /y "%~dp0mod.cpp" "%OUT%\" >nul
echo Done: %OUT%
