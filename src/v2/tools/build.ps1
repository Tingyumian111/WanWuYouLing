param(
    [string]$GodotRoot = 'D:\tool\GODOT'
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$engine = Join-Path $GodotRoot 'Godot_v4.8-stable_win64.exe'
$console = Join-Path $GodotRoot 'Godot_v4.8-stable_win64_console.exe'
if (!(Test-Path -LiteralPath $engine) -or !(Test-Path -LiteralPath $console)) {
    throw "Missing Godot 4.8 Standard binaries in $GodotRoot"
}
Push-Location -LiteralPath $root
try {
    & $console --headless --path . --quit-after 2 -s tools/pack.gd
    if ($LASTEXITCODE -ne 0) {throw "PCK creation failed"}
    $base = Join-Path $root 'dist\WanWuYouLing-Neural'
    $exe = Join-Path $base 'WanWuYouLing-Neural.exe'
    Copy-Item -LiteralPath $engine -Destination $exe -Force
    $notes = Get-ChildItem -LiteralPath 'docs' -File | Where-Object {$_.Extension -in '.txt','.csv','.md'}
    foreach ($note in $notes) {Copy-Item -LiteralPath $note.FullName -Destination $base -Force}
    $logPath = Join-Path $root '.lab\verify_dist.log'
    $app = Start-Process -FilePath $exe -WorkingDirectory $base -WindowStyle Hidden -PassThru -ArgumentList '--position -8000,-8000 --resolution 1440x900 --quit-after 320 --log-file "..\..\.lab\verify_dist.log" -- --verify-game'
    if (!$app.WaitForExit(35000)) {throw "Timed out validating package PID $($app.Id)"}
    if ($app.ExitCode -ne 0 -or !(Test-Path -LiteralPath $logPath)) {throw "Startup check failed"}
    $report = Get-Content -LiteralPath $logPath -Encoding UTF8 -Raw
    Write-Output $report
    if ($report -notmatch 'HARE_PACKAGE PASS' -or $report -match 'ERROR:') {throw "Invalid package"}
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    Add-Type -AssemblyName System.IO.Compression
    function Write-WanWuBundle {
        param([string]$Name, [string]$BaseDir, $Files)
        $zip = Join-Path $root ('dist\' + $Name + '.zip')
        $stream = [System.IO.File]::Open($zip,[System.IO.FileMode]::Create)
        $bundle = [System.IO.Compression.ZipArchive]::new($stream,[System.IO.Compression.ZipArchiveMode]::Create,$false,[System.Text.Encoding]::UTF8)
        try {
            foreach ($file in $Files) {
                $relative = $file.FullName.Substring($BaseDir.Length + 1).Replace('\','/')
                $entry = 'WanWuYouLing-Neural/' + $relative
                [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($bundle,$file.FullName,$entry,[System.IO.Compression.CompressionLevel]::Optimal) | Out-Null
            }
        } finally {
            $bundle.Dispose()
            $stream.Dispose()
        }
        Get-Item -LiteralPath $zip | Select-Object Name,Length
    }
    $runtime = Get-ChildItem -LiteralPath $base -File | Where-Object {$_.Extension -in '.txt','.csv','.md','.pck','.exe'}
    $sources = @(Get-ChildItem -LiteralPath 'sim','view','tests','models','tools','trainer' -Recurse -File | Where-Object {$_.Extension -in '.gd','.json','.f32','.ps1','.py'})
    $sources += Get-ChildItem -LiteralPath $root -File | Where-Object {$_.Extension -in '.md','.godot','.tscn','.cmd'}
    $sources += $notes
    $sources += Get-Item -LiteralPath '.gitignore','trainer\.gdignore','docs\.gdignore','.lab\.gdignore','dist\.gdignore' -Force
    Write-WanWuBundle 'WanWuYouLing-Neural-Windows-x64' $base $runtime
    Write-WanWuBundle 'WanWuYouLing-Neural-Source' $root $sources
} finally {
    Pop-Location
}
