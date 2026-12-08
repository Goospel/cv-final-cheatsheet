# Zip starter/cvexam -> starter.zip, extract it to an empty folder and prove it works there:
#  1 Debug and Release build with no edits (opencv.props finds OpenCV)
#  2 Q1.exe runs with PATH = (PATH without any OpenCV bin) + what LocalDebuggerEnvironment adds  (= F5)
#  3 negative controls: same run WITHOUT that addition must fail; CvRoot empty/wrong must fail with our message
$ErrorActionPreference = "Continue"
Remove-Item Env:\OPENCV_DIR -ErrorAction SilentlyContinue   # exam PC has none: make C:\opencv\build line do the finding
$root = Split-Path -Parent $PSScriptRoot
$msb = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -find "MSBuild\**\Bin\MSBuild.exe" | Select-Object -First 1
$fail = 0
function Check($ok, $what) { if ($ok) { "ok    $what" } else { "FAIL  $what"; $script:fail++ } }

& node (Join-Path $root "tools\make-starter.mjs")
$t = Join-Path $env:TEMP ("cvstarter-" + [guid]::NewGuid().ToString("N").Substring(0, 8))
New-Item -ItemType Directory $t | Out-Null
$zip = Join-Path $t "starter.zip"   # copied into the repo only if every check passes
Compress-Archive -Path (Join-Path $root "starter\cvexam") -DestinationPath $zip
Expand-Archive $zip -DestinationPath $t
$sln = Join-Path $t "cvexam\cvexam.sln"

foreach ($c in "Debug", "Release") {
    $log = & $msb $sln /m /nologo /v:m "/p:Configuration=$c" /p:Platform=x64 2>&1
    Check ($LASTEXITCODE -eq 0) "$c build (exit $LASTEXITCODE)"
    $hit = $log | Select-String "OpenCV: "
    if ($hit) { "      $($hit[0].Line.Trim())" } else { $log | Select-Object -Last 15 }
}

$q1 = Join-Path $t "cvexam\Q1\Q1.vcxproj"
$envProp = (& $msb $q1 /nologo -getProperty:LocalDebuggerEnvironment /p:Configuration=Debug /p:Platform=x64 | Out-String).Trim()
$wd = (& $msb $q1 /nologo -getProperty:LocalDebuggerWorkingDirectory /p:Configuration=Debug /p:Platform=x64 | Out-String).Trim()
"      LocalDebuggerEnvironment = $envProp"
Check ($wd -eq (Join-Path $t "cvexam\Q1\")) "F5 working dir is the project folder ($wd)"

$exe = Join-Path $t "cvexam\x64\Debug\Q1.exe"
$cleanPath = ($env:PATH -split ';' | Where-Object { $_ -and $_ -notmatch 'opencv' }) -join ';'
$added = ($envProp -replace '^PATH=', '') -replace '%PATH%', $cleanPath
function RunQ1($path) {
    $psi = New-Object Diagnostics.ProcessStartInfo $exe
    $psi.UseShellExecute = $false; $psi.RedirectStandardOutput = $true; $psi.WorkingDirectory = $wd   # = F5
    $psi.EnvironmentVariables["PATH"] = $path
    $p = [Diagnostics.Process]::Start($psi); $out = $p.StandardOutput.ReadToEnd(); $p.WaitForExit(20000) | Out-Null
    return @($p.ExitCode, $out.Trim())
}
$r = RunQ1 $added
Check (($r[0] -eq 0) -and ($r[1] -match '(?m)^OpenCV \d+\.\d+\.\d+ OK\r?$')) "Q1.exe runs with F5 PATH (exit $($r[0]), '$(($r[1] -split "`n")[0].Trim())')"
$want = "Put image/video files in: " + $wd.TrimEnd('\')
Check ($r[1] -match ('(?m)^' + [regex]::Escape($want) + '\\?\r?$')) "Q1.exe tells where to put data files ('$want')"
$r = RunQ1 $cleanPath
Check ($r[0] -ne 0) "negative: Q1.exe without OpenCV on PATH fails (exit $($r[0]))"

$log = & $msb $q1 /nologo /v:m /p:Configuration=Debug /p:Platform=x64 "/p:CvRoot=" "/p:OutDir=$t\neg1\" 2>&1 | Out-String
Check (($LASTEXITCODE -ne 0) -and ($log -match 'OpenCV not found')) "negative: CvRoot empty -> 'OpenCV not found'"
$log = & $msb $q1 /nologo /v:m /p:Configuration=Debug /p:Platform=x64 "/p:CvRoot=C:\nope\build" "/p:OutDir=$t\neg2\" 2>&1 | Out-String
Check (($LASTEXITCODE -ne 0) -and ($log -match 'no x64 opencv_world')) "negative: wrong CvRoot -> 'no x64 opencv_world'"
$two = Join-Path $t "two\build"
New-Item -ItemType Directory "$two\x64\vc16\lib" | Out-Null
"opencv_world4100d.lib", "opencv_world500d.lib" | ForEach-Object { New-Item -ItemType File "$two\x64\vc16\lib\$_" | Out-Null }
$log = & $msb $q1 /nologo /v:m /p:Configuration=Debug /p:Platform=x64 "/p:CvRoot=$two" "/p:OutDir=$t\neg3\" 2>&1 | Out-String
Check (($LASTEXITCODE -ne 0) -and ($log -match 'Two OpenCV versions')) "negative: two opencv_world*d.lib -> 'Two OpenCV versions'"

$size = [int]((Get-Item $zip).Length / 1KB)
if ($fail -eq 0) { Copy-Item $zip (Join-Path $root "starter.zip") -Force }
Remove-Item $t -Recurse -Force -ErrorAction SilentlyContinue
"---- starter.zip $size KB, $fail failed"
exit $fail
