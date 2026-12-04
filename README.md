JEU DES ALLUMETTES — PROJET RESEAUX 2026-2027

Version : IHM et moteur de jeu local, préparation de l'intégration P2P.

INSTALLATION (Linux / WSL2 avec WSLg ou serveur X11)
    sudo apt update
    sudo apt install build-essential libx11-dev xfonts-base xfonts-75dpi
    make
    ./main.out

Autre lancement : make run
Mode terminal : make console ou ./main.out --console
Le code graphique utilise Xlib. Sous Windows, utiliser WSL2 ; le Makefile
conserve le nettoyage PowerShell natif, mais pas la compilation graphique native.
Si la fenêtre ne s'ouvre pas, vérifier DISPLAY et WSLg / serveur X11.

UTILISATION
- Deux joueurs alternent sur le même PC dans cette version locale.
- Prendre 1, 2 ou 3 bâtonnets, avec les boutons ou les touches 1, 2, 3.
- Le joueur qui retire le dernier gagne (règle du programme original).
- Les allumettes sont dessinées avec une tige en bois et une tête rouge.
- Choisir de 1 à 60 bâtonnets avec - et +, puis Nouvelle partie (ou R).
  La limite de 60 permet d'afficher chaque bâtonnet dans la fenêtre 960x650.
- Échap ou Quitter ferme la fenêtre.

ORGANISATION
    main.c                contrôleur et boucle select()
    Allumette/            règles et état du jeu (indépendants de X11 et du réseau)
    IHM/                  affichage X11, événements et intentions de l'utilisateur
    P2P/                  dossier réservé au réseau, contrat d'intégration
    tests/                tests du moteur (make test)
    captures/             captures réelles de la fenêtre sous Xvfb

MAKEFILE
    make help       aide
    make list       sources détectées
    make test       tests du moteur
    make clean      supprime .o et .d
    make mproper    supprime aussi .out et .exe récursivement

VALIDATION
Compilation GCC Linux, tests du moteur, mode console, clics simulés sous Xvfb :
prises, victoire, blocage des prises après victoire,
nouvelle partie et fermeture. Pas de test WSLg ni de réseau TCP/UDP à ce stade.

SOURCES
Sujet PROJET-RES-2026-2027-P2P.pdf fourni.
Tutoriels réseau : voir P2P/README.md ; select() est utilisé dans main.c.
Makefile : https://cs.colby.edu/maxwell/courses/tutorials/maketutor/
RESTE A FAIRE POUR LE RENDU FINAL
TCP, UDP, communication avec plusieurs pairs (spectateurs), cohérence réseau,
captures Wireshark, analyse des vulnérabilités et rapport. Le mode local ne
constitue pas encore le jeu en réseau demandé dans le sujet.
