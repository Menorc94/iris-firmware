# Genera iris\certs.h con i certificati radice (CA) dei server Bambu Lab.
# Si collega ai server, ricava la catena e prende la CA radice dallo store di Windows.
# Aggiunge anche alcune CA molto diffuse, così un cambio di certificato lato Bambu
# non rompe subito la connessione. Va rieseguito solo se la connessione TLS smette di funzionare.
$ErrorActionPreference = "Stop"
Set-Location (Split-Path $PSScriptRoot -Parent)

$endpoints = @(
  @{ Host = "api.bambulab.com";     Port = 443 },
  @{ Host = "bambulab.com";         Port = 443 },
  @{ Host = "us.mqtt.bambulab.com"; Port = 8883 },
  @{ Host = "api.bambulab.cn";      Port = 443 },
  @{ Host = "cn.mqtt.bambulab.com"; Port = 8883 }
)
# CA diffuse di riserva (cercate per nome nello store "Autorità di certificazione radice")
$extraSubjects = @("ISRG Root X1", "ISRG Root X2", "GTS Root R1", "GTS Root R4", "DigiCert Global Root G2",
                   "DigiCert Global Root CA", "Amazon Root CA 1", "Baltimore CyberTrust Root", "GlobalSign")

$roots = @{}
foreach ($ep in $endpoints) {
  try {
    $tcp = New-Object Net.Sockets.TcpClient($ep.Host, $ep.Port)
    $ssl = New-Object Net.Security.SslStream($tcp.GetStream(), $false, ({ $true }))
    $ssl.AuthenticateAsClient($ep.Host)
    $cert = New-Object Security.Cryptography.X509Certificates.X509Certificate2($ssl.RemoteCertificate)
    $chain = New-Object Security.Cryptography.X509Certificates.X509Chain
    [void]$chain.Build($cert)
    $root = $chain.ChainElements[$chain.ChainElements.Count - 1].Certificate
    $status = ($chain.ChainStatus | ForEach-Object { $_.Status }) -join ","
    Write-Host ("{0}:{1} -> radice: {2} {3}" -f $ep.Host, $ep.Port, $root.Subject, $status)
    $roots[$root.Thumbprint] = $root
    $ssl.Dispose(); $tcp.Dispose()
  } catch {
    Write-Warning ("{0}:{1} non raggiungibile: {2}" -f $ep.Host, $ep.Port, $_.Exception.Message)
  }
}
$store = New-Object Security.Cryptography.X509Certificates.X509Store("Root", "LocalMachine")
$store.Open("ReadOnly")
foreach ($s in $extraSubjects) {
  $store.Certificates | Where-Object { $_.Subject -match [regex]::Escape("CN=$s") -and $_.NotAfter -gt (Get-Date) } |
    ForEach-Object { $roots[$_.Thumbprint] = $_ }
}
$store.Close()

$sb = New-Object Text.StringBuilder
[void]$sb.AppendLine("#pragma once")
[void]$sb.AppendLine("// Generato da tools/gen_certs.ps1 il $(Get-Date -Format 'yyyy-MM-dd') - CA radice per i server Bambu Lab")
[void]$sb.AppendLine("static const char BAMBU_CA_CERTS[] =")
foreach ($c in $roots.Values) {
  [void]$sb.AppendLine("  // $($c.Subject) (scade $($c.NotAfter.ToString('yyyy-MM-dd')))")
  $b64 = [Convert]::ToBase64String($c.RawData)
  [void]$sb.AppendLine('  "-----BEGIN CERTIFICATE-----\n"')
  for ($i = 0; $i -lt $b64.Length; $i += 64) {
    [void]$sb.AppendLine('  "' + $b64.Substring($i, [Math]::Min(64, $b64.Length - $i)) + '\n"')
  }
  [void]$sb.AppendLine('  "-----END CERTIFICATE-----\n"')
}
[void]$sb.AppendLine("  ;")
[IO.File]::WriteAllText((Join-Path (Get-Location) "iris\certs.h"), $sb.ToString(), (New-Object Text.UTF8Encoding $false))
Write-Host "Scritti $($roots.Count) certificati in iris\certs.h"
