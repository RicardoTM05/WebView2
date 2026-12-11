# Usage:
#   powershell -ExecutionPolicy Bypass -File .\Build-CPP.ps1 1.1.0         builds version 1.1.0
#   powershell -ExecutionPolicy Bypass -File .\Build-CPP.ps1 1.0.9.7668    builds a pre-release (four numbers)
#   powershell -ExecutionPolicy Bypass -File .\Build-CPP.ps1               builds the version already in WebView2.rc
#
# A version given on the command line is written first to WebView2\WebView2.rc (FILEVERSION and STRPRODUCTVER) and
# to the Version line of every example skin's [Metadata] section, then the build runs. skin_definition.json and the
# output file names follow the .rc, as before.
# The functions can still be loaded on their own: . .\Build-CPP.ps1, then Dist or Dist 1.1.0.
param(
    [Parameter(Position = 0)][string]$Version
)

$msbuild = "C:\Program Files\Microsoft Visual Studio\2022\Community\Msbuild\Current\Bin\MSBuild.exe"

function Add-RMSkinFooter {
    param(
        [Parameter(Mandatory = $true)][string]$ZipPath
    )

    if (!(Test-Path $ZipPath)) {
        throw "ZIP file not found: $ZipPath"
    }

    $zipSize = [long](Get-Item $ZipPath).Length

    try {
        # Use the GitHub Actions method that works
        $sizeBytes = [System.BitConverter]::GetBytes($zipSize)
        Add-Content -Path $ZipPath -Value $sizeBytes -Encoding Byte

        $flags = [byte]0
        Add-Content -Path $ZipPath -Value $flags -Encoding Byte

        $rmskin = [string]"RMSKIN`0"
        Add-Content -Path $ZipPath -Value $rmskin -NoNewLine -Encoding ASCII

        Write-Host "Added RMSKIN footer using GitHub Actions method" -ForegroundColor Green
        return
    }
    catch {
        Write-Host "GitHub Actions method failed, trying FileStream..." -ForegroundColor Yellow
    }

    try {
        $fileStream = [System.IO.File]::OpenWrite($ZipPath)
        $fileStream.Seek(0, [System.IO.SeekOrigin]::End)

        $sizeBytes = [System.BitConverter]::GetBytes($zipSize)
        $fileStream.Write($sizeBytes, 0, $sizeBytes.Length)

        $flagByte = [byte]0
        $fileStream.WriteByte($flagByte)

        $rmskinBytes = [System.Text.Encoding]::ASCII.GetBytes("RMSKIN`0")
        $fileStream.Write($rmskinBytes, 0, $rmskinBytes.Length)

        $fileStream.Close()
        $fileStream.Dispose()

        Write-Host "Added RMSKIN footer using FileStream method" -ForegroundColor Green
    }
    catch {
        if ($fileStream) {
            $fileStream.Close()
            $fileStream.Dispose()
        }
        throw "Failed to add RMSKIN footer: $_"
    }
}

# Reads a text file and remembers its encoding, so it can be written back exactly as it was:
# UTF-16 LE/BE or UTF-8 with their byte-order mark, UTF-8 without one, or the system's ANSI code page.
function Read-TextFile {
    param([Parameter(Mandatory = $true)][string]$Path)

    $bytes = [System.IO.File]::ReadAllBytes((Resolve-Path $Path).Path)

    if ($bytes.Length -ge 2 -and $bytes[0] -eq 0xFF -and $bytes[1] -eq 0xFE) { $enc = New-Object System.Text.UnicodeEncoding($false, $true) }
    elseif ($bytes.Length -ge 2 -and $bytes[0] -eq 0xFE -and $bytes[1] -eq 0xFF) { $enc = New-Object System.Text.UnicodeEncoding($true, $true) }
    elseif ($bytes.Length -ge 3 -and $bytes[0] -eq 0xEF -and $bytes[1] -eq 0xBB -and $bytes[2] -eq 0xBF) { $enc = New-Object System.Text.UTF8Encoding($true) }
    else {
        # No byte-order mark: UTF-8 if the bytes are valid UTF-8, otherwise ANSI (how rc.exe reads such a file)
        try {
            $null = (New-Object System.Text.UTF8Encoding($false, $true)).GetString($bytes)
            $enc = New-Object System.Text.UTF8Encoding($false)
        }
        catch { $enc = [System.Text.Encoding]::Default }
    }

    $preamble = $enc.GetPreamble().Length
    return [pscustomobject]@{
        Text     = $enc.GetString($bytes, $preamble, $bytes.Length - $preamble)
        Encoding = $enc
    }
}

