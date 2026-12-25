@echo off
rem Builds the models, textures and sounds. Needs DayZ Tools (Steam) and a mounted P: drive. Ends with install.bat.
rem Only needed the first time and when something in DFB other than the scripts has changed.
setlocal
cd /d "%~dp0"
call "%~dp0find_tools.cmd"
if errorlevel 1 echo DayZ Tools not found. Set DAYZ_TOOLS to its folder.& exit /b 1
echo Using "%DAYZ_TOOLS%"
set "AB=%DAYZ_TOOLS%\Bin\AddonBuilder\AddonBuilder.exe"
set "DS=%DAYZ_TOOLS%\Bin\DsUtils"
set "OUT=%~dp0build\@DraugfjellBunker"
if not exist "%AB%" echo AddonBuilder is missing in DayZ Tools.& exit /b 1
if not exist P:\ echo P: is not mounted. Start DayZ Tools and use Setup Workdrive / Mount P:.& exit /b 1

rem the models point at P:\DFB, binarize has to find the textures there. The scripts have a PBO of their own
robocopy "%~dp0DFB" "P:\DFB" /MIR /XD "%~dp0DFB\scripts" /NJH /NJS /NDL /NFL
if errorlevel 8 echo Copy to P:\DFB failed.& exit /b 1
if exist "P:\DFB\scripts" rmdir /s /q "P:\DFB\scripts"

if not exist "%OUT%\addons" mkdir "%OUT%\addons"
if not exist "%OUT%\keys" mkdir "%OUT%\keys"
if exist "%OUT%\addons\DFB.pbo" del /q "%OUT%\addons\DFB.pbo"
del /q "%OUT%\addons\DFB.pbo.*.bisign" 2>nul
"%AB%" "P:\DFB" "%OUT%\addons" -clear -project=P:\ -prefix=DFB -include="%~dp0include.txt"
if not exist "%OUT%\addons\DFB.pbo" echo No PBO was written. See README, "Packing by hand".& exit /b 1

if not exist "%~dp0build\Draugfjell.biprivatekey" (pushd "%~dp0build" & "%DS%\DSCreateKey.exe" Draugfjell & popd)
"%DS%\DSSignFile.exe" "%~dp0build\Draugfjell.biprivatekey" "%OUT%\addons\DFB.pbo"
copy /y "%~dp0build\Draugfjell.bikey" "%OUT%\keys\" >nul
copy /y "%~dp0mod.cpp" "%OUT%\" >nul
call "%~dp0install.bat"
