#define _POSIX_C_SOURCE 200809L
#include "environnement.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

Systeme systeme_depuis_noyau(const char *s,int variable_wsl) {
    /* WSL 1 : "4.4.0-19041-Microsoft" ; WSL 2 : "...-microsoft-standard-WSL2". */
    if(strstr(s,"WSL2") || strstr(s,"microsoft-standard")) return SYS_WSL2;
    if(strstr(s,"Microsoft")) return SYS_WSL1;
    return variable_wsl?SYS_WSL2:SYS_LINUX; /* WSL 2 avec un noyau personnalise */
}
int distribution_depuis_ligne(const char *l,char *nom,unsigned taille) {
    static const char cle[]="PRETTY_NAME=";
    if(!taille || strncmp(l,cle,sizeof cle-1)) return 0;
    l+=sizeof cle-1;
    unsigned n=0;
    for(;*l && *l!='\n';l++) if(*l>=32 && *l<=126 && *l!='"' && *l!='\'' && n+1<taille) nom[n++]=*l;
    nom[n]=0; return n>0;
}
uint32_t passerelle_depuis_ligne(const char *l) {
    /* /proc/net/route donne deja les adresses dans l'ordre reseau en memoire. */
    char iface[32]; unsigned long dest,gw; unsigned flags;
    if(sscanf(l,"%31s %lx %lx %x",iface,&dest,&gw,&flags)!=4) return 0;
    return dest==0 && (flags&2u)?(uint32_t)gw:0; /* 2 = RTF_GATEWAY */
}
static int reseau_nat(void) {
    char mode[32]=""; FILE *f=popen("wslinfo --networking-mode 2>/dev/null","r");
    if(f) { if(!fgets(mode,sizeof mode,f)) mode[0]=0; pclose(f); }
    /* Les anciennes versions de WSL n'ont pas wslinfo et ne connaissent que NAT. */
    return !mode[0] || !strncmp(mode,"nat",3);
}
const Environnement *environnement(void) {
    static Environnement e; static int pret=0;
    if(pret) return &e;
    pret=1;
    char ligne[256]=""; FILE *f=fopen("/proc/sys/kernel/osrelease","r");
    if(f) { if(!fgets(ligne,sizeof ligne,f)) ligne[0]=0; fclose(f); }
    /* Un conteneur Docker partage le noyau de WSL, mais pas son reseau. */
    if(access("/.dockerenv",F_OK)) e.systeme=systeme_depuis_noyau(ligne,getenv("WSL_DISTRO_NAME")!=NULL);
    snprintf(e.distribution,sizeof e.distribution,"Linux");
    f=fopen("/etc/os-release","r");
    if(f) { while(fgets(ligne,sizeof ligne,f)) if(distribution_depuis_ligne(ligne,e.distribution,sizeof e.distribution)) break; fclose(f); }
    if(e.systeme==SYS_WSL2) e.nat=reseau_nat();
    if(e.nat && (f=fopen("/proc/net/route","r"))) {
        while(!e.passerelle && fgets(ligne,sizeof ligne,f)) e.passerelle=passerelle_depuis_ligne(ligne);
        fclose(f);
    }
    snprintf(e.libelle,sizeof e.libelle,"%s (%s)",e.distribution,e.systeme==SYS_LINUX?"Linux natif":e.systeme==SYS_WSL1?"WSL 1":e.nat?"WSL 2, reseau NAT":"WSL 2, reseau partage");
    return &e;
}
