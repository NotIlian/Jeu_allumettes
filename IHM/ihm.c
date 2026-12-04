#include "ihm.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 960
#define H 650

typedef struct
{
    int x, y, w, h;
} Rect;
enum
{
    BG,
    ENCRE,
    BLANC,
    BORD,
    GRIS,
    CLAIR,
    ROUGE,
    BOIS,
    NB_COULEURS
};
struct IHM
{
    Display *d;
    Window fenetre;
    GC gc;
    Pixmap tampon;
    Atom fermer;
    XFontStruct *petit, *normal, *grand;
    unsigned long couleurs[NB_COULEURS];
    int nombre;
};
static const Rect prises[] = {{672, 358, 264, 42}, {672, 408, 264, 42}, {672, 458, 264, 42}};
static const Rect moins = {672, 550, 40, 36}, plus = {896, 550, 40, 36}, rejouer = {672, 594, 264, 36};
static const Rect quitter = {820, 24, 116, 34};
static int dedans(Rect r, int x, int y) { return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h; }
static void couleur(IHM *i, int c) { XSetForeground(i->d, i->gc, i->couleurs[c]); }
static void rect(IHM *i, Rect r, int c)
{
    couleur(i, c);
    XFillRectangle(i->d, i->tampon, i->gc, r.x, r.y, (unsigned)r.w, (unsigned)r.h);
}
static void cadre(IHM *i, Rect r, int c)
{
    couleur(i, c);
    XDrawRectangle(i->d, i->tampon, i->gc, r.x, r.y, (unsigned)(r.w - 1), (unsigned)(r.h - 1));
}
static void texte(IHM *i, int x, int y, const char *s, int c, XFontStruct *f)
{
    couleur(i, c);
    XSetFont(i->d, i->gc, f->fid);
    XDrawString(i->d, i->tampon, i->gc, x, y, s, (int)strlen(s));
}
static void centre(IHM *i, Rect r, const char *s, int c, XFontStruct *f)
{
    int largeur = XTextWidth(f, s, (int)strlen(s));
    texte(i, r.x + (r.w - largeur) / 2, r.y + (r.h + f->ascent - f->descent) / 2, s, c, f);
}
static void bouton(IHM *i, Rect r, const char *s, int actif, int choisi)
{
    rect(i, r, !actif ? CLAIR : choisi ? ENCRE
                                       : BLANC);
    cadre(i, r, !actif ? BORD : choisi ? ENCRE
                                       : ENCRE);
    centre(i, r, s, !actif ? GRIS : choisi ? BLANC
                                           : ENCRE,
           i->normal);
}
static XFontStruct *police(Display *d, const char *nom)
{
    XFontStruct *f = XLoadQueryFont(d, nom);
    return f ? f : XLoadQueryFont(d, "fixed");
}
IHM *ihm_ouvrir(void)
{
    static const char *hex[] = {"#f4f2ec", "#222722", "#ffffff", "#d1d1c7", "#656b63", "#e8e8e1", "#a72b35", "#d1a26d"};
    IHM *i = calloc(1, sizeof *i);
    if (!i)
        return NULL;
    i->d = XOpenDisplay(NULL);
    if (!i->d)
    {
        free(i);
        return NULL;
    }
    int e = DefaultScreen(i->d);
    Colormap cm = DefaultColormap(i->d, e);
    for (int k = 0; k < NB_COULEURS; k++)
    {
        XColor c, exact;
        i->couleurs[k] = XAllocNamedColor(i->d, cm, hex[k], &c, &exact) ? c.pixel : BlackPixel(i->d, e);
    }
    i->fenetre = XCreateSimpleWindow(i->d, RootWindow(i->d, e), 20, 20, W, H, 0, i->couleurs[ENCRE], i->couleurs[BG]);
    i->gc = XCreateGC(i->d, i->fenetre, 0, NULL);
    i->tampon = XCreatePixmap(i->d, i->fenetre, W, H, (unsigned)DefaultDepth(i->d, e));
    i->petit = police(i->d, "-adobe-helvetica-medium-r-normal--14-*-*-*-*-*-iso8859-1");
    i->normal = police(i->d, "-adobe-helvetica-bold-r-normal--16-*-*-*-*-*-iso8859-1");
    i->grand = police(i->d, "-adobe-helvetica-bold-r-normal--24-*-*-*-*-*-iso8859-1");
    if (!i->petit || !i->normal || !i->grand)
    {
        ihm_fermer(i);
        return NULL;
    }
    XStoreName(i->d, i->fenetre, "Jeu des allumettes - EI4");
    XSizeHints hints = {0};
    hints.flags = PMinSize | PMaxSize;
    hints.min_width = hints.max_width = W;
    hints.min_height = hints.max_height = H;
    XSetWMNormalHints(i->d, i->fenetre, &hints);
    i->fermer = XInternAtom(i->d, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(i->d, i->fenetre, &i->fermer, 1);
    XSelectInput(i->d, i->fenetre, ExposureMask | ButtonPressMask | KeyPressMask | StructureNotifyMask);
    i->nombre = 10;
    XMapWindow(i->d, i->fenetre);
    XFlush(i->d);
    return i;
}
void ihm_fermer(IHM *i)
{
    if (!i)
        return;
    if (i->petit)
        XFreeFont(i->d, i->petit);
    if (i->normal)
        XFreeFont(i->d, i->normal);
    if (i->grand)
        XFreeFont(i->d, i->grand);
    XFreePixmap(i->d, i->tampon);
    XFreeGC(i->d, i->gc);
    XDestroyWindow(i->d, i->fenetre);
    XCloseDisplay(i->d);
    free(i);
}
int ihm_fd(const IHM *i) { return ConnectionNumber(i->d); }
int ihm_evenements_en_attente(IHM *i) { return XPending(i->d); }
static int peut_prendre(const VueIHM *v, int p)
{
    return v->autoriser_coup && (v->joueur_local == 0 || v->joueur_local == v->jeu->joueur) &&
           jeu_coup_valide(v->jeu, v->jeu->joueur, p);
}
/* Une allumette : tige de bois et tete rouge, sans arrondis. */
static void baton(IHM *i, int x, int y, int w, int h)
{
    rect(i, (Rect){x, y + 3, w - 4, h - 6}, BOIS);
    rect(i, (Rect){x + w - 11, y, 11, h}, ROUGE);
    cadre(i, (Rect){x + w - 11, y, 11, h}, ENCRE);
}
void ihm_afficher(IHM *i, const VueIHM *v)
{
    const Jeu *j = v->jeu;
    char buf[128];
    rect(i, (Rect){0, 0, W, H}, BG);
    rect(i, (Rect){0, 0, W, 6}, ENCRE);
    texte(i, 24, 43, "JEU DES ALLUMETTES", ENCRE, i->grand);
    texte(i, 24, 65, "Retire 1, 2 ou 3 batonnets. Le dernier gagne.", GRIS, i->petit);
    bouton(i, quitter, "Quitter", 1, 0);
    rect(i, (Rect){24, 88, 620, 542}, BLANC);
    cadre(i, (Rect){24, 88, 620, 542}, BORD);
    texte(i, 44, 120, "PLATEAU DE JEU", ENCRE, i->normal);
    snprintf(buf, sizeof buf, "%d / %d batonnets", j->restantes, j->initial);
    texte(i, 44, 148, buf, ENCRE, i->normal);
    rect(i, (Rect){48, 166, 572, 410}, BG);
    cadre(i, (Rect){48, 166, 572, 410}, BORD);
    int cols = j->initial <= 20 ? 5 : 10;
    int largeur = cols == 5 ? 88 : 47, hauteur = cols == 5 ? 24 : 15;
    int dx = cols == 5 ? 108 : 55, dy = cols == 5 ? 58 : 44;
    int lignes = (j->initial + cols - 1) / cols;
    int y0 = 166 + (410 - ((lignes - 1) * dy + hauteur)) / 2;
    for (int k = 0; k < j->initial && k < MAX_ALLUMETTES; k++)
    {
        int n = j->initial - (k / cols) * cols;
        if (n > cols)
            n = cols;
        int x0 = 48 + (572 - ((n - 1) * dx + largeur)) / 2;
        int x = x0 + (k % cols) * dx, y = y0 + (k / cols) * dy;
        if (k < j->restantes)
            baton(i, x, y, largeur, hauteur);
        else
            cadre(i, (Rect){x, y, largeur, hauteur}, BORD);
    }
    if (j->gagnant)
    {
        rect(i, (Rect){153, 345, 362, 52}, ENCRE);
        snprintf(buf, sizeof buf, "JOUEUR %d A GAGNE !", j->gagnant);
        centre(i, (Rect){153, 345, 362, 52}, buf, BLANC, i->grand);
    }
    texte(i, 48, 600, "Les cases vides representent les batonnets pris.", GRIS, i->petit);
    rect(i, (Rect){660, 88, 288, 246}, BLANC);
    cadre(i, (Rect){660, 88, 288, 246}, BORD);
    texte(i, 672, 120, v->joueur_local == 0 ? "MODE LOCAL" : v->joueur_local == -1 ? "SPECTATEUR"
                                                                                   : "MODE P2P",
          GRIS, i->petit);
    snprintf(buf, sizeof buf, "Tour %u", j->tour + (j->gagnant ? 0 : 1));
    texte(i, 672, 153, buf, GRIS, i->petit);
    snprintf(buf, sizeof buf, j->gagnant ? "Joueur %d gagne" : "Joueur %d", j->gagnant ? j->gagnant : j->joueur);
    texte(i, 672, 192, buf, ENCRE, i->grand);
    if (v->joueur_local > 0)
    {
        snprintf(buf, sizeof buf, "Vous : joueur %d", v->joueur_local);
        texte(i, 672, 223, buf, ENCRE, i->petit);
    }
    else
        texte(i, 672, 223, j->gagnant ? "Partie terminee" : v->joueur_local == -1 ? "Observation"
                                                                                  : "A toi de jouer",
              ENCRE, i->petit);
    /* Limiter le statut a la largeur disponible, meme si le reseau envoie un texte long. */
    snprintf(buf, sizeof buf, "%s", v->statut ? v->statut : "");
    while (strlen(buf) > 0 && XTextWidth(i->petit, buf, (int)strlen(buf)) > 264)
        buf[strlen(buf) - 1] = '\0';
    texte(i, 672, 284, buf, GRIS, i->petit);
    rect(i, (Rect){672, 301, 264, 8}, CLAIR);
    if (j->initial > 0 && j->restantes > 0)
        rect(i, (Rect){672, 301, 264 * j->restantes / j->initial, 8}, ENCRE);
    texte(i, 672, 350, "CHOISIR UNE PRISE", GRIS, i->petit);
    for (int k = 0; k < 3; k++)
    {
        snprintf(buf, sizeof buf, "Prendre %d  [%d]", k + 1, k + 1);
        bouton(i, prises[k], buf, peut_prendre(v, k + 1), 1);
    }
    texte(i, 672, 539, "NOUVELLE PARTIE (1-60)", GRIS, i->petit);
    bouton(i, moins, "-", v->autoriser_rejouer && i->nombre > 1, 0);
    bouton(i, plus, "+", v->autoriser_rejouer && i->nombre < MAX_ALLUMETTES, 0);
    rect(i, (Rect){720, 550, 168, 36}, BLANC);
    cadre(i, (Rect){720, 550, 168, 36}, BORD);
    snprintf(buf, sizeof buf, "%d batonnets", i->nombre);
    centre(i, (Rect){720, 550, 168, 36}, buf, ENCRE, i->normal);
    bouton(i, rejouer, "Nouvelle partie [R]", v->autoriser_rejouer, 0);
    XCopyArea(i->d, i->tampon, i->fenetre, i->gc, 0, 0, W, H, 0, 0);
    XFlush(i->d);
}
ActionIHM ihm_evenement(IHM *i, const VueIHM *v)
{
    XEvent e;
    ActionIHM a = {IHM_RIEN, 0};
    XNextEvent(i->d, &e);
    if (e.type == ClientMessage && (Atom)e.xclient.data.l[0] == i->fermer)
        a.type = IHM_QUITTER;
    else if (e.type == Expose && e.xexpose.count == 0)
        ihm_afficher(i, v);
    else if (e.type == ButtonPress && e.xbutton.button == Button1)
    {
        int x = e.xbutton.x, y = e.xbutton.y;
        if (dedans(quitter, x, y))
            a.type = IHM_QUITTER;
        for (int k = 0; k < 3; k++)
        {
            if (dedans(prises[k], x, y) && peut_prendre(v, k + 1))
                a = (ActionIHM){IHM_PRENDRE, k + 1};
        }
        if (v->autoriser_rejouer)
        {
            if (dedans(moins, x, y) && i->nombre > 1)
            {
                i->nombre--;
                ihm_afficher(i, v);
            }
            if (dedans(plus, x, y) && i->nombre < MAX_ALLUMETTES)
            {
                i->nombre++;
                ihm_afficher(i, v);
            }
            if (dedans(rejouer, x, y))
                a = (ActionIHM){IHM_REJOUER, i->nombre};
        }
    }
    else if (e.type == KeyPress)
    {
        KeySym k = XLookupKeysym(&e.xkey, 0);
        if (k == XK_Escape)
            a.type = IHM_QUITTER;
        else if (k >= XK_1 && k <= XK_3 && peut_prendre(v, (int)(k - XK_1 + 1)))
            a = (ActionIHM){IHM_PRENDRE, (int)(k - XK_1 + 1)};
        else if ((k == XK_r || k == XK_R) && v->autoriser_rejouer)
            a = (ActionIHM){IHM_REJOUER, i->nombre};
    }
    return a;
}