function Write-TextFile {
    param(
        [Parameter(Mandatory = $true)][string]$Path,
        [Parameter(Mandatory = $true)][AllowEmptyString()][string]$Text,
        [Parameter(Mandatory = $true)][System.Text.Encoding]$Encoding
    )

    $body = $Encoding.GetBytes($Text)
    $preamble = $Encoding.GetPreamble()
    $bytes = New-Object byte[] ($preamble.Length + $body.Length)
    [System.Array]::Copy($preamble, 0, $bytes, 0, $preamble.Length)
    [System.Array]::Copy($body, 0, $bytes, $preamble.Length, $body.Length)
    [System.IO.File]::WriteAllBytes((Resolve-Path $Path).Path, $bytes)
}

# Checks a version given on the command line: three or four numbers, each 0 to 65535 (a FILEVERSION limit).
function Test-VersionString {
    param([Parameter(Mandatory = $true)][string]$Ver)

    if ($Ver -notmatch '^\d+(\.\d+){2,3}$') {
        throw "Invalid version '$Ver'. Use three or four numbers: 1.1.0 or 1.0.9.7668"
    }
    foreach ($part in $Ver.Split('.')) {
        if ([int64]$part -gt 65535) { throw "Invalid version '$Ver': each number must be 65535 or less." }
    }
}

# Writes the version to the .rc: STRPRODUCTVER as given, FILEVERSION with four numbers (a fourth 0 for "1.1.0").
function Set-PluginVersion {
    param(
        [Parameter(Mandatory = $true)][string]$RcPath,
        [Parameter(Mandatory = $true)][string]$Ver
    )

    if (!(Test-Path $RcPath)) { throw "Resource file not found: $RcPath" }

    $file = Read-TextFile $RcPath
    $text = $file.Text

    $parts = @($Ver.Split('.'))
    if ($parts.Count -eq 3) { $parts += '0' }
    $fileVersion = $parts -join ','

    $productPattern = '(#define\s+STRPRODUCTVER\s+)"[^"]*"'
    $filePattern = '(FILEVERSION\s+)\d+\s*,\s*\d+\s*,\s*\d+\s*,\s*\d+'
    if ($text -notmatch $productPattern) { throw "STRPRODUCTVER not found in $RcPath" }
    if ($text -notmatch $filePattern) { throw "FILEVERSION not found in $RcPath" }

    $text = [regex]::Replace($text, $productPattern, { param($m) $m.Groups[1].Value + '"' + $Ver + '"' }, 'None')
    $text = [regex]::Replace($text, $filePattern, { param($m) $m.Groups[1].Value + $fileVersion }, 'None')

    Write-TextFile -Path $RcPath -Text $text -Encoding $file.Encoding
    Write-Host "Set $RcPath to version $Ver (FILEVERSION $fileVersion)" -ForegroundColor Green
}

# Writes the version to the Version line of the [Metadata] section of every skin .ini under SkinsPath.
# Other sections are left alone, and each file keeps its encoding (UTF-16 LE for Rainmeter skins).
function Set-SkinVersions {
    param(
        [Parameter(Mandatory = $true)][string]$SkinsPath,
        [Parameter(Mandatory = $true)][string]$Ver
    )

    if (!(Test-Path $SkinsPath)) { throw "Skins folder not found: $SkinsPath" }

    $updated = 0
    foreach ($ini in Get-ChildItem -Path $SkinsPath -Filter *.ini -Recurse -File) {
        $file = Read-TextFile $ini.FullName

        # Split keeping each line's ending, so CRLF/LF stay as they are
        $lines = [regex]::Split($file.Text, '(?<=\n)')
        $section = ''
        $changed = $false

        for ($i = 0; $i -lt $lines.Count; $i++) {
            $line = $lines[$i]
            $header = [regex]::Match($line, '^\s*\[([^\]]+)\]\s*$')
            if ($header.Success) { $section = $header.Groups[1].Value.Trim(); continue }

            if ($section -ieq 'Metadata') {
                $match = [regex]::Match($line, '^([ \t]*Version[ \t]*=[ \t]*)([^\r\n]*?)([ \t]*)(\r?\n)?$', 'IgnoreCase')
                if ($match.Success -and $match.Groups[2].Value -ne $Ver) {
                    $lines[$i] = $match.Groups[1].Value + $Ver + $match.Groups[4].Value
                    $changed = $true
                }
            }
        }

        if ($changed) {
            Write-TextFile -Path $ini.FullName -Text ($lines -join '') -Encoding $file.Encoding
            $updated++
            Write-Host "  $($ini.FullName.Substring((Resolve-Path $SkinsPath).Path.Length + 1))" -ForegroundColor Gray
        }
    }

    Write-Host "Set the [Metadata] Version of $updated skin(s) to $Ver" -ForegroundColor Green
}

