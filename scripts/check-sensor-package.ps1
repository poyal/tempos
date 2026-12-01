param([Parameter(Mandatory)][string]$Folder)
$ErrorActionPreference='Stop'
$helper=Join-Path $Folder 'Tempos.Sensors.Setup.exe'
$app=Join-Path $Folder 'Tempos.exe'
$digest=(Get-FileHash -LiteralPath $helper -Algorithm SHA256).Hash.ToLowerInvariant()
if(![Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($app)).Contains($digest)){
  throw 'The application does not contain the digest of the bundled sensor installer. Build and verify the pair with scripts/build-sensors.ps1.'
}
