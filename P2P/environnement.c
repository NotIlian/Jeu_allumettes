#define _POSIX_C_SOURCE 200809L
#include "environnement.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <limits.h>
#include <sys/socket.h>
#include <sys/wait.h>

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
/* Lance ouvrir_reseau.ps1, situe a cote de l'executable. Les valeurs passent en arguments
   ($1, $2...) et ne sont jamais interpretees par le shell. sortie=-1 : sortie du jeu. */
static pid_t lancer_script(const char *option,const char *port,const char *pairs,int sortie) {
    static const char commande[]=
        "PS=/mnt/c/Windows/System32/WindowsPowerShell/v1.0/powershell.exe; [ -x \"$PS\" ] || PS=powershell.exe\n"
        "F=$(wslpath -w \"$1\") || exit 1\n"
        "if [ \"$2\" = -Adresse ]; then exec \"$PS\" -NoProfile -ExecutionPolicy Bypass -File \"$F\" -Adresse </dev/null; fi\n"
        "set -- \"$2\" -Port \"$3\" ${4:+-Relais \"$4\"}\n"
        "exec \"$PS\" -NoProfile -ExecutionPolicy Bypass -File \"$F\" \"$@\" -Distribution \"$WSL_DISTRO_NAME\" </dev/null";
    char chemin[PATH_MAX+32]; ssize_t n=readlink("/proc/self/exe",chemin,PATH_MAX-1);
    if(n<=0) return -1;
    chemin[n]=0; char *fin=strrchr(chemin,'/'); if(!fin) return -1;
    strcpy(fin,"/windows/ouvrir_reseau.ps1");
    if(access(chemin,R_OK)) return -1;
    pid_t p=fork();
    if(p==0) {
        if(sortie>=0) { dup2(sortie,STDOUT_FILENO); close(sortie); }
        execl("/bin/sh","sh","-c",commande,"sh",chemin,option,port,pairs,(char *)NULL); _exit(127);
    }
    return p;
}
int preparer_windows(int port,const char *pairs_udp,int demander) {
    char texte[16]; snprintf(texte,sizeof texte,"%d",port);
    return environnement()->systeme!=SYS_LINUX && lancer_script(demander?"-Auto":"-SansDemande",texte,pairs_udp,-1)>0;
}
const char *adresse_locale(void) {
    static char texte[96]; static int pret=0; char ip[INET_ADDRSTRLEN]="",nom[64]="";
    if(pret) return texte;
    pret=1;
    if(environnement()->nat) {
        int tube[2]; char buf[128]=""; if(pipe(tube)) return texte;
        pid_t p=lancer_script("-Adresse","","",tube[1]); close(tube[1]);
        size_t total=0; ssize_t n;
        while(total<sizeof buf-1 && (n=read(tube[0],buf+total,sizeof buf-1-total))>0) total+=(size_t)n;
        close(tube[0]); if(p>0) waitpid(p,NULL,0);
        buf[total]=0; /* "IPv4 NOM" */
        struct in_addr a; if(sscanf(buf,"%15s %63s",ip,nom)==2 && inet_pton(AF_INET,ip,&a)==1) snprintf(texte,sizeof texte,"%s (%s)",nom,ip);
        return texte;
    }
    /* connect() en UDP n'envoie rien : il choisit seulement la carte reseau. */
    int fd=socket(AF_INET,SOCK_DGRAM,0); struct sockaddr_in a={.sin_family=AF_INET,.sin_port=htons(9)};
    socklen_t len=sizeof a; inet_pton(AF_INET,"192.0.2.1",&a.sin_addr);
    if(fd>=0 && !connect(fd,(struct sockaddr *)&a,sizeof a) && !getsockname(fd,(struct sockaddr *)&a,&len)) inet_ntop(AF_INET,&a.sin_addr,ip,sizeof ip);
    if(fd>=0) close(fd);
    if(ip[0] && !gethostname(nom,sizeof nom-1)) snprintf(texte,sizeof texte,"%s (%s)",nom,ip);
    return texte;
}
