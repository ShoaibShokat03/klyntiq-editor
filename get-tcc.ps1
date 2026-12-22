# Tiny C Compiler, 0.5 MB, from the official GNU Savannah site. Used only from this folder.
$ErrorActionPreference = 'Stop'
$zip = Join-Path $PSScriptRoot 'tcc.zip'
Write-Host 'Getting Tiny C Compiler (0.5 MB)...'
[Net.ServicePointManager]::SecurityProtocol = 'Tls12'
Invoke-WebRequest 'https://download.savannah.gnu.org/releases/tinycc/tcc-0.9.27-win64-bin.zip' -OutFile $zip -UseBasicParsing
try {
    if ((Get-FileHash $zip -Algorithm SHA256).Hash -ne '34a721949a2583fdff725312da092fa0f5f1f284b702e6f811c6954714faabb2') { throw 'The download is not the expected file.' }
    Expand-Archive $zip $PSScriptRoot -Force
} finally { Remove-Item $zip -Force }
