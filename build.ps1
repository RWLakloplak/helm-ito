# Build Helm & Ito. Needs Docker Desktop running.  .\build.ps1            the firmware: out\helm-ito.fwsc
#                                              .\build.ps1 host       the simulator and its tests
#                                              .\build.ps1 web        the browser version: out\web
param([string]$what = "device")
$ErrorActionPreference = "Stop"
if (-not (docker images -q fm1-dev)) { docker build -t fm1-dev "$PSScriptRoot\docker" }
docker run --rm --network none -v "${PSScriptRoot}:/src" fm1-dev sh /src/docker/build.sh $what
exit $LASTEXITCODE