function Get-PluginVersion {
    param(
        [Parameter(Mandatory = $true)][string]$RcPath
    )

    if (!(Test-Path $RcPath)) {
        throw "Resource file not found: $RcPath"
    }

    # ReadAllText follows the byte-order mark, so this works whether the .rc is saved as UTF-16 or UTF-8
    $rc = [System.IO.File]::ReadAllText((Resolve-Path $RcPath).Path)

    # STRPRODUCTVER has three or four numbers: "1.1.0" or "1.0.9.7658"
    $product = [regex]::Match($rc, '#define\s+STRPRODUCTVER\s+"(\d+(?:\.\d+){2,3})"')
    if (-not $product.Success) {
        throw "STRPRODUCTVER not found in $RcPath (expected: #define STRPRODUCTVER `"major.minor.patch`" or `"major.minor.patch.build`")"
    }
    $ver = $product.Groups[1].Value
    $partCount = $ver.Split('.').Count

    # FILEVERSION is what Windows shows in the DLL's properties; it must match STRPRODUCTVER:
    # all four numbers when STRPRODUCTVER has four, the first three otherwise
    $file = [regex]::Match($rc, 'FILEVERSION\s+(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)')
    if (-not $file.Success) {
        throw "FILEVERSION not found in $RcPath"
    }
    $fileVer = ((1..$partCount) | ForEach-Object { $file.Groups[$_].Value }) -join '.'
    if ($fileVer -ne $ver) {
        throw "Version mismatch in ${RcPath}: FILEVERSION is $fileVer but STRPRODUCTVER is $ver. Update both."
    }

    return $ver
}

function BumpVersion {
    param(
        [Parameter(Mandatory = $true)][string]$ver
    )

    $skinDefPath = Join-Path (Get-Location).Path "Resources\skin_definition.json"
    
    if (!(Test-Path $skinDefPath)) {
        throw "skin_definition.json not found at: $skinDefPath"
    }

    $skinDef = Get-Content $skinDefPath -Raw | ConvertFrom-Json

    $skinDef.version = $ver
    # Add-Member, so this also works if the file has no "output" entry yet
    $skinDef | Add-Member -NotePropertyName output -NotePropertyValue ".\dist\$($skinDef.name)_v$ver.rmskin" -Force

    ($skinDef | ConvertTo-Json -Depth 10) | Set-Content $skinDefPath -Encoding UTF8

    Write-Host "Bumped skin_definition.json to version $ver (output: $($skinDef.output))" -ForegroundColor Green
}

