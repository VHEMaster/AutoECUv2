[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [ValidateSet('CM7', 'CM4', 'CM7_BL', 'DualCore')]
    [string]$Target,
    [string]$LaunchFile,
    [string]$Image,
    [string]$Programmer = $env:CUBEPROGRAMMER_CLI,
    [string]$Serial = $env:STLINK_SN,
    [int]$Frequency = 0,
    [switch]$DryRun
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version 2.0
$scriptDir = $PSScriptRoot
$root = Split-Path -Parent $scriptDir
$projectDirs = @{
    AutoECUv2_CM7_BL = (Join-Path $root 'CM7_BL')
    AutoECUv2_CM7 = (Join-Path $root 'CM7')
    AutoECUv2_CM4 = (Join-Path $root 'CM4')
}
$launchNames = @{
    CM7_BL = 'AutoECUv2_CM7_BL Build_Debug.launch'
    CM7 = 'AutoECUv2_CM7 Build_Debug.launch'
    CM4 = 'AutoECUv2_CM4 Build_Debug.launch'
    DualCore = 'AutoEcuV2_DualCore Debug.launch'
}
$launchDirs = @($scriptDir, $root, (Join-Path $root 'CM7'), (Join-Path $root 'CM4'), (Join-Path $root '.launch'))
if ($env:CUBEIDE_WORKSPACE) {
    $launchDirs += Join-Path $env:CUBEIDE_WORKSPACE '.metadata\.plugins\org.eclipse.debug.core\.launches'
}

function Find-Launch([string]$Name, [string]$PreferredDir) {
    if (-not $Name.EndsWith('.launch', [StringComparison]::OrdinalIgnoreCase)) {
        $Name += '.launch'
    }
    if ([IO.Path]::IsPathRooted($Name)) {
        return (Get-Item -LiteralPath $Name).FullName
    }
    foreach ($dir in @($PreferredDir) + $launchDirs) {
        if (-not $dir) { continue }
        $path = Join-Path $dir $Name
        if (Test-Path -LiteralPath $path -PathType Leaf) {
            return (Get-Item -LiteralPath $path).FullName
        }
    }
    throw "Launch not found: $Name. Save it as a shared launch file, or set CUBEIDE_WORKSPACE / use -LaunchFile."
}

function Resolve-Image([string]$Path, [string]$Project) {
    if (-not $projectDirs.ContainsKey($Project)) {
        throw "Unsupported launch project: $Project"
    }
    $dir = $projectDirs[$Project]
    $Path = $Path.Replace('/', '\')
    if ($Path -match '^\$\{workspace_loc:[\\/]?([^\\/}]+)[\\/]([^}]+)\}(.*)$') {
        if (-not $projectDirs.ContainsKey($Matches[1])) { throw "Unknown workspace project: $Path" }
        $Path = Join-Path $projectDirs[$Matches[1]] ($Matches[2] + $Matches[3])
    } elseif ($Path -match '^\$\{workspace_loc:[\\/]?([^\\/}]+)\}[\\/](.+)$') {
        if (-not $projectDirs.ContainsKey($Matches[1])) { throw "Unknown workspace project: $Path" }
        $Path = Join-Path $projectDirs[$Matches[1]] $Matches[2]
    } elseif ($Path.StartsWith('${ProjDirPath}')) {
        $Path = Join-Path $dir ($Path.Substring(14).TrimStart('\'))
    } elseif ($Path.StartsWith('${project_loc}')) {
        $Path = Join-Path $dir ($Path.Substring(14).TrimStart('\'))
    } elseif (-not [IO.Path]::IsPathRooted($Path)) {
        $Path = Join-Path $dir $Path
    }
    if ($Path.Contains('${')) { throw "Unresolved Eclipse variable: $Path" }
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) {
        throw "Image not found: $Path. Build the selected configuration in CubeIDE first."
    }
    return (Get-Item -LiteralPath $Path).FullName
}

function Read-Launch([string]$Path, [string[]]$Parents = @()) {
    if ($Parents -contains $Path) { throw "Recursive launch group: $Path" }
    [xml]$xml = Get-Content -LiteralPath $Path -Raw
    $attrs = @{}
    foreach ($node in $xml.SelectNodes('/launchConfiguration/*[@key and @value]')) {
        $attrs[$node.GetAttribute('key')] = $node.GetAttribute('value')
    }
    $type = $xml.DocumentElement.GetAttribute('type')
    if ($type -eq 'org.eclipse.debug.core.groups.GroupLaunchConfigurationType') {
        $prefix = 'org.eclipse.debug.core.launchGroup.'
        $indices = @($attrs.Keys | ForEach-Object {
            if ($_ -match '^org\.eclipse\.debug\.core\.launchGroup\.(\d+)\.name$') { [int]$Matches[1] }
        } | Sort-Object)
        foreach ($index in $indices) {
            $key = "$prefix$index."
            if ($attrs[$key + 'enabled'] -eq 'false') { continue }
            $child = Find-Launch $attrs[$key + 'name'] (Split-Path -Parent $Path)
            Read-Launch $child ($Parents + $Path)
        }
        return
    }
    if ($type -ne 'com.st.stm32cube.ide.mcu.debug.launch.launchConfigurationType') {
        throw "Unsupported launch type in $Path : $type"
    }
    $prefix = 'com.st.stm32cube.ide.mcu.debug.'
    $device = $attrs['org.eclipse.cdt.debug.gdbjtag.core.jtagDeviceId']
    if ($device -and $device -ne 'com.st.stm32cube.ide.mcu.debug.stlink') {
        throw "Not an ST-LINK launch: $Path ($device)"
    }
    if ($attrs[$prefix + 'launch.swd_mode'] -eq 'false') { throw "Not an SWD launch: $Path" }
    $sn = ''
    if (-not $Serial -and $attrs[$prefix + 'stlink.stlink_check_serial_number'] -eq 'true') {
        $sn = $attrs[$prefix + 'stlink.stlink_txt_serial_number']
        if (-not $sn) { throw "ST-LINK serial number enabled but empty: $Path" }
    }
    $project = $attrs['org.eclipse.cdt.launch.PROJECT_ATTR']
    $program = $attrs['org.eclipse.cdt.launch.PROGRAM_NAME']
    $loadList = $attrs[$prefix + 'launch.loadList']
    if (-not $loadList) { throw "Missing CubeIDE Startup loadList: $Path" }
    $items = @((ConvertFrom-Json -InputObject $loadList).fItems)
    foreach ($item in $items) {
        if ($item.fDownload -ne $true) { continue }
        $name = $item.fProjectName
        $image = $item.fPath
        if ($item.PSObject.Properties['fIsFromMainTab'] -and $item.fIsFromMainTab) {
            if ($project) { $name = $project }
            if ($program) { $image = $program }
        }
        if (-not $name -or -not $image) { throw "Incomplete download entry in $Path" }
        # A single-core command never flashes the other core, even if the launch lists it.
        if ($Target -ne 'DualCore' -and $name -ne "AutoECUv2_$Target") { continue }
        [pscustomobject]@{
            Project = $name
            Image = (Resolve-Image $image $name)
            Serial = $sn
            Launch = $Path
        }
    }
}

function Test-FlashImage([string]$Path, [string]$Project) {
    if ([IO.Path]::GetExtension($Path) -ne '.elf') { throw "Expected ELF: $Path" }
    switch ($Project) {
        'AutoECUv2_CM7_BL' { $start = 0x08000000; $end = 0x08040000 }
        'AutoECUv2_CM7' { $start = 0x08040000; $end = 0x08100000 }
        'AutoECUv2_CM4' { $start = 0x08100000; $end = 0x08200000 }
        default { throw "Unknown flash range for $Project" }
    }
    $reader = [IO.BinaryReader]::new([IO.File]::OpenRead($Path))
    try {
        $ident = $reader.ReadBytes(16)
        if ($ident.Length -ne 16 -or $ident[0] -ne 0x7f -or $ident[1] -ne 69 -or
            $ident[2] -ne 76 -or $ident[3] -ne 70 -or $ident[4] -ne 1 -or $ident[5] -ne 1) {
            throw "Expected little-endian ELF32: $Path"
        }
        $reader.BaseStream.Position = 18
        if ($reader.ReadUInt16() -ne 40) { throw "Not an ARM ELF: $Path" }
        $reader.BaseStream.Position = 28
        $phoff = $reader.ReadUInt32()
        $reader.BaseStream.Position = 42
        $phsize = $reader.ReadUInt16()
        $phnum = $reader.ReadUInt16()
        if ($phsize -lt 32 -or $phnum -eq 0 -or ([long]$phoff + [long]$phsize * $phnum) -gt $reader.BaseStream.Length) {
            throw "Invalid ELF program header: $Path"
        }
        $found = $false
        for ($i = 0; $i -lt $phnum; $i++) {
            $reader.BaseStream.Position = [long]$phoff + [long]$i * $phsize
            $kind = $reader.ReadUInt32()
            $offset = $reader.ReadUInt32()
            $null = $reader.ReadUInt32() # Virtual address
            $address = [long]$reader.ReadUInt32() # Physical / load address
            $size = [long]$reader.ReadUInt32()
            if ($kind -ne 1 -or $size -eq 0) { continue }
            if (([long]$offset + $size) -gt $reader.BaseStream.Length) { throw "Truncated ELF segment: $Path" }
            if ($address -lt $start -or ($address + $size) -gt $end) {
                throw ('ELF load segment outside {0} flash bank: 0x{1:X8}, {2} bytes ({3})' -f $Project,$address,$size,$Path)
            }
            $found = $true
        }
        if (-not $found) { throw "No nonempty flash load segment: $Path" }
    } finally { $reader.Dispose() }
}

function Find-Programmer {
    if ($Programmer) {
        if (Test-Path -LiteralPath $Programmer -PathType Leaf) { return (Get-Item -LiteralPath $Programmer).FullName }
        $cmd = Get-Command $Programmer -CommandType Application -ErrorAction SilentlyContinue
        if ($cmd) { return $cmd.Source }
        throw "CubeProgrammer CLI not found: $Programmer"
    }
    $cmd = Get-Command STM32_Programmer_CLI.exe -CommandType Application -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    $dirs = @($env:ProgramFiles, ${env:ProgramFiles(x86)}) | Where-Object { $_ }
    foreach ($dir in $dirs) {
        $path = Join-Path $dir 'STMicroelectronics\STM32Cube\STM32CubeProgrammer\bin\STM32_Programmer_CLI.exe'
        if (Test-Path -LiteralPath $path -PathType Leaf) { return $path }
    }
    # CubeIDE bundles the CLI in its ST-LINK server plugin.
    $patterns = @('C:\ST\STM32CubeIDE*\STM32CubeIDE\plugins\com.st.stm32cube.ide.mcu.externaltools.cubeprogrammer.win32*\tools\bin\STM32_Programmer_CLI.exe')
    foreach ($dir in $dirs) {
        $patterns += Join-Path $dir 'STMicroelectronics\STM32CubeIDE*\STM32CubeIDE\plugins\com.st.stm32cube.ide.mcu.externaltools.cubeprogrammer.win32*\tools\bin\STM32_Programmer_CLI.exe'
    }
    $candidate = Get-ChildItem -Path $patterns -File -ErrorAction SilentlyContinue | Sort-Object FullName -Descending | Select-Object -First 1
    if ($candidate) { return $candidate.FullName }
    if ($DryRun) { return 'STM32_Programmer_CLI.exe' }
    throw 'STM32_Programmer_CLI.exe not found. Set CUBEPROGRAMMER_CLI to its full path.'
}

try {
    if ($Frequency -lt 0) { throw 'Frequency must be in kHz (positive, or 0 for default).' }
    if ($Image) {
        if ($Target -eq 'DualCore' -or $LaunchFile) { throw '-Image requires one core and no -LaunchFile.' }
        $launch = '(explicit ELF)'
        $entries = @([pscustomobject]@{
            Project = "AutoECUv2_$Target"
            Image = (Get-Item -LiteralPath $Image).FullName
            Serial = ''
            Launch = $launch
        })
    } else {
        if ($LaunchFile) { $launch = Find-Launch $LaunchFile (Get-Location).Path }
        else { $launch = Find-Launch $launchNames[$Target] $scriptDir }
        $entries = @(Read-Launch $launch)
    }
    $images = @($entries | Group-Object Project | ForEach-Object {
        $unique = @($_.Group.Image | Sort-Object -Unique)
        if ($unique.Count -ne 1) { throw "Multiple different download images for $($_.Name)" }
        $_.Group[0]
    })
    $required = @(if ($Target -eq 'DualCore') { 'AutoECUv2_CM4'; 'AutoECUv2_CM7' } else { "AutoECUv2_$Target" })
    if ($images.Count -ne $required.Count) { throw "Expected download-enabled images for: $($required -join ', ')" }
    foreach ($name in $required) {
        if ($name -notin @($images.Project)) { throw "No download-enabled image for $name" }
    }
    $serials = @($entries.Serial | Where-Object { $_ } | Sort-Object -Unique)
    if (-not $Serial) {
        if ($serials.Count -gt 1) { throw 'Launch configurations select different ST-LINK probes. Specify -Serial explicitly.' }
        if ($serials.Count -eq 1) { $Serial = $serials[0] }
    }
    $cli = Find-Programmer
    # Both cores share physical flash. Use the CM7 access port for all writes.
    $cliArgs = @('-c', 'port=SWD', 'mode=UR', 'ap=0')
    if ($Serial) { $cliArgs += "sn=$Serial" }
    if ($Frequency -gt 0) { $cliArgs += "freq=$Frequency" }
    Write-Host "Launch: $launch"
    foreach ($name in $required) {
        $entry = $images | Where-Object { $_.Project -eq $name }
        Test-FlashImage $entry.Image $name
        Write-Host "$name : $($entry.Image)"
        $cliArgs += @('-w', $entry.Image, '-v')
    }
    # CM7 starts CM4 explicitly after clock initialization. Keep CM4 held at reset.
    $cliArgs += @('-ob', 'BCM4=0', 'BCM7=1')
    $cliArgs += '-rst'
    Write-Host ('Command: "{0}" {1}' -f $cli, (($cliArgs | ForEach-Object { if ($_ -match '\s') { '"' + $_ + '"' } else { $_ } }) -join ' '))
    if ($DryRun) { Write-Host 'Dry run: no device connection or flashing.'; exit 0 }
    & $cli @cliArgs
    $code = $LASTEXITCODE
    if ($code -ne 0) { Write-Host "CubeProgrammer failed (exit code $code)." -ForegroundColor Red; exit $code }
    Write-Host "Flashing completed: $Target" -ForegroundColor Green
    exit 0
} catch {
    Write-Host $_.Exception.Message -ForegroundColor Red
    exit 1
}
