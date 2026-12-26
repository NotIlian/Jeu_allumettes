<#
Relais UDP entre WSL 2 (reseau NAT) et le reseau local. Lance par ouvrir_reseau.ps1 -Relais.
Windows ne sait rediriger que TCP (portproxy) : ce script fait le meme travail en UDP.
Il ne connait pas le jeu : il transmet les octets, seulement entre WSL et les pairs donnes.

Entre le jeu et le relais, chaque datagramme commence par une ligne "IP:PORT" :
destinataire a l'aller, expediteur au retour. Le jeu controle donc la vraie source.
Il s'arrete quand le jeu envoie "FIN", ou apres 5 s sans nouvelles du jeu.
#>
param(
    [Parameter(Mandatory)][int]$Port,
    [Parameter(Mandatory)][string]$IpWsl,
    [Parameter(Mandatory)][string]$Pairs,
    [string]$Ecoute = '0.0.0.0'
)
$ErrorActionPreference = 'Stop'
$connus = @{}
foreach ($p in $Pairs -split ',') {
    $ip, $numero = $p -split ':'
    $connus[$p] = New-Object Net.IPEndPoint([Net.IPAddress]::Parse($ip), [int]$numero)
}
$jeu = New-Object Net.IPEndPoint([Net.IPAddress]::Parse($IpWsl), $Port)
$ascii = [Text.Encoding]::ASCII
$tampon = New-Object byte[] 2048
$s = New-Object Net.Sockets.Socket([Net.Sockets.AddressFamily]::InterNetwork, [Net.Sockets.SocketType]::Dgram, [Net.Sockets.ProtocolType]::Udp)
try {
    # SIO_UDP_CONNRESET : un pair pas encore lance ne doit pas interrompre la reception.
    $null = $s.IOControl(-1744830452, [byte[]](0,0,0,0), $null)
    try { $s.Bind((New-Object Net.IPEndPoint([Net.IPAddress]::Parse($Ecoute), $Port))) }
    catch { Write-Output "Relais UDP : le port $Port est deja utilise dans Windows."; exit 1 }
    Write-Output "Relais UDP actif sur le port $Port."
    $horloge = [Diagnostics.Stopwatch]::StartNew()
    $limite = 30000; $salut = 0; $vu = $false
    while ($horloge.ElapsedMilliseconds -lt $limite) {
        if (-not $vu -and $horloge.ElapsedMilliseconds -ge $salut) {
            # Ce premier envoi autorise les reponses de WSL dans le pare-feu ; le jeu l'ignore.
            $null = $s.SendTo([byte[]](10), $jeu); $salut += 500
        }
        if (-not $s.Poll(100000, [Net.Sockets.SelectMode]::SelectRead)) { continue }
        [Net.EndPoint]$source = New-Object Net.IPEndPoint([Net.IPAddress]::Any, 0)
        try {
            $n = $s.ReceiveFrom($tampon, [ref]$source)
            $cle = "$source"
            if ($cle -eq "$jeu") {
                $vu = $true; $limite = $horloge.ElapsedMilliseconds + 5000
                $fin = [Array]::IndexOf($tampon, [byte]10, 0, $n)
                if ($fin -lt 0) { continue }
                $entete = $ascii.GetString($tampon, 0, $fin)
                if ($entete -eq 'FIN') { break }
                if ($connus.ContainsKey($entete)) { $null = $s.SendTo($tampon, $fin + 1, $n - $fin - 1, [Net.Sockets.SocketFlags]::None, $connus[$entete]) }
            } elseif ($connus.ContainsKey($cle)) {
                $entete = $ascii.GetBytes("$cle`n")
                $paquet = New-Object byte[] ($entete.Length + $n)
                [Array]::Copy($entete, $paquet, $entete.Length)
                [Array]::Copy($tampon, 0, $paquet, $entete.Length, $n)
                $null = $s.SendTo($paquet, $jeu)
            }
        } catch [Net.Sockets.SocketException] { continue }  # datagramme perdu : le jeu reemet
    }
} finally { $s.Close() }
