$ErrorActionPreference = 'Stop'
function Find($name) {
  $f = Get-ChildItem gdk, "${env:ProgramFiles(x86)}\Microsoft GDK" -Recurse -Filter $name -ErrorAction SilentlyContinue |
       Where-Object FullName -notmatch 'arm64' | Select-Object -First 1
  if (!$f) { throw "missing $name" }; $f
}
$inc = (Find 'XGameRuntime.h').DirectoryName
$lib = (Find 'xgameruntime.lib').FullName
$mk  = (Find 'makepkg.exe').FullName
$vs  = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -property installationPath
New-Item -ItemType Directory -Force pkg, out | Out-Null
cmd /c "`"$vs\VC\Auxiliary\Build\vcvars64.bat`" && cl /nologo /std:c++17 /O2 /EHsc /MT src\test.cpp /Fe:test.exe && test.exe && cl /nologo /std:c++17 /O2 /EHsc /MT /I`"$inc`" src\main.cpp /Fe:pkg\ClearTheArrows.exe /link /SUBSYSTEM:WINDOWS `"$lib`""
if ($LASTEXITCODE) { throw 'compile failed' }
Copy-Item MicrosoftGame.config pkg
Copy-Item Assets pkg -Recurse -Force
& $mk genmap /f layout.xml /d pkg
if ($LASTEXITCODE) { throw 'genmap failed' }
& $mk pack /f layout.xml /d pkg /pd out /pc /l
if ($LASTEXITCODE) { throw 'pack failed' }
