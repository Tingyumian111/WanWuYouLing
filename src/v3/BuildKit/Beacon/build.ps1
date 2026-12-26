param([switch]$Fast,[switch]$Checks,[switch]$Arena,[switch]$Tune,[switch]$Stride,[switch]$Trace,[string]$Output='Valley')
$ErrorActionPreference='Stop'
$root=(Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$src="$root/Source/SlayYao/Game"
$vs=$env:VSINSTALLDIR
if(!$vs) {
 $where=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
 $vs=& $where -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
}
if(!$vs) {throw 'Install Visual Studio with the Microsoft C++ x64 tools.'}
& "$vs/Common7/Tools/Launch-VsDevShell.ps1" -Arch amd64 -HostArch amd64 -SkipAutomaticLocation | Out-Null
Push-Location $PSScriptRoot
try {
 $flags=@('/nologo','/std:c++20','/MD','/EHsc','/utf-8','/O2','/fp:precise','/DBEACON_LAB=1',"/I$src")
 if($Arena){
   & cl.exe @flags /LD arena.cpp /Fe:arena.dll
   if($LASTEXITCODE){throw 'Route gym failed to compile'}
   return
 }
 $sources=(Get-ChildItem -LiteralPath $src -Filter '*.cpp').FullName
 if(!$Fast){
   & cl.exe @flags /MP4 /c $sources > kernel.log
   if($LASTEXITCODE){Get-Content kernel.log -Tail 30;throw 'Native simulation failed'}
 }
 $objs=@($sources|ForEach-Object { [IO.Path]::GetFileNameWithoutExtension($_)+'.obj'})
 if($Checks){ & cl.exe @flags ../Tools/BeaconCheck.cpp @objs /Fe:BeaconCheck.exe }elseif($Stride){
   & cl.exe @flags /openmp /LD Stride.cpp @objs /Fe:Stride.dll
 }elseif($Trace){
   & cl.exe @flags Trace.cpp @objs /Fe:Trace.exe
 }elseif($Tune){
   & cl.exe @flags /openmp /LD Tune.cpp @objs /Fe:Tune.dll
 }else{
   & cl.exe @flags /openmp Valley.cpp @objs "/Fe:$Output.exe"
 }
 if($LASTEXITCODE){throw 'Link failed'}
}finally{Pop-Location}
