# Local Configuration (gitignored)

Copy this file to `config.local.md` and adapt paths for your machine.

```markdown
# AutoFocus VR - Local Config

## MO2 mod directory (where the plugin gets deployed)
mod_dir = "C:/MO2/mods/AutoFocus VR"

## SKSE log folder (game directory, for log verification)
skse_log_dir = "C:/Games/Steam/steamapps/common/Skyrim VR/My Games/Skyrim VR/SKSE"

## Skyrim VR install directory
game_dir = "C:/Games/Steam/steamapps/common/Skyrim VR"
```

## Deployment (after build)

```powershell
# From repo root
$preset = "relwithdebuginfo"  # or debug
$modDir = "C:/MO2/mods/AutoFocus VR"  # from config.local.md

# Copy DLL + PDB
Copy-Item "build/$preset/AutoFocusVR.dll" "$modDir/SKSE/Plugins/" -Force
Copy-Item "build/$preset/AutoFocusVR.pdb" "$modDir/SKSE/Plugins/" -Force

# Update meta.ini version
$version = (Get-Content "build/$preset/__AutoFocusVRPlugin.cpp" -Raw) -match 'REL::Version\s+(\d+\.\d+\.\d+\.\d+)' ? $matches[1] : "0.1.0.0"
if (-not (Test-Path "$modDir/meta.ini")) { New-Item "$modDir/meta.ini" -ItemType File -Force | Out-Null }
$ini = Get-Content "$modDir/meta.ini" -Raw
if ($ini -match '\[General\]') {
    $ini = $ini -replace '(?s)(?<=\[General\]\r?\n)version=.*', "version=$version"
} else {
    $ini += "`r`n[General]`r`nversion=$version"
}
Set-Content "$modDir/meta.ini" $ini
```