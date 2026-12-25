rem Finds the "DayZ Tools" folder on any drive. Set DAYZ_TOOLS yourself to skip the search.
if not "%DAYZ_TOOLS%"=="" if exist "%DAYZ_TOOLS%\Bin\DsUtils\DSSignFile.exe" exit /b 0
for %%D in (C D E F G H I J K L M N O Q R S T U V W X Y Z) do for %%P in ("SteamLibrary" "Steam" "Program Files (x86)\Steam" "Games\Steam" "Games\SteamLibrary") do if exist "%%D:\%%~P\steamapps\common\DayZ Tools\Bin\DsUtils\DSSignFile.exe" set "DAYZ_TOOLS=%%D:\%%~P\steamapps\common\DayZ Tools"
if not exist "%DAYZ_TOOLS%\Bin\DsUtils\DSSignFile.exe" exit /b 1
exit /b 0
