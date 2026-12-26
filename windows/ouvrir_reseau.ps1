<#
Rend le jeu, lance dans WSL, joignable depuis un autre PC du reseau local.
Le jeu l'appelle lui-meme avec -Auto. Inutile sous Linux natif.
A la main, l'executer dans PowerShell administrateur :

  .\ouvrir_reseau.ps1                          ouvre le port 5000 (TCP et UDP)
  .\ouvrir_reseau.ps1 -Autre 192.168.1.20      autorise seulement ce PC (ou IP1,IP2)
  .\ouvrir_reseau.ps1 -Supprimer               retire la configuration
  .\ouvrir_reseau.ps1 -WhatIf                  affiche sans rien modifier
  .\ouvrir_reseau.ps1 -Auto                    configure si besoin, en demandant l'accord de Windows
  .\ouvrir_reseau.ps1 -SansDemande             verifie seulement, sans demander l'accord
  .\ouvrir_reseau.ps1 -Auto -Relais IP:PORT    puis relaie UDP avec ces pairs (WSL 2 NAT)
  .\ouvrir_reseau.ps1 -Adresse                 affiche seulement l'adresse et le nom de ce PC

L'adresse du PC peut changer librement. A relancer seulement si celle de WSL change.
#>
[CmdletBinding(SupportsShouldProcess)]
param(
    [ValidateRange(1,65535)][int]$Port = 5000,
    [string[]]$Autre = 'LocalSubnet',
    [string]$Distribution,
    [switch]$Supprimer,
    [switch]$Auto,
    [switch]$SansDemande,
    [string]$Relais,
    [switch]$Adresse
)
$ErrorActionPreference = 'Stop'
$Autre = @($Autre -split ',')  # -File transmet "IP1,IP2" en un seul texte
$identite = New-Object Security.Principal.WindowsPrincipal([Security.Principal.WindowsIdentity]::GetCurrent())
$admin = $identite.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if (-not $admin -and -not $WhatIfPreference -and -not $Auto -and -not $SansDemande -and -not $Adresse) { throw 'Relancez ce script dans PowerShell en tant qu''administrateur.' }

$regle = "Jeu allumettes $Port"
$reglePing = 'Autoriser ping reseau local'  # conservee par -Supprimer : elle peut servir a autre chose
$vmWsl = '{40E0AC32-46A5-458A-A0B2-2B479E8F2E90}'  # identifiant de WSL pour le pare-feu Hyper-V

# Adresse IPv4 de la carte qui mene a la box (Wi-Fi ou Ethernet).
$route = Get-NetRoute -DestinationPrefix '0.0.0.0/0' |
    Sort-Object { $_.RouteMetric + (Get-NetIPInterface -InterfaceIndex $_.InterfaceIndex -AddressFamily IPv4).InterfaceMetric } |
    Select-Object -First 1
if (-not $route) { throw 'Aucune connexion reseau trouvee.' }
$ipPC = (Get-NetIPAddress -InterfaceIndex $route.InterfaceIndex -AddressFamily IPv4 | Select-Object -First 1).IPAddress
$nomPC = [Net.Dns]::GetHostName()
if ($Adresse) { Write-Output "$ipPC $nomPC"; return }
$ecoute = '0.0.0.0'  # toutes les cartes : reste valable si l'IP du PC change ou si le Wi-Fi demarre tard

