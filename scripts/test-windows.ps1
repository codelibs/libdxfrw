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

# Call a wrapper by its full path, as from cmd.exe, and check the exit code.
# A batch file keeps the quoting that PowerShell would otherwise rewrite.
function Assert-Exit([int] $Expected, [string] $Tool, [string] $Arguments) {
    Set-Content -Path run.cmd -Encoding ascii `
        -Value "@call `"$bin\$Tool`" $Arguments`r`n@exit /b %ERRORLEVEL%"
    cmd /d /c run.cmd
    if ($LASTEXITCODE -ne $Expected) {
        throw "$Tool ${Arguments}: exit code $LASTEXITCODE, expected $Expected"
    }
}

function Assert-Text([string] $Path) {
    if (-not (Select-String -Path $Path -SimpleMatch 'hello dxf' -Quiet)) {
        throw "${Path}: 'hello dxf' not found"
    }
}

Assert-Exit 0 'dwg2txt.bat' '"a b.dxf" out.txt'
Assert-Text out.txt
Assert-Exit 1 'dwg2txt.bat' 'onlyone'
Assert-Exit 1 'dwg2txt.bat' 'none.dxf x.txt'
Assert-Exit 1 'dwg2txt.bat' '"a b.dxf" nodir\out.txt'
Assert-Exit 0 'dxf2txt.bat' '"a b.dxf" out2.txt'
Assert-Text out2.txt

Write-Host 'Windows package checks passed'
# Do not hand the exit code of an expected failure back to the caller
exit 0