function New-Package {
    param(
        [Parameter(Mandatory = $true)][string]$RootConfig,
        [string]$OutPath,
        [string]$OutDirectory,
        [string]$OutFile,
        [switch]$Quiet
    )

    $skinDefPath = Join-Path (Get-Location).Path "Resources\skin_definition.json"
    
    if (!(Test-Path $skinDefPath)) {
        throw "skin_definition.json not found at: $skinDefPath"
    }

    $skinDef = Get-Content $skinDefPath -Raw | ConvertFrom-Json

    $pwdRoot = (Get-Location).Path
    $skinDir = if ($skinDef.skinDir) { Join-Path $pwdRoot $skinDef.skinDir } else { Join-Path $pwdRoot "." }
    if (!(Test-Path $skinDir)) {
        throw "skinDir '$skinDir' does not exist."
    }

    $temp = Join-Path ([System.IO.Path]::GetTempPath()) ([System.Guid]::NewGuid().ToString())
    New-Item -ItemType Directory -Path $temp -Force | Out-Null

    if (-not $Quiet) { Write-Host "Using temp directory: $temp" -ForegroundColor Gray }

    $iniLines = @()
    $iniLines += "[rmskin]"
    if ($skinDef.name) { $iniLines += "Name=$($skinDef.name)" }
    if ($skinDef.version) { $iniLines += "Version=$($skinDef.version)" }
    if ($skinDef.author) { $iniLines += "Author=$($skinDef.author)" }
    if ($skinDef.minimumVersion) { $iniLines += "MinimumVersion=$($skinDef.minimumVersion)" }
    if ($skinDef.minimumWindows) { $iniLines += "MinimumWindows=$($skinDef.minimumWindows)" }
    if ($skinDef.load) { $iniLines += "Load=$($skinDef.load)" }
    if ($skinDef.loadType) { $iniLines += "LoadType=$($skinDef.loadType)" }

    foreach ($prop in $skinDef.PSObject.Properties.Name) {
        if ($prop -in @("name","version","author","minimumVersion","minimumWindows","load","loadType","plugins","skinDir","output","headerImage","variableFiles","configPrefix")) { continue }
        $val = $skinDef.$prop
        if ($val) { $iniLines += "$prop=$val" }
    }
    $iniContent = $iniLines -join "`r`n"
    $iniPath = Join-Path $temp "RMSKIN.ini"
    # Use ASCII encoding without trailing newline like GitHub Actions
    $iniContent | Set-Content -Path $iniPath -Encoding ASCII -NoNewline

    if (-not $Quiet) { Write-Host "Created RMSKIN.ini" -ForegroundColor Cyan }

    $skinstemp = Join-Path $temp "Skins"
    New-Item -ItemType Directory -Path $skinstemp -Force | Out-Null
    $destSkinRoot = Join-Path $skinstemp $RootConfig
    New-Item -ItemType Directory -Path $destSkinRoot -Force | Out-Null

    $rootConfigPath = Join-Path $skinDir $RootConfig
    try {
        $rootConfigPath = [System.IO.Path]::GetFullPath($rootConfigPath)
    } catch {

        $cleanRoot = ($RootConfig -replace '^[.][\\/]+','')
        $rootConfigPath = Join-Path $skinDir $cleanRoot
    }

    if (!(Test-Path $rootConfigPath)) {
        throw "RootConfig path '$rootConfigPath' not found."
    }

    $excluded = @(".git", ".gitignore")

    $itemsToCopy = Get-ChildItem -Path $rootConfigPath -Recurse | Where-Object { 
        $relativePath = $_.FullName.Substring($rootConfigPath.Length + 1)
        $shouldExclude = $false
        foreach ($exclude in $excluded) {
            if ($relativePath -like "*$exclude*" -or $_.Name -eq $exclude) {
                $shouldExclude = $true
                break
            }
        }
        -not $shouldExclude
    }

    foreach ($item in $itemsToCopy) {
        $relativePath = $item.FullName.Substring($rootConfigPath.Length + 1)
        $destinationPath = Join-Path $destSkinRoot $relativePath
        $destinationDir = Split-Path $destinationPath -Parent

        if (!(Test-Path $destinationDir)) {
            New-Item -ItemType Directory -Path $destinationDir -Force | Out-Null
        }

        if (-not $item.PSIsContainer) {
            Copy-Item -Path $item.FullName -Destination $destinationPath -Force
        }
    }

    if (-not $Quiet) { Write-Host "Copied skin files from $rootConfigPath" -ForegroundColor Cyan }

    $pluginsTemp = Join-Path $temp "Plugins"
    $pluginsTemp32 = Join-Path $pluginsTemp "32bit"
    $pluginsTemp64 = Join-Path $pluginsTemp "64bit"
    New-Item -ItemType Directory -Path $pluginsTemp -Force | Out-Null
    New-Item -ItemType Directory -Path $pluginsTemp32 -Force | Out-Null
    New-Item -ItemType Directory -Path $pluginsTemp64 -Force | Out-Null

    if ($skinDef.plugins) {
        if (-not $Quiet) { Write-Host "Collecting plugins..." -ForegroundColor Cyan }
        foreach ($plugin in $skinDef.plugins) {

            $x32path = $plugin.x32
            $x64path = $plugin.x64
            if ($x32path) {

                if ($x32path -notmatch '^[A-Za-z]:\\') {
                    $x32path = Join-Path $pwdRoot $x32path
                }
                if (Test-Path $x32path) {

                    if ((Get-Item $x32path).PSIsContainer) {
                        Get-ChildItem -Path $x32path -Filter *.dll -Recurse | ForEach-Object {
                            Copy-Item -Path $_.FullName -Destination $pluginsTemp32 -Force
                        }
                    } else {
                        Copy-Item -Path $x32path -Destination $pluginsTemp32 -Force
                    }
                    if (-not $Quiet) { Write-Host "Copied x32 plugin from $x32path" }
                } else {
                    if (-not $Quiet) { Write-Host "x32 plugin path not found: $x32path" -ForegroundColor Yellow }
                }
            }
            if ($x64path) {
                if ($x64path -notmatch '^[A-Za-z]:\\') {
                    $x64path = Join-Path $pwdRoot $x64path
                }
                if (Test-Path $x64path) {
                    if ((Get-Item $x64path).PSIsContainer) {
                        Get-ChildItem -Path $x64path -Filter *.dll -Recurse | ForEach-Object {
                            Copy-Item -Path $_.FullName -Destination $pluginsTemp64 -Force
                        }
                    } else {
                        Copy-Item -Path $x64path -Destination $pluginsTemp64 -Force
                    }
                    if (-not $Quiet) { Write-Host "Copied x64 plugin from $x64path" }
                } else {
                    if (-not $Quiet) { Write-Host "x64 plugin path not found: $x64path" -ForegroundColor Yellow }
                }
            }
        }
    }

    if ($skinDef.headerImage) {
        $header = $skinDef.headerImage

        if ($header -notmatch '^[A-Za-z]:\\') {
            $possible = Join-Path $pwdRoot $header
            if (Test-Path $possible) { $header = $possible }
        }
        if (Test-Path $header) {
            Copy-Item -Path $header -Destination (Join-Path $temp "RMSKIN.bmp") -Force
            if (-not $Quiet) { Write-Host "Copied header image" -ForegroundColor Cyan }
        } else {
            if (-not $Quiet) { Write-Host "Header image not found: $header" -ForegroundColor Yellow }
        }
    }

    if (-not $Quiet) {
        Write-Host "`nTemp directory contents:" -ForegroundColor Gray
        Get-ChildItem -Path $temp -Recurse | ForEach-Object {
            $relativePath = $_.FullName.Substring($temp.Length + 1)
            Write-Host "  $relativePath" -ForegroundColor Gray
        }
    }

    $zipPath = Join-Path $temp "skin.zip"
    if (Test-Path $zipPath) { Remove-Item $zipPath -Force }

    $tempContents = Get-ChildItem -Path $temp -Exclude "*.zip", "*.rmskin"
    if ($tempContents.Count -eq 0) {
        throw "No content found in temp directory to package"
    }

    if (-not $Quiet) { Write-Host "Creating ZIP archive..." -ForegroundColor Cyan }
    Compress-Archive -Path $tempContents.FullName -DestinationPath $zipPath -Force -CompressionLevel Optimal

    if (!(Test-Path $zipPath)) {
        throw "Failed to create ZIP archive"
    }

    $zipInfo = Get-Item $zipPath
    if ($zipInfo.Length -eq 0) {
        throw "ZIP archive is empty (0 bytes)"
    }

    if (-not $Quiet) { Write-Host "ZIP created successfully ($($zipInfo.Length) bytes)" -ForegroundColor Cyan }

    Add-RMSkinFooter -ZipPath $zipPath
    if (-not $Quiet) { Write-Host "Added RMSKIN footer to ZIP" -ForegroundColor Cyan }

    $filename = $skinDef.name
    if ($skinDef.version) { $filename += " $($skinDef.version)" }
    $filename += ".rmskin"

    if ($skinDef.output) {
        $outCandidate = $skinDef.output

        if ($outCandidate -notmatch '^[A-Za-z]:\\') { $outCandidate = Join-Path $pwdRoot $outCandidate }
        $OutputPath = $outCandidate
    } elseif ($OutPath) {
        $OutputPath = $OutPath
    } else {
        $dir = $env:USERPROFILE + "\Desktop"
        if ($OutDirectory) { $dir = $OutDirectory }
        $OutputPath = Join-Path $dir $filename
    }

    $interimRmskin = Join-Path $temp "skin.rmskin"
    Move-Item -Path $zipPath -Destination $interimRmskin -Force

    if (!(Test-Path $interimRmskin)) {
        throw "Failed to create RMSKIN file"
    }

    $rmskinInfo = Get-Item $interimRmskin
    if ($rmskinInfo.Length -eq 0) {
        throw "RMSKIN file is empty (0 bytes)"
    }

    $outDirPath = Split-Path $OutputPath -Parent
    if (!(Test-Path $outDirPath)) { New-Item -ItemType Directory -Path $outDirPath -Force | Out-Null }

    if (Test-Path $OutputPath) { Remove-Item $OutputPath -Force }

    Move-Item -Path $interimRmskin -Destination $OutputPath -Force

    try {
        Remove-Item -Path $temp -Recurse -Force
    } catch {
        if (-not $Quiet) { Write-Host "Warning: Could not clean up temp directory: $temp" -ForegroundColor Yellow }
    }

    if (!(Test-Path $OutputPath)) {
        throw "Final RMSKIN file was not created at: $OutputPath"
    }

    $finalInfo = Get-Item $OutputPath
    if ($finalInfo.Length -eq 0) {
        throw "Final RMSKIN file is empty (0 bytes): $OutputPath"
    }

    if (-not $Quiet) {
        Write-Host "Created RMSKIN at: $OutputPath ($($finalInfo.Length) bytes)" -ForegroundColor Green
    }

    return $OutputPath
}

