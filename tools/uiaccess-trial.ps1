# =============================================================================
# uiaccess-trial.ps1 - try the UIAccess build on this PC, and undo it completely
# =============================================================================
#   .\bm.ps1 uiaccess                     # build bin\UiAccess-x64 (no admin)
#   .\tools\uiaccess-trial.ps1            # show what is installed, change nothing
#   .\tools\uiaccess-trial.ps1 install    # needs an elevated PowerShell
#   .\tools\uiaccess-trial.ps1 remove     # needs an elevated PowerShell
#
# Shell flyouts live in a higher window band than any ordinary topmost window,
# so they show up twice: magnified, and on top of that at their real size. Only
# a process with UIAccess can get above them, and Windows grants that only to a
# binary that is signed by a chain this PC trusts AND runs from Program Files.
#
# install makes a throwaway certificate, signs one file with it, deletes the
# private key, and only then makes this PC trust the certificate. The order is
# the point: by the time anything is trusted, nobody can sign with it again.
# It is good for code signing only, for 90 days, and never leaves this PC.
#
# This is a trial for one machine. Shipping it needs a real certificate.
# =============================================================================

#Requires -Version 7

param(
    [ValidateSet('status', 'install', 'remove')]
    [string]$Action = 'status'
)

$ErrorActionPreference = 'Stop'

$Subject   = 'CN=BetterMagnifier UIAccess trial - this PC only'
$Source    = Join-Path $PSScriptRoot '..\bin\UiAccess-x64'
$Target    = Join-Path $env:ProgramFiles 'BetterMagnifier UIAccess Trial'
$Installed = Join-Path $env:ProgramFiles 'BetterMagnifier\BetterMagnifier.exe'
$Files     = 'BetterMagnifier.exe', 'BetterMagnifier.pri',
             'Microsoft.Web.WebView2.Core.dll', 'Microsoft.WindowsAppRuntime.Bootstrap.dll'

# My and CA as well as Root: New-SelfSignedCertificate leaves a copy in CA.
$Stores = 'Root', 'CA', 'My' | ForEach-Object { "Cert:\LocalMachine\$_" }

function Get-TrialCert { Get-ChildItem $Stores | Where-Object { $_.Subject -eq $Subject } }

function Remove-Trial {
    foreach ($cert in Get-TrialCert) {
        if ($cert.HasPrivateKey) { Remove-Item $cert.PSPath -DeleteKey } else { Remove-Item $cert.PSPath }
    }
    if (Test-Path $Target) { Remove-Item $Target -Recurse -Force }
}

function Show-Status {
    $certs = @(Get-TrialCert)
    if ($certs) {
        $certs | ForEach-Object {
            "certificate : $($_.PSParentPath -replace '.*::') $($_.Thumbprint) until $($_.NotAfter.ToString('yyyy-MM-dd')), private key: $($_.HasPrivateKey)"
        }
    } else { 'certificate : none' }

    $exe = Join-Path $Target 'BetterMagnifier.exe'
    if (Test-Path $exe) { "trial copy  : $exe, signature: $((Get-AuthenticodeSignature $exe).Status)" }
    else                { 'trial copy  : none' }
}

if ($Action -eq 'status') { Show-Status; return }

$me = [Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()
if (-not $me.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    throw "'$Action' needs an elevated PowerShell. Nothing was changed."
}

# Asked for rather than killed: a clean exit saves the settings.
if (Get-Process BetterMagnifier -ErrorAction SilentlyContinue) {
    throw 'BetterMagnifier is running. Quit it from its tray icon first. Nothing was changed.'
}

if ($Action -eq 'remove') {
    Remove-Trial
    Show-Status

    # "Start with Windows" points at whichever copy ran last. Starting the
    # installed one is what points it back.
    if (Test-Path $Installed) { "Now start the installed copy once: $Installed" }
    return
}

foreach ($f in $Files) {
    if (-not (Test-Path (Join-Path $Source $f))) {
        throw "$f is missing from bin\UiAccess-x64. Run .\bm.ps1 uiaccess first. Nothing was changed."
    }
}

Remove-Trial

try {
    New-Item -ItemType Directory $Target | Out-Null
    foreach ($f in $Files) { Copy-Item (Join-Path $Source $f) $Target }
    $exe = Join-Path $Target 'BetterMagnifier.exe'

    $cert = New-SelfSignedCertificate -Type CodeSigningCert -Subject $Subject `
                -CertStoreLocation Cert:\LocalMachine\My -KeyExportPolicy NonExportable `
                -KeyAlgorithm RSA -KeyLength 3072 -HashAlgorithm SHA256 `
                -NotAfter (Get-Date).AddDays(90)

    # PowerShell 7 runs that cmdlet out of process and hands back a copy that
    # cannot sign. The store has the real one.
    $cert = Get-Item "Cert:\LocalMachine\My\$($cert.Thumbprint)"

    Set-AuthenticodeSignature $exe -Certificate $cert -HashAlgorithm SHA256 | Out-Null

    # The key goes before the trust comes.
    $public = [Security.Cryptography.X509Certificates.X509Certificate2]::new($cert.RawData)
    Get-TrialCert | ForEach-Object {
        if ($_.HasPrivateKey) { Remove-Item $_.PSPath -DeleteKey } else { Remove-Item $_.PSPath }
    }
    if (Get-TrialCert) { throw 'The private key could not be removed.' }

    $root = [Security.Cryptography.X509Certificates.X509Store]::new('Root', 'LocalMachine')
    $root.Open('ReadWrite')
    try { $root.Add($public) } finally { $root.Close() }

    $signature = Get-AuthenticodeSignature $exe
    if ($signature.Status -ne 'Valid') { throw "Signature is $($signature.Status): $($signature.StatusMessage)" }
}
catch {
    # All or nothing. A trusted certificate with no working trial is pure cost.
    Remove-Trial
    throw "Install failed and was rolled back: $_"
}

Show-Status
"Start it with: Start-Process '$exe'"
