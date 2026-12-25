<#
Rend le jeu, lance dans WSL, joignable depuis un autre PC du reseau local.
Le jeu l'appelle lui-meme avec -Auto. Inutile sous Linux natif.
A la main, l'executer dans PowerShell administrateur :

  .\ouvrir_reseau.ps1                          ouvre le port TCP 5000
  .\ouvrir_reseau.ps1 -Autre 192.168.1.20      autorise seulement ce PC (ou IP1,IP2)
  .\ouvrir_reseau.ps1 -Supprimer               retire la configuration
  .\ouvrir_reseau.ps1 -WhatIf                  affiche sans rien modifier
  .\ouvrir_reseau.ps1 -Auto                    configure si besoin, en demandant l'accord de Windows
  .\ouvrir_reseau.ps1 -Adresse                 affiche seulement l'adresse de ce PC

A relancer si l'adresse de WSL ou du PC change (apres un redemarrage).
#>
[CmdletBinding(SupportsShouldProcess)]
param(
    [ValidateRange(1,65535)][int]$Port = 5000,
    [string[]]$Autre = 'LocalSubnet',
    [string]$Distribution,
    [switch]$Supprimer,
    [switch]$Auto,
    [switch]$Adresse
)
$ErrorActionPreference = 'Stop'
$Autre = @($Autre -split ',')  # -File transmet "IP1,IP2" en un seul texte
$identite = New-Object Security.Principal.WindowsPrincipal([Security.Principal.WindowsIdentity]::GetCurrent())
$admin = $identite.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if (-not $admin -and -not $WhatIfPreference -and -not $Auto -and -not $Adresse) { throw 'Relancez ce script dans PowerShell en tant qu''administrateur.' }

$regle = "Jeu allumettes $Port"
$vmWsl = '{40E0AC32-46A5-458A-A0B2-2B479E8F2E90}'  # identifiant de WSL pour le pare-feu Hyper-V

# Adresse IPv4 de la carte qui mene a la box (Wi-Fi ou Ethernet).
$route = Get-NetRoute -DestinationPrefix '0.0.0.0/0' |
    Sort-Object { $_.RouteMetric + (Get-NetIPInterface -InterfaceIndex $_.InterfaceIndex -AddressFamily IPv4).InterfaceMetric } |
    Select-Object -First 1
if (-not $route) { throw 'Aucune connexion reseau trouvee.' }
$ipPC = (Get-NetIPAddress -InterfaceIndex $route.InterfaceIndex -AddressFamily IPv4 | Select-Object -First 1).IPAddress
if ($Adresse) { Write-Output $ipPC; return }

function Remove-ConfigJeu {
    if ($PSCmdlet.ShouldProcess("${ipPC}:$Port et regle '$regle'", 'Retirer l''ancienne configuration')) {
        $null = netsh interface portproxy delete v4tov4 listenaddress=$ipPC listenport=$Port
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
    $protocoles = @('TCP')  # portproxy ne relaie pas UDP
    $routeWsl = "$(wsl @cible -e ip -4 route get 1.1.1.1)"
    if ($routeWsl -notmatch '\bsrc (\d+\.\d+\.\d+\.\d+)') { throw 'Adresse IPv4 de WSL introuvable.' }
    $ipWsl = $Matches[1]
}

# Lecture du registre : possible sans droits administrateur et independante de la langue.
function Test-ConfigJeu {
    if ($ipWsl) {
        $relais = Get-ItemProperty 'HKLM:\SYSTEM\CurrentControlSet\Services\PortProxy\v4tov4\tcp' -ErrorAction SilentlyContinue
        if (-not $relais -or $relais."$ipPC/$Port" -ne "$ipWsl/$Port") { return $false }
    }
    $cles = Get-ItemProperty 'HKLM:\SYSTEM\CurrentControlSet\Services\SharedAccess\Parameters\FirewallPolicy\FirewallRules'
    $regles = @($cles.PSObject.Properties | ForEach-Object { "$($_.Value)" } | Where-Object { $_.Contains("|Name=$regle|") -and $_ -match '\|Active=TRUE\|' })
    foreach ($p in $protocoles) {
        $numero = @{ TCP = 6; UDP = 17 }[$p]
        $texte = @($regles | Where-Object { $_ -match "\|Protocol=$numero\|" }) -join ''
        if (-not $texte) { return $false }
        if ($texte.Contains('RA4=LocalSubnet|')) { continue }
        foreach ($ip in $Autre) { if (-not $texte.Contains("RA4=$ip|")) { return $false } }
    }
    return $true
}
if ($Auto) {
    if (Test-ConfigJeu) { Write-Output 'Windows est deja configure pour le jeu.'; return }
    # Start-Process ignore -WhatIf dans PowerShell 5.1 : le verifier ici.
    if (-not $PSCmdlet.ShouldProcess("port $Port depuis $Autre", 'Configurer Windows')) { return }
    Write-Output 'Windows va demander votre accord pour ouvrir le port du jeu : cliquez sur Oui.'
    $arguments = "-NoProfile -ExecutionPolicy Bypass -File `"$PSCommandPath`" -Port $Port -Autre $($Autre -join ',')"
    if ($Distribution) { $arguments += " -Distribution `"$Distribution`"" }
    try { Start-Process powershell.exe -Verb RunAs -Wait -WindowStyle Hidden -ArgumentList $arguments }
    catch { Write-Output 'Accord refuse : l''autre PC ne pourra pas se connecter.'; exit 1 }
    if (Test-ConfigJeu) { Write-Output 'Windows est configure : l''autre PC peut se connecter.'; return }
    Write-Output 'La configuration de Windows a echoue. Lancez ouvrir_reseau.ps1 en administrateur pour voir l''erreur.'; exit 1
}

Remove-ConfigJeu
if ($ipWsl) {
    if ($PSCmdlet.ShouldProcess("${ipPC}:$Port vers ${ipWsl}:$Port", 'Rediriger le port TCP')) {
        $sortie = netsh interface portproxy add v4tov4 listenaddress=$ipPC listenport=$Port connectaddress=$ipWsl connectport=$Port
        if ($LASTEXITCODE -ne 0) { throw "Echec de la redirection : $sortie" }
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
Write-Output "Sur l'autre PC, saisir comme pair : ID_DE_CE_PC@${ipPC}:$Port"