function New-PluginZip {
    param(
        [Parameter(Mandatory = $true)][string]$Name,
        [Parameter(Mandatory = $true)][string]$Version,
        [string]$OutputDirectory = ".\dist"
    )
    
    $zipName = "$($Name)_v$($Version)_x64_x86_dll.zip"
    $zipPath = Join-Path $OutputDirectory $zipName
    
    # Remove existing zip if it exists
    if (Test-Path $zipPath) {
        Remove-Item $zipPath -Force
    }
    
    # Check if plugin directories exist and have DLLs
    $x64Path = Join-Path $OutputDirectory "x64"
    $x32Path = Join-Path $OutputDirectory "x32"
    
    $foldersToZip = @()
    
    if (Test-Path $x64Path) {
        $x64Dlls = Get-ChildItem -Path $x64Path -Filter "*.dll" -File
        if ($x64Dlls.Count -gt 0) {
            $foldersToZip += $x64Path
            Write-Host "Found $($x64Dlls.Count) x64 plugin(s)" -ForegroundColor Cyan
        }
    }
    
    if (Test-Path $x32Path) {
        $x32Dlls = Get-ChildItem -Path $x32Path -Filter "*.dll" -File
        if ($x32Dlls.Count -gt 0) {
            $foldersToZip += $x32Path
            Write-Host "Found $($x32Dlls.Count) x32 plugin(s)" -ForegroundColor Cyan
        }
    }
    
    if ($foldersToZip.Count -eq 0) {
        Write-Host "No plugin DLLs found to zip" -ForegroundColor Yellow
        return $null
    }
    
    # Create the zip file with folder structure
    try {
        Compress-Archive -Path $foldersToZip -DestinationPath $zipPath -Force -CompressionLevel Optimal
        
        if (Test-Path $zipPath) {
            $zipInfo = Get-Item $zipPath
            Write-Host "Created plugin ZIP: $zipName ($($zipInfo.Length) bytes)" -ForegroundColor Green
            return $zipPath
        } else {
            Write-Host "Failed to create plugin ZIP file" -ForegroundColor Red
            return $null
        }
    }
    catch {
        Write-Host "Error creating plugin ZIP: $_" -ForegroundColor Red
        return $null
    }
}

