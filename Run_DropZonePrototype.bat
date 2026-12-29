@echo off
set PROJECT=E:\Game\Pubg\DropZonePrototype\DropZonePrototype.uproject
for %%P in ("C:\Users\tt\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe" "C:\Program Files\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor.exe") do if exist %%~P (start "DropZonePrototype" "%%~P" "%PROJECT%" & exit /b 0)
echo Unreal Engine 5 Editor was not found in the standard Epic Games folders.
echo Install UE5, then open %PROJECT%
pause
