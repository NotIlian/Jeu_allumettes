#!/usr/bin/env python3
"""Essais des deux attaques decrites dans le rapport (partie VI), sur notre
propre jeu, en local, avec deux pairs sur la meme machine et un troisieme
programme jouant l'attaquant. A lancer depuis la racine du projet, apres
`make`, sous Linux ou WSL :

    python3 Rapport/essais_attaques.py

Reutilise le banc de test tests/test_reseau.py (classe Pair, fonctions ports,
wait, synchronized). N'attaque aucune machine distante.
"""
import pathlib, socket, sys, time, uuid

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
sys.dont_write_bytecode = True
from test_reseau import Pair, ports, wait, synchronized  # noqa: E402


# --- Empreinte FNV-1a, identique a P2P/protocole.c -------------------------
def _ajouter(h, x):
    for k in range(4):
        h = ((h ^ ((x >> (8 * k)) & 0xFF)) * 16777619) & 0xFFFFFFFF
    return h


def hash_initial(session, nombre, joueurs, total):
    h = 2166136261
    for b in session.encode():
        h = ((h ^ b) * 16777619) & 0xFFFFFFFF
    for x in (nombre, joueurs, total):
        h = _ajouter(h, x)
    return h


def hash_coup(h, auteur, prise, tour, restantes, joueur, gagnant):
    for x in (auteur, prise, tour, restantes, joueur, gagnant):
        h = _ajouter(h, x)
    return h


# --- Envoi des faux messages ----------------------------------------------
def envoyer_tcp(port, *lignes):
    c = socket.create_connection(("127.0.0.1", port))
    c.sendall("".join(l + "\n" for l in lignes).encode())
    time.sleep(0.6)
    c.close()


def envoyer_udp(port, ligne):
    c = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    c.sendto((ligne + "\n").encode(), ("127.0.0.1", port))
    c.close()


def scenario(titre, mode, attaque):
    """Lance une partie 2 joueurs, joue le 1er coup (J1 prend 3), puis appelle
    attaque(ports, session, empreinte_apres_coup_1) et affiche l'etat des pairs."""
    session = "essai_" + uuid.uuid4().hex[:6]
    ps = ports(2, mode)
    pairs = [Pair(mode, i, ps, 2, 10, session) for i in (1, 2)]
    try:
        wait(pairs, lambda: synchronized(pairs, 0, 10, 0))
        pairs[0].send(3)  # J1 prend 3 : 10 -> 7
        wait(pairs, lambda: synchronized(pairs, 1, 7, 0))
        marque = [len(p.log) for p in pairs]
        h1 = hash_coup(hash_initial(session, 10, 2, 2), 1, 3, 1, 7, 2, 0)
        attaque(ps, session, h1)
        time.sleep(1.5)
        for p in pairs:
            p.update()
        print("\n==", titre, "(" + mode.upper() + ")")
        for p, m in zip(pairs, marque):
            nouveau = [l for l in p.log[m:] if l]
            print("  J%d : %s" % (p.id, nouveau[:3] or ["(aucun message)"]))
    finally:
        for p in pairs:
            p.close()


def faux_move(session, h, auteur, prise, avant=7, tour=2, apres=None):
    apres = avant - prise if apres is None else apres
    joueur_suivant = 1 if auteur == 2 else 2
    h2 = hash_coup(h, auteur, prise, tour, apres, joueur_suivant, 0)
    return "V1|%s|%d|MOVE|2|2|10|%d|%d|%d|%d|%08x|%08x" % (
        session, auteur, tour, prise, avant, apres, h, h2)


def faux_quit(session):
    return "V1|%s|2|QUIT|2|2|10" % session


if __name__ == "__main__":
    # --- Scenario 1 : interrompre la partie avec un faux QUIT
    scenario("Scenario 1 : faux QUIT au nom de J2", "tcp",
             lambda ps, s, h: envoyer_tcp(ps[0], faux_quit(s)))

    # --- Scenario 2 : jouer a la place de l'adversaire (faux MOVE valide)
    scenario("Scenario 2 : faux MOVE au nom de J2 (prend 3)", "tcp",
             lambda ps, s, h: envoyer_tcp(ps[0], faux_move(s, h, 2, 3)))

    # --- Attaques que le programme doit refuser
    scenario("Refus : J1 rejoue hors de son tour", "tcp",
             lambda ps, s, h: envoyer_tcp(ps[1], faux_move(s, h, 1, 1)))
    scenario("Refus : allumettes restantes faussees", "tcp",
             lambda ps, s, h: envoyer_tcp(ps[0], faux_move(s, h, 2, 1, apres=3)))
    scenario("Refus : rejeu du coup 1 (x3)", "tcp",
             lambda ps, s, h: envoyer_tcp(
                 ps[1], *([("V1|%s|1|MOVE|2|2|10|1|3|10|7|%08x|%08x" % (
                     s, hash_initial(s, 10, 2, 2), h))] * 3)))
    scenario("Refus : faux QUIT depuis un autre port", "udp",
             lambda ps, s, h: envoyer_udp(ps[0], faux_quit(s)))
