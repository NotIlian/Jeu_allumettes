# Intégration du P2P (à réaliser)

Ce dossier est réservé aux fichiers réseau, par exemple `tcp.c`, `udp.c`,
`protocole.c` et leurs headers. Aucun transport n'est implémenté dans cette livraison.
Les modules ne doivent pas définir un autre `main()` : le programme commun est `main.c`.

## Contrat avec l'IHM

- `ihm_ouvrir()` crée une fenêtre X11 ; `ihm_fd()` renvoie son descripteur.
- `ihm_evenements_en_attente()` vérifie aussi les événements déjà mis en tampon par Xlib.
- `ihm_evenement(ihm, &vue)` renvoie une intention (prise, nouvelle partie, quitter).
- `ihm_afficher(ihm, &vue)` affiche l'état fourni, sans modifier `Jeu`.
- `VueIHM.joueur_local` vaut 1 ou 2 pour un joueur, -1 pour un spectateur.
- `autoriser_coup` est piloté par le contrôleur réseau. Mettre à zéro si la partie
  n'est pas prête, si une synchronisation est en cours ou si le pair est déconnecté.
- `autoriser_rejouer` doit rester à zéro tant qu'un protocole de nouvelle partie
  négociée entre pairs n'a pas été ajouté.

## Boucle principale à adapter

1. Initialiser les sockets et l'état local (même nombre initial sur tous les pairs).
2. Traiter les événements X11 déjà en attente, puis surveiller le descripteur X11
   et les sockets avec `select()` (voir références). Ne pas bloquer l'IHM sur un
   `accept()` ou un `recv()` ; prévoir la lecture partielle en TCP.
3. Pour un coup local, vérifier le joueur et la prise avec `jeu_coup_valide`,
   transmettre l'action selon le futur protocole et appliquer le coup suivant
   la stratégie de cohérence retenue. Ne pas traiter deux fois le même tour.
4. Pour un coup reçu, vérifier l'identité de l'émetteur, l'identifiant de partie,
   le numéro de tour, les règles et la cohérence de l'état avant `jeu_jouer()`.
5. Rafraîchir l'IHM après chaque changement d'état local ou de connexion.

Proposition (pas encore implémentée) : message contenant identifiant de partie,
numéro de tour, identifiant du joueur, prise, état avant/après ou empreinte.
Ne pas envoyer directement une structure C brute (padding, ordre des octets).
En UDP prévoir ACK, retransmission, dédoublonnage et rejet des tours inattendus.
Pour les spectateurs, prévoir la synchronisation initiale et la diffusion des coups.
Le traitement des pertes, déconnexions et divergences doit être spécifié et testé.

## Sources du sujet

- IBM : https://developer.ibm.com/tutorials/l-sock/
- Les sockets en C (section IV-A, select) : https://broux.developpez.com/articles/c/sockets/#LV
- Université de Crète, support CS556, pages 88–91 : https://www.csd.uoc.gr/~hy556/material/tutorials/cs556-3rd-tutorial.pdf
