$ErrorActionPreference = 'Stop'
$source = 'C:\Users\Ishaan\Documents\Windows-Recon\research\windows\live-dpi\config-before.ini'
$destination = 'C:\Program Files (x86)\ST-MWG-01\config.ini'
$log = 'C:\Users\Ishaan\Documents\Windows-Recon\research\windows\live-dpi\config-restoration.json'
$beforeHash = '541458AB7BDD758B62B2CB25D685FF0B783FF1D6C37296D61A639867C3A8F3E3'
$afterTestHash = '2D5F42904FB67A814904D848AD8AC1CC09BA147715E0038EEDE8C8B39234F876'
if ((Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash -ne $beforeHash) { throw 'Baseline changed; no restoration performed' }
$current = (Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash
if ($current -ne $afterTestHash -and $current -ne $beforeHash) { throw 'Unexpected concurrent config change; no restoration performed' }
if ($current -ne $beforeHash) { Copy-Item -LiteralPath $source -Destination $destination }
$final = (Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash
if ($final -ne $beforeHash) { throw 'Restoration hash mismatch' }
@{ time_utc = [DateTime]::UtcNow.ToString('o'); original_sha256 = $beforeHash; post_test_sha256 = $current; restored_sha256 = $final; exact_bytes_restored = $true } | ConvertTo-Json | Set-Content -LiteralPath $log -Encoding UTF8
