<#
Build ALTITUDE for Windows on a Windows PC: a folder with ALTITUDE.exe, a ZIP of it, and an installer.
  powershell -ExecutionPolicy Bypass -File Tools\Windows\package.ps1 [-Config Shipping|Development] [-UERoot "C:\Program Files\Epic Games\UE_5.8"] [-Fab D:\AltitudeFab] [-CheckOnly] [-NoInstaller]
Needs Unreal Engine 5.8, Visual Studio 2022 17.14 or 2026 with "Game development with C++", Git LFS, about 120 GB free, and the Fab files listed in ArtSource\Fab\files.txt.
Unreal cannot make Windows games on a Mac, so this script only runs on Windows. -Payload <folder> skips Unreal and makes the ZIP and installer from a finished folder.
#>
param([ValidateSet('Shipping', 'Development')][string]$Config = 'Shipping', [string]$UERoot = $env:UE_ROOT, [string]$Fab = $env:ALTITUDE_FAB, [string]$Payload = '', [switch]$CheckOnly, [switch]$NoInstaller)
$ErrorActionPreference = 'Stop'; Set-StrictMode -Version 2; $Root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path; $Bad = @()
$Version = ((Get-Content (Join-Path $Root 'Config\DefaultGame.ini')) -match '^ProjectVersion=' | Select-Object -First 1) -replace '^ProjectVersion=', ''; if (-not $Version) { throw 'No ProjectVersion in Config\DefaultGame.ini' }
$OutDir = Join-Path $Root 'Packaged\Windows'; $Tag = if ($Config -eq 'Shipping') { '' } else { '-dev' }; $Name = "ALTITUDE-$Version-windows$Tag"
function Step($Text) { Write-Host "== $Text" }

# Fab files are not in Git, because their licence does not let them be shared as files. Copy them in from a folder of your own if one is given.
$List = Get-Content (Join-Path $Root 'ArtSource\Fab\files.txt') | Where-Object { $_ -and -not $_.StartsWith('#') }
if ($Fab -and -not $Payload) { Step "Copying Fab files from $Fab"; robocopy $Fab (Join-Path $Root 'Content') /E /XO /NFL /NDL /NJH /NJS /NP | Out-Null; if ($LASTEXITCODE -ge 8) { throw "Copying the Fab files failed ($LASTEXITCODE)" }; $global:LASTEXITCODE = 0 }

if (-not $Payload) {
    Step 'Checking this computer'
    if (-not $UERoot) { $UERoot = @('C:\Program Files\Epic Games\UE_5.8', 'D:\Epic Games\UE_5.8') | Where-Object { Test-Path $_ } | Select-Object -First 1 }
    $Uat = if ($UERoot) { Join-Path $UERoot 'Engine\Build\BatchFiles\RunUAT.bat' } else { '' }
    if (-not $Uat -or -not (Test-Path $Uat)) { $Bad += 'Unreal Engine 5.8 not found. Set UE_ROOT to its folder.' }
    $Where = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"; $Vs = if (Test-Path $Where) { & $Where -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationVersion } else { '' }
    if (-not $Vs) { $Bad += 'Visual Studio with the C++ tools not found. Unreal 5.8 asks for 2022 17.14 or 2026.' } else { Write-Host "Visual Studio $Vs" }
    $Pointer = Get-ChildItem (Join-Path $Root 'Content') -Recurse -Include *.uasset, *.umap -File | Where-Object { $_.Length -lt 200 } | Select-Object -First 1; if ($Pointer) { $Bad += "Large files are still placeholders, for example $($Pointer.Name). Run: git lfs pull" }
    $Missing = @($List | Where-Object { -not (Test-Path (Join-Path $Root (($_ -split ' ', 2)[1] -replace '/', '\'))) }); if ($Missing.Count) { $Bad += "$($Missing.Count) of $($List.Count) Fab files are missing, for example $(($Missing[0] -split ' ', 2)[1]). See ASSETS.md, or pass -Fab <folder>." }
    $Free = [math]::Round((Get-PSDrive ((Split-Path $Root -Qualifier).TrimEnd(':'))).Free / 1GB); if ($Free -lt 60) { $Bad += "Only $Free GB free. The build needs about 60 GB, and 120 GB the first time." }
    if ($Bad.Count) { $Bad | ForEach-Object { Write-Host "MISSING: $_" }; exit 2 }
    Write-Host 'Everything needed is here'; if ($CheckOnly) { exit 0 }
    Step "Building, cooking and packing ($Config)"; $Stage = Join-Path $Root 'Saved\StagedBuilds'
    & $Uat BuildCookRun "-project=$(Join-Path $Root 'Altitude.uproject')" -noP4 -platform=Win64 "-clientconfig=$Config" -build -cook -stage -pak -iostore -compressed -prereqs -unattended -utf8output -nodebuginfo "-stagingdirectory=$Stage"; if ($LASTEXITCODE) { throw "Unreal stopped with code $LASTEXITCODE. The log is in the engine's Engine\Programs\AutomationTool\Saved\Logs folder." }
    $Payload = Join-Path $Stage 'Windows'
}
if (-not (Test-Path $Payload)) { throw "Nothing was made at $Payload" }
Step 'Collecting the game'; $Game = Join-Path $OutDir $Name; if (Test-Path $Game) { Remove-Item $Game -Recurse -Force }; New-Item $OutDir -ItemType Directory -Force | Out-Null; Copy-Item $Payload $Game -Recurse
$Exe = Join-Path $Game 'Altitude.exe'; if (-not (Test-Path $Exe)) { throw 'Altitude.exe is not in the finished game' }; Rename-Item $Exe 'ALTITUDE_.exe'; Rename-Item (Join-Path $Game 'ALTITUDE_.exe') 'ALTITUDE.exe'
Get-ChildItem $Game -Recurse -Include *.pdb, Manifest_*.txt -File | Remove-Item -Force
Step 'Making the ZIP'; $Zip = "$Game.zip"; if (Test-Path $Zip) { Remove-Item $Zip }; tar.exe -a -c -f $Zip -C $OutDir $Name; if ($LASTEXITCODE) { throw 'The ZIP could not be made' }
$Made = @($Zip)
if (-not $NoInstaller) {
    Step 'Making the installer'; $Iscc = @((Get-Command iscc.exe -ErrorAction SilentlyContinue | ForEach-Object Source), "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe", "$env:ProgramFiles\Inno Setup 6\ISCC.exe") | Where-Object { $_ -and (Test-Path $_) } | Select-Object -First 1
    if ($Iscc) { & $Iscc /Qp "/DAppVersion=$Version" "/DGameDir=$Game" "/DOutDir=$OutDir" "/DOutName=$Name-setup" (Join-Path $PSScriptRoot 'altitude.iss'); if ($LASTEXITCODE) { throw 'Inno Setup failed' }; $Made += Get-ChildItem $OutDir -Filter "$Name-setup*" -File | Where-Object Extension -in '.exe', '.bin' | ForEach-Object FullName }
    else { Write-Host 'Inno Setup 6 is not installed, so there is no installer. The ZIP works without it. Free from https://jrsoftware.org/isinfo.php' }
}
Step 'Checksums'; $Made | ForEach-Object { '{0}  {1}' -f (Get-FileHash $_ -Algorithm SHA256).Hash.ToLower(), (Split-Path $_ -Leaf) } | Tee-Object (Join-Path $OutDir "$Name.sha256")
$Made | ForEach-Object { Write-Host ('MADE {0} {1:N1} MB' -f (Split-Path $_ -Leaf), ((Get-Item $_).Length / 1MB)) }; Write-Host 'WINDOWS PACKAGE OK'
