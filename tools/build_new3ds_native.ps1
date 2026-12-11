param(
    [Parameter(Mandatory=$true)][string]$Iso,
    [ValidateSet("reference","worker","worker-cache","pica-control","software-cache")]
    [string]$Profile = "reference",
    [ValidateRange(1,8)][int]$Jobs = 3
)
$ErrorActionPreference = "Stop"
$root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$isoPath = (Resolve-Path -LiteralPath $Iso).Path
if (-not (Get-Item -LiteralPath $isoPath).PSIsContainer -and (Get-Item -LiteralPath $isoPath).Length -gt 0) {
    # Good: the supplied ISO is a normal file. It will be mounted read-only.
} else { throw "Informe um arquivo ISO válido." }
if (-not (Get-Command docker -ErrorAction SilentlyContinue)) { throw "Docker Desktop com Linux containers é necessário." }
$flags = switch ($Profile) {
    "reference" { "--software-ge" }
    "worker" { "--ge-worker" }
    "worker-cache" { "--ge-worker"; "--iso-cache" }
    "pica-control" { }
    "software-cache" { "--software-ge"; "--iso-cache" }
}
$dockerArgs = @("run","--rm","-v",("${root}:/work"),"-v",("${isoPath}:/input/game.iso:ro"),"-w","/work","devkitpro/devkitarm:latest","bash","-lc", 'set -e; git config --global --add safe.directory /work; dkp-pacman -S --needed --noconfirm 3ds-dev; apt-get update; apt-get install -y curl xz-utils make g++ cmake python3 p7zip-full; bash tools/build_new3ds_native.sh /input/game.iso "$@"', "--","--jobs","$Jobs") + @($flags | Where-Object { $_ })
& docker @dockerArgs
if ($LASTEXITCODE -ne 0) { throw "Build falhou ($LASTEXITCODE)." }
Write-Host "Saída: $root\build\psp-aot-local\<hash>\psp-aot-*.3dsx"
