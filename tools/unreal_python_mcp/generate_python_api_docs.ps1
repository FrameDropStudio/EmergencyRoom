param(
    [string]$ProjectRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path,
    [string]$UERoot = "K:\GameDev\UE_5.7",
    [switch]$IncludeEngine = $true,
    [switch]$IncludeProject = $true,
    [switch]$NoHtml = $true
)

$uprojectPath = Join-Path $ProjectRoot "Moba.uproject"
$editorCmd = Join-Path $UERoot "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"

if (-not (Test-Path $uprojectPath)) {
    Write-Error "Project file not found: $uprojectPath"
    exit 1
}

if (-not (Test-Path $editorCmd)) {
    Write-Error "UnrealEditor-Cmd.exe not found: $editorCmd"
    exit 1
}

$args = @(
    $uprojectPath,
    "-run=PythonOnlineDocs",
    "-unattended",
    "-nop4",
    "-nosplash"
)

if ($IncludeEngine) {
    $args += "-IncludeEngine"
}
if ($IncludeProject) {
    $args += "-IncludeProject"
}
if ($NoHtml) {
    $args += "-NoHTML"
}

Write-Host "Running: $editorCmd $($args -join ' ')"
& $editorCmd @args
$exitCode = $LASTEXITCODE

Write-Host "Done. Exit code: $exitCode"
if ($NoHtml) {
    Write-Host "Stub and Sphinx source files should now be refreshed."
} else {
    Write-Host "HTML docs build requested (this may take a long time)."
}

exit $exitCode
