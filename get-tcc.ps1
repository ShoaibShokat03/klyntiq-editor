# Tiny C Compiler, 0.5 MB, from the official GNU Savannah site. Used only from this folder.
# The site sends each request to a random mirror and some are down, so it tries a few times.
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = 'Tls12'
$zip = Join-Path $PSScriptRoot 'tcc.zip'
$file = 'savannah.gnu.org/releases/tinycc/tcc-0.9.27-win64-bin.zip'
Write-Host 'Getting Tiny C Compiler (0.5 MB)...'
foreach ($site in 'download', 'download-mirror', 'download', 'download-mirror', 'download') {
    try {
        Invoke-WebRequest "https://$site.$file" -OutFile $zip -UseBasicParsing -TimeoutSec 20
        if ((Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash -ne '34a721949a2583fdff725312da092fa0f5f1f284b702e6f811c6954714faabb2') { throw 'The download is not the expected file.' }
        Expand-Archive -LiteralPath $zip -DestinationPath $PSScriptRoot -Force
        exit 0
    } catch {
        Write-Host "    $($_.Exception.Message) Trying again..."
    } finally {
        if (Test-Path -LiteralPath $zip) { Remove-Item -LiteralPath $zip -Force }
    }
}
exit 1
