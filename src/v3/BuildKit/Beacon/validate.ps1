# Run from PowerShell 7 with MSVC. Results stay separate from the release evidence.
param([string]$Python='', [switch]$ReplayPPO)
$ErrorActionPreference='Stop'
if(!$Python){$Python='python'}
$env:OMP_NUM_THREADS='1';$env:MKL_NUM_THREADS='1';$env:OPENBLAS_NUM_THREADS='1';$env:PYTHONUTF8='1'
Push-Location $PSScriptRoot
try{
 & ./build.ps1
 $null=New-Item -ItemType Directory -Path Verify -Force
 & ./Valley.exe 144 811124 > Verify/holdout.csv
 if($LASTEXITCODE){throw "Valley simulation failed"}
 & $Python -B report.py Verify/holdout.csv > Verify/report.log
 if($LASTEXITCODE){throw "Report failed"}
 if((Get-FileHash Verify/holdout.csv).Hash -ne (Get-FileHash holdout.csv).Hash){throw "Paired results changed. Inspect Verify/report.log."}
 if($ReplayPPO){
    & ./build.ps1 -Fast -Tune
    & $Python -B -u tune.py bite0760.pt --verify
    if($LASTEXITCODE){throw "PPO run failed"}
    if((Get-FileHash Verify/valley0100.inl).Hash -ne (Get-FileHash ../../Source/SlayYao/Game/BeaconWeights.inl).Hash){throw "Weights changed"}
 }
 "Validation complete"
}finally{Pop-Location}