# Redirections de ce port vers le meme port de WSL (reseau prive 172.16.0.0/12).
function Get-Redirection {
    $relais = Get-ItemProperty 'HKLM:\SYSTEM\CurrentControlSet\Services\PortProxy\v4tov4\tcp' -ErrorAction SilentlyContinue
    if (-not $relais) { return }
    $relais.PSObject.Properties | Where-Object { $_.Name -match "^[^/]+/$Port$" -and $_.Value -match "^172\.(1[6-9]|2\d|3[01])\.\d+\.\d+/$Port$" } |
        ForEach-Object { [pscustomobject]@{ Ecoute = $_.Name.Split('/')[0]; Cible = $_.Value.Split('/')[0] } }
}
function Remove-ConfigJeu {
    if ($PSCmdlet.ShouldProcess("port $Port et regle '$regle'", 'Retirer l''ancienne configuration')) {
        # Retire aussi les redirections du meme port laissees par une ancienne adresse du PC.
        foreach ($r in Get-Redirection) {
            $null = netsh interface portproxy delete v4tov4 listenaddress=$($r.Ecoute) listenport=$Port
        }
        Get-NetFirewallRule -DisplayName $regle -ErrorAction SilentlyContinue | Remove-NetFirewallRule
        if (Get-Command Get-NetFirewallHyperVRule -ErrorAction SilentlyContinue) {
            Get-NetFirewallHyperVRule -ErrorAction SilentlyContinue | Where-Object DisplayName -eq $regle | Remove-NetFirewallHyperVRule
        }
    }
}
if ($Supprimer) { Remove-ConfigJeu; Write-Output 'Termine.'; return }

$cible = @(); if ($Distribution) { $cible = @('-d', $Distribution) }
$noyau = "$(wsl @cible -e cat /proc/sys/kernel/osrelease)"
if ($LASTEXITCODE -ne 0 -or -not $noyau) { throw 'WSL ne repond pas. Verifiez avec : wsl -l -v' }
if ($noyau -match 'WSL2|microsoft-standard' -or $noyau -notmatch 'Microsoft') {
    $mode = "$(wsl @cible -e sh -c 'wslinfo --networking-mode 2>/dev/null || echo nat')".Trim()
} else { $mode = 'wsl1' }
Write-Output "Mode reseau WSL : $mode"

$protocoles = @('TCP','UDP')
$ipWsl = $null
if ($mode -eq 'nat') {
    $routeWsl = "$(wsl @cible -e ip -4 route get 1.1.1.1)"
    if ($routeWsl -notmatch '\bsrc (\d+\.\d+\.\d+\.\d+)') { throw 'Adresse IPv4 de WSL introuvable.' }
    $ipWsl = $Matches[1]
}