function Build-Architecture {
    param(
        [Parameter(Mandatory = $true)][string]$Platform,
        [Parameter(Mandatory = $true)][string]$SolutionFile
    )
    
    Write-Host "Building $Platform architecture..." -ForegroundColor Yellow
    
    $buildArgs = @(
        $SolutionFile
        "/p:Configuration=Release"
        "/p:Platform=$Platform"
        "/m"  # Multi-processor build
        "/v:minimal"  # Minimal verbosity
    )
    
    & $msbuild $buildArgs
    
    if ($LASTEXITCODE -ne 0) {
        Write-Host "MSBuild failed for $Platform with exit code $LASTEXITCODE" -ForegroundColor Red
        return $false
    }
    
    Write-Host "$Platform build completed successfully" -ForegroundColor Green
    return $true
}

function Find-BuiltDll {
    param(
        [Parameter(Mandatory = $true)][string]$Architecture,
        [Parameter(Mandatory = $true)][string]$ProjectName
    )
    
    # Map MSBuild platform names to folder names that are actually used
    $platformMapping = @{
        "x64" = @("x64")
        "x86" = @("x86", "x32", "Win32")  # x86 can output to multiple folder names
        "Win32" = @("x86", "x32", "Win32")  # Win32 also maps to these folders
    }
    
    $searchFolders = $platformMapping[$Architecture]
    if (-not $searchFolders) {
        Write-Host "Unknown architecture: $Architecture" -ForegroundColor Red
        return $null
    }
    
    # Build search paths for all possible folder names
    $searchPaths = @()
    foreach ($folder in $searchFolders) {
        $searchPaths += @(
            ".\$ProjectName\$folder\Release\$ProjectName.dll",
            ".\$ProjectName\bin\$folder\Release\$ProjectName.dll",
            ".\$ProjectName\bin\Release\$ProjectName.dll",
            ".\bin\$folder\Release\$ProjectName.dll",
            ".\bin\Release\$ProjectName.dll",
            ".\$folder\Release\$ProjectName.dll",
            ".\Release\$ProjectName.dll"
        )
    }
    
    # Also check for .NET builds
    $netSearchPaths = Get-ChildItem ".\$ProjectName\bin\Release\net*\$ProjectName.dll" -ErrorAction SilentlyContinue | 
                      Select-Object -First 1 -ExpandProperty FullName
    
    if ($netSearchPaths) {
        $searchPaths += $netSearchPaths
    }
    
    foreach ($path in $searchPaths) {
        if (Test-Path $path) {
            Write-Host "Found $Architecture DLL at: $path" -ForegroundColor Cyan
            return $path
        }
    }
    
    Write-Host "No $Architecture DLL found in expected locations" -ForegroundColor Yellow
    Write-Host "Searched paths:" -ForegroundColor Gray
    foreach ($path in $searchPaths) {
        Write-Host "  $path" -ForegroundColor Gray
    }
    return $null
}

