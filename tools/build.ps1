# Compile every src/**/*.cpp with MSVC + OpenCV world (no /utf-8, like a default VS project on a CP949 PC).
# Files under src/parts/ are self-tests: they are also RUN and must exit 0.
# Usage: powershell -NoProfile -File tools/build.ps1 [-Filter <substring>]
param([string]$Filter = "")
$ErrorActionPreference = "Continue"  # vcvars writes harmless noise to stderr
$root = Split-Path -Parent $PSScriptRoot
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -property installationPath
$vcvars = "$vs\VC\Auxiliary\Build\vcvars64.bat"
$out = Join-Path $env:TEMP "cvfinal-build"
New-Item -ItemType Directory -Force $out | Out-Null
$env:PATH = "C:\opencv\build\x64\vc16\bin;$env:PATH"
$fail = 0
$files = Get-ChildItem (Join-Path $root "src") -Recurse -Filter *.cpp | Where-Object { $_.FullName -like "*$Filter*" }
foreach ($f in $files) {
    $name = $f.Directory.Name + "_" + $f.BaseName
    # Exam PC saves pasted code as UTF-8 without BOM and compiles it as CP949: a line ending in a
    # non-ASCII char can swallow the newline and silently comment out the next line. Forbid both.
    $bytes = [IO.File]::ReadAllBytes($f.FullName)
    $bad = @()
    if ($bytes.Length -ge 3 -and $bytes[0] -eq 0xEF -and $bytes[1] -eq 0xBB -and $bytes[2] -eq 0xBF) { $bad += "BOM" }
    $ln = 1
    for ($i = 0; $i -lt $bytes.Length; $i++) {
        if ($bytes[$i] -eq 10) {
            $j = $i - 1; if ($j -ge 0 -and $bytes[$j] -eq 13) { $j-- }
            if ($j -ge 0 -and $bytes[$j] -ge 0x80) { $bad += "line $ln ends non-ASCII" }
            $ln++
        }
    }
    if ($bytes.Length -gt 0 -and $bytes[-1] -ge 0x80) { $bad += "last line ends non-ASCII" }
    if ($bad.Count) { Write-Output "LINT FAIL   $name"; $bad | Select-Object -First 8 | ForEach-Object { "    $_" }; $fail++; continue }
    $exe = Join-Path $out "$name.exe"
    $obj = Join-Path $out "$name.obj"
    $cmd = "call `"$vcvars`" >nul && cl /nologo /EHsc /std:c++14 /W3 /wd4819 /I C:\opencv\build\include `"$($f.FullName)`" /Fe:`"$exe`" /Fo:`"$obj`" /link /LIBPATH:C:\opencv\build\x64\vc16\lib opencv_world500.lib"
    $log = cmd /c $cmd 2>&1
    if ($LASTEXITCODE -ne 0) { Write-Output "BUILD FAIL  $name"; $log | Select-String -Pattern "error" | ForEach-Object { "    $_" }; $fail++; continue }
    $warn = @($log | Select-String -Pattern "warning C")
    if ($f.Directory.Name -eq "parts") {
        Push-Location (Join-Path $root "data")
        $run = & $exe 2>&1
        $code = $LASTEXITCODE
        Pop-Location
        if ($code -ne 0) { Write-Output "TEST FAIL   $name (exit $code)"; $run | ForEach-Object { "    $_" }; $fail++; continue }
        Write-Output "PASS(run)   $name  warnings=$($warn.Count)"
    } else {
        Write-Output "PASS(build) $name  warnings=$($warn.Count)"
    }
    $warn | ForEach-Object { "    $_" }
}
Write-Output "---- $($files.Count) files, $fail failed"
exit $fail
