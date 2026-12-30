# Check the Windows package: the unit tests, then the batch wrappers.
# Usage: scripts/test-windows.ps1 -Zip <package.zip> -Tests <directory of test_*.exe>
param(
    [Parameter(Mandatory)] [string] $Zip,
    [Parameter(Mandatory)] [string] $Tests
)
$ErrorActionPreference = 'Stop'

$smoke = Join-Path (Split-Path -Parent $PSScriptRoot) 'tests\data\smoke.dxf'
$Zip = (Resolve-Path $Zip).Path
$exes = @(Get-ChildItem -Path (Resolve-Path $Tests).Path -Filter 'test_*.exe')
$temp = if ($env:RUNNER_TEMP) { $env:RUNNER_TEMP } else { $env:TEMP }
$work = Join-Path $temp 'dxfrw-test'
$dest = Join-Path $temp 'dir with (space)'
Remove-Item -Recurse -Force $work, $dest -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Path $work, $dest | Out-Null
Set-Location $work

if ($exes.Count -ne 14) { throw "Expected 14 test programs, found $($exes.Count)" }
foreach ($exe in $exes) {
    & $exe.FullName
    if ($LASTEXITCODE -ne 0) { throw "$($exe.Name) failed with exit code $LASTEXITCODE" }
}

Expand-Archive -Path $Zip -DestinationPath $dest
$bin = Join-Path $dest 'dxfrw\bin'
Copy-Item $smoke 'a b.dxf'

$failures = [System.Collections.Generic.List[string]]::new()

# Run the lines as a batch file from cmd.exe and check the exit code.
# A batch file keeps the quoting that PowerShell would otherwise rewrite.
function Assert-Batch([int] $Expected, [string] $Name, [string[]] $Lines) {
    Set-Content -Path run.cmd -Encoding ascii -Value $Lines
    cmd /d /c run.cmd
    if ($LASTEXITCODE -ne $Expected) {
        $failures.Add("${Name}: exit code $LASTEXITCODE, expected $Expected")
    }
}

# Call a wrapper by its full path
function Assert-Exit([int] $Expected, [string] $Tool, [string] $Arguments) {
    Assert-Batch $Expected "$Tool $Arguments" `
        "@call `"$bin\$Tool`" $Arguments", '@exit /b %ERRORLEVEL%'
}

function Assert-Text([string] $Path) {
    if (-not ((Test-Path -LiteralPath $Path) -and
            (Select-String -LiteralPath $Path -SimpleMatch 'hello dxf' -Quiet))) {
        $failures.Add("${Path}: 'hello dxf' not found")
    }
}

Assert-Exit 0 'dwg2txt.bat' '"a b.dxf" out.txt'
Assert-Text out.txt
Assert-Exit 1 'dwg2txt.bat' 'onlyone'
Assert-Exit 1 'dwg2txt.bat' 'none.dxf x.txt'
Assert-Exit 1 'dwg2txt.bat' '"a b.dxf" nodir\out.txt'
Assert-Exit 0 'dxf2txt.bat' '"a b.dxf" out2.txt'
Assert-Text out2.txt

# File names with % and ^ must arrive unchanged. Run the wrappers without
# "call", which would itself expand the names before the wrapper sees them.
Copy-Item $smoke -Destination 'a %OS% ^b.dxf'
foreach ($tool in 'dwg2txt', 'dxf2txt') {
    Assert-Batch 0 "$tool.bat with % and ^" `
        "@`"$bin\$tool.bat`" `"a %%OS%% ^b.dxf`" `"$tool %%OS%% ^c.txt`""
    Assert-Text "$tool %OS% ^c.txt"
}

# Found through PATH by a quoted name, a wrapper must still find its directory
foreach ($tool in 'dwg2txt', 'dxf2txt') {
    Assert-Batch 0 "$tool.bat through PATH" "@set `"PATH=$bin;%PATH%`"",
        "@call `"$tool.bat`" `"a b.dxf`" $tool-path.txt", '@exit /b %ERRORLEVEL%'
    Assert-Text "$tool-path.txt"
}

# Where only the py launcher is on PATH, dxf2txt.bat uses "py -3"
Assert-Batch 0 'dxf2txt.bat with only py' `
    '@set "PATH=%SystemRoot%;%SystemRoot%\System32"',
    '@where python python3 >nul 2>&1 && exit /b 9',
    "@call `"$bin\dxf2txt.bat`" `"a b.dxf`" py.txt", '@exit /b %ERRORLEVEL%'
Assert-Text py.txt

if ($failures.Count -gt 0) {
    $failures | ForEach-Object { Write-Host "FAIL $_" }
    throw "$($failures.Count) wrapper checks failed"
}
Write-Host 'Windows package checks passed'
# Do not hand the exit code of an expected failure back to the caller
exit 0