function Copy-DllToStandardizedFolder {
    param(
        [Parameter(Mandatory = $true)][string]$SourcePath,
        [Parameter(Mandatory = $true)][string]$Architecture,
        [Parameter(Mandatory = $true)][string]$DistPath
    )
    
    # Map MSBuild platforms to standardized folder names
    $folderMapping = @{
        "x64" = "x64"
        "x86" = "x32"
        "Win32" = "x32"
    }
    
    $targetFolder = $folderMapping[$Architecture]
    if (-not $targetFolder) {
        Write-Host "Unknown architecture: $Architecture" -ForegroundColor Red
        return $false
    }
    
    $targetPath = Join-Path $DistPath $targetFolder
    
    # Ensure target directory exists
    if (!(Test-Path $targetPath)) {
        New-Item -ItemType Directory -Path $targetPath -Force | Out-Null
    }
    
    try {
        Copy-Item -Path $SourcePath -Destination $targetPath -Force
        Write-Host "Copied $Architecture build to $targetFolder folder: $SourcePath" -ForegroundColor Green
        return $true
    }
    catch {
        Write-Host "Failed to copy $Architecture build: $_" -ForegroundColor Red
        return $false
    }
}

function Dist {
    param(
        # Optional: the version to build ("1.1.0" or "1.0.9.7668"). Empty = the version already in the .rc
        [string]$Version
    )

    $solutionFile = ".\WebView2-Plugin.sln"
    $projectName = "WebView2"
    $rcPath = ".\$projectName\$projectName.rc"
    
    if (!(Test-Path $solutionFile)) {
        throw "Solution file not found: $solutionFile"
    }

    # A version from the command line goes into the .rc and the skins first, so the build uses it
    if ($Version) {
        Test-VersionString $Version
        Set-PluginVersion -RcPath $rcPath -Ver $Version
        Set-SkinVersions -SkinsPath ".\Resources\Skins" -Ver $Version
    }

    # Read the version before building, so a mismatch stops the build early
    $ver = Get-PluginVersion -RcPath $rcPath
    Write-Host "Packaging $projectName version $ver" -ForegroundColor Yellow

    if (Test-Path $msbuild) {
        Write-Host "Starting build process..." -ForegroundColor Yellow
        
        # Clean previous builds
        Write-Host "Cleaning previous builds..." -ForegroundColor Gray
        & $msbuild $solutionFile /t:Clean /p:Configuration=Release /v:minimal
        
        # Build both architectures - using x64 and Win32
        $x64Success = Build-Architecture -Platform "x64" -SolutionFile $solutionFile
        $x86Success = Build-Architecture -Platform "Win32" -SolutionFile $solutionFile
        
        # If neither build succeeded, throw an error
        if (-not $x64Success -and -not $x86Success) {
            throw "Both x64 and x86 builds failed"
        }
        
        if (-not $x64Success) {
            Write-Host "Warning: x64 build failed, continuing with x86 only" -ForegroundColor Yellow
        }
        
        if (-not $x86Success) {
            Write-Host "Warning: x86 build failed, continuing with x64 only" -ForegroundColor Yellow
        }
        
    } else {
        Write-Host "MSBuild not found at $msbuild - skipping build step" -ForegroundColor Yellow
    }

    # Clean and prepare dist directory with standardized folder names
    Remove-Item -Recurse -Force -ErrorAction SilentlyContinue .\dist
    New-Item -ItemType Directory -Path ".\dist\x64" -Force | Out-Null
    New-Item -ItemType Directory -Path ".\dist\x32" -Force | Out-Null

    BumpVersion $ver

    # Find and copy built DLLs to standardized folders
    $builtX64 = Find-BuiltDll -Architecture "x64" -ProjectName $projectName
    $builtX86 = Find-BuiltDll -Architecture "x86" -ProjectName $projectName

    $x64Copied = $false
    $x86Copied = $false

    if ($builtX64) {
        $x64Copied = Copy-DllToStandardizedFolder -SourcePath $builtX64 -Architecture "x64" -DistPath ".\dist"
    } else {
        Write-Host "x64 build not found at expected paths." -ForegroundColor Yellow
    }

    if ($builtX86) {
        $x86Copied = Copy-DllToStandardizedFolder -SourcePath $builtX86 -Architecture "x86" -DistPath ".\dist"
    } else {
        Write-Host "x86 build not found at expected paths." -ForegroundColor Yellow
    }

    # Verify at least one architecture was copied successfully
    $x64Files = Get-ChildItem ".\dist\x64\*.dll" -ErrorAction SilentlyContinue
    $x32Files = Get-ChildItem ".\dist\x32\*.dll" -ErrorAction SilentlyContinue
    
    if (-not $x64Files -and -not $x32Files) {
        throw "No DLL files found in either x64 or x32 dist directories. Build may have failed."
    }

    # Update skin definition with plugin paths (always use standardized folder names)
    $skinDefPath = Join-Path (Get-Location).Path "Resources\skin_definition.json"
    
    if (Test-Path $skinDefPath) {
        $skinDef = Get-Content $skinDefPath -Raw | ConvertFrom-Json
        if ($skinDef.plugins) {
            foreach ($p in $skinDef.plugins) {
                if ($p.name -and $p.name -match "$projectName|WebView|WebView.dll|$projectName.dll") {
                    # Only set paths for architectures that were successfully copied
                    if ($x32Files) { $p.x32 = ".\dist\x32" }
                    if ($x64Files) { $p.x64 = ".\dist\x64" }
                }
            }
            ($skinDef | ConvertTo-Json -Depth 10) | Set-Content $skinDefPath -Encoding UTF8
        }
    }

    # Determine root config
    $skinDef = Get-Content $skinDefPath -Raw | ConvertFrom-Json
    $root = $null
    if ($skinDef.load) {
        $root = ($skinDef.load -split "[\\/]+")[0]
    }
    if (-not $root) { throw "Could not determine root config from skin_definition.json load field." }

    # Create plugin ZIP file
    $pluginZip = New-PluginZip -Name $skinDef.name -Version $ver
    if ($pluginZip) {
        try {
            $pluginZipFullPath = [System.IO.Path]::GetFullPath($pluginZip)
        } catch {
            $pluginZipFullPath = (Resolve-Path $pluginZip -ErrorAction SilentlyContinue).Path
            if (-not $pluginZipFullPath) {
                $pluginZipFullPath = $pluginZip
            }
        }
        Write-Host "Plugin ZIP created at: $pluginZipFullPath" -ForegroundColor Green
    }

    # Create RMSKIN package
    $output = New-Package -RootConfig $root
    try {
        $outputFullPath = [System.IO.Path]::GetFullPath($output)
    } catch {
        $outputFullPath = (Resolve-Path $output -ErrorAction SilentlyContinue).Path
        if (-not $outputFullPath) {
            $outputFullPath = $output
        }
    }
    Write-Host "RMSKIN packaged: $outputFullPath" -ForegroundColor Green
    
    Write-Host "`nBuild completed successfully!" -ForegroundColor Green
    Write-Host "Output files:" -ForegroundColor White
    if ($pluginZip) { 
        Write-Host "  - Plugin DLLs: $pluginZipFullPath" -ForegroundColor Gray 
    }
    Write-Host "  - RMSKIN package: $outputFullPath" -ForegroundColor Gray
    
    # Summary of what was built
    Write-Host "`nBuild Summary:" -ForegroundColor White
    if ($x64Files) {
        Write-Host "  - x64 plugins: $($x64Files.Count) file(s)" -ForegroundColor Gray
    }
    if ($x32Files) {
        Write-Host "  - x32 plugins: $($x32Files.Count) file(s)" -ForegroundColor Gray
    }
}

# Run with -File (or as .\Build-CPP.ps1): build right away. Dot-sourced (. .\Build-CPP.ps1): only load the functions.
if ($MyInvocation.InvocationName -ne '.') {
    try {
        Dist -Version $Version
    }
    catch {
        Write-Host "Build failed: $_" -ForegroundColor Red
        exit 1
    }
}