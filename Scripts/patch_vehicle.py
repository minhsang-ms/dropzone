from pathlib import Path
p=Path(r'E:/Game/Pubg/DropZonePrototype/Source/BoomerShooter/Character/BoomerShooterCharacter.cpp')
s=p.read_text()
start=s.index('void ABoomerShooterCharacter::UseMedKit()')
body_start=s.index('\tif (bInVehicle)', start)
body_end=s.index('\n\tif (MedKits > 0', body_start)
new='''\tif (bInVehicle)
\t{
\t\tif (VehicleFuelCans > 0)
\t\t{
\t\t\tVehicleFuelCans -= 1;
\t\t\tVehicleFuel = FMath::Min(100.0f, VehicleFuel + 25.0f);
\t\t\tif (GEngine) GEngine->AddOnScreenDebugMessage(44, 2.0f, FColor::Green, TEXT("Vehicle refueled +25%"));
\t\t\treturn;
\t\t}
\t\tif (VehicleRepairKits > 0 && IsValid(CurrentVehicle))
\t\t{
\t\t\tVehicleRepairKits -= 1;
\t\t\tAWeapon::RepairVehicle(CurrentVehicle);
\t\t\tif (GEngine) GEngine->AddOnScreenDebugMessage(44, 2.0f, FColor::Green, TEXT("Vehicle repaired"));
\t\t\treturn;
\t\t}
\t}
'''
p.write_text(s[:body_start]+new+s[body_end:],encoding='utf-8')