# Apres un redemarrage, Windows garde la redirection en memoire mais ne l'active pas
# toujours. Seule l'ecoute reelle du port compte.
function Test-Ecoute {
    $ecoutes = [Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveTcpListeners()
    return @($ecoutes | Where-Object { "$($_.Address)" -eq $ecoute -and $_.Port -eq $Port }).Count -gt 0
}
function Wait-Ecoute {
    foreach ($essai in 1..10) { if (Test-Ecoute) { return $true }; Start-Sleep -Milliseconds 300 }
    return $false
}

# Lecture du registre : possible sans droits administrateur et independante de la langue.
function Get-RegleActive([string]$Nom) {
    $cles = Get-ItemProperty 'HKLM:\SYSTEM\CurrentControlSet\Services\SharedAccess\Parameters\FirewallPolicy\FirewallRules'
    return @($cles.PSObject.Properties | ForEach-Object { "$($_.Value)" } | Where-Object { $_.Contains("|Name=$Nom|") -and $_ -match '\|Active=TRUE\|' })
}
function Test-ConfigJeu {
    if (-not (Get-RegleActive $reglePing)) { return $false }
    if ($ipWsl) {
        if (-not (Get-Redirection | Where-Object { $_.Ecoute -eq $ecoute -and $_.Cible -eq $ipWsl })) { return $false }
        if (-not (Test-Ecoute)) { return $false }
    }
    $regles = @(Get-RegleActive $regle)
    foreach ($p in $protocoles) {
        $numero = @{ TCP = 6; UDP = 17 }[$p]
        $texte = @($regles | Where-Object { $_ -match "\|Protocol=$numero\|" }) -join ''
        if (-not $texte) { return $false }
        if ($texte.Contains('RA4=LocalSubnet|')) { continue }
        foreach ($ip in $Autre) { if (-not $texte.Contains("RA4=$ip|")) { return $false } }
    }
    return $true
}
function Start-Relais {
    if ($Relais -and $ipWsl) { & "$PSScriptRoot\relais_udp.ps1" -Port $Port -IpWsl $ipWsl -Pairs $Relais }
}
if ($Auto -or $SansDemande) {
    if (Test-ConfigJeu) { Write-Output 'Windows est deja configure pour le jeu.'; Start-Relais; return }
    if ($SansDemande) { Write-Output "Windows n'est pas configure : lancez ouvrir_reseau.ps1 -Port $Port en administrateur."; exit 1 }
    # Start-Process ignore -WhatIf dans PowerShell 5.1 : le verifier ici.
    if (-not $PSCmdlet.ShouldProcess("port $Port depuis $Autre", 'Configurer Windows')) { return }
    Write-Output 'Windows va demander votre accord pour ouvrir le port du jeu : cliquez sur Oui.'
    $arguments = "-NoProfile -ExecutionPolicy Bypass -File `"$PSCommandPath`" -Port $Port -Autre $($Autre -join ',')"
    if ($Distribution) { $arguments += " -Distribution `"$Distribution`"" }
    try { Start-Process powershell.exe -Verb RunAs -Wait -WindowStyle Hidden -ArgumentList $arguments }
    catch { Write-Output 'Accord refuse : l''autre PC ne pourra pas se connecter.'; exit 1 }
    if (Test-ConfigJeu) { Write-Output 'Windows est configure : l''autre PC peut se connecter.'; Start-Relais; return }
    Write-Output 'La configuration de Windows a echoue. Lancez ouvrir_reseau.ps1 en administrateur pour voir l''erreur.'; exit 1
}

Remove-ConfigJeu
if ($ipWsl) {
    if ($PSCmdlet.ShouldProcess("${ecoute}:$Port vers ${ipWsl}:$Port", 'Rediriger le port TCP')) {
        $sortie = netsh interface portproxy add v4tov4 listenaddress=$ecoute listenport=$Port connectaddress=$ipWsl connectport=$Port
        if ($LASTEXITCODE -ne 0) { throw "Echec de la redirection : $sortie" }
        if (-not (Wait-Ecoute)) {
            Restart-Service iphlpsvc -Force  # service Windows qui execute les redirections
            if (-not (Wait-Ecoute)) { throw "Windows n'ecoute pas sur le port $Port malgre la redirection." }
        }
    }
}
foreach ($p in $protocoles) {
    if ($PSCmdlet.ShouldProcess("$p $Port depuis $Autre", 'Autoriser dans le pare-feu Windows')) {
        $null = New-NetFirewallRule -DisplayName $regle -Direction Inbound -Action Allow -Protocol $p -LocalPort $Port -RemoteAddress $Autre
    }
    if ($mode -eq 'mirrored' -and (Get-Command New-NetFirewallHyperVRule -ErrorAction SilentlyContinue)) {
        if ($PSCmdlet.ShouldProcess("$p $Port depuis $Autre", 'Autoriser dans le pare-feu Hyper-V de WSL')) {
            $null = New-NetFirewallHyperVRule -Name "$regle $p" -DisplayName $regle -Direction Inbound -Action Allow -VMCreatorId $vmWsl -Protocol $p -LocalPorts $Port -RemoteAddresses $Autre
        }
    }
}
if (-not (Get-RegleActive $reglePing) -and $PSCmdlet.ShouldProcess('ping depuis LocalSubnet', 'Autoriser dans le pare-feu Windows')) {
    $null = New-NetFirewallRule -DisplayName $reglePing -Direction Inbound -Protocol ICMPv4 -IcmpType 8 -RemoteAddress LocalSubnet -Action Allow
}
Write-Output "Sur l'autre PC, saisir comme pair : ID_DE_CE_PC@${nomPC}:$Port (ou @${ipPC}:$Port)"
