#include "P2P/environnement.h"
#include <arpa/inet.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void)
{
    char nom[64];
    assert(systeme_depuis_noyau("6.8.0-51-generic\n",0)==SYS_LINUX);
    assert(systeme_depuis_noyau("4.4.0-19041-Microsoft\n",1)==SYS_WSL1);
    assert(systeme_depuis_noyau("6.18.58.1-microsoft-standard-WSL2\n",1)==SYS_WSL2);
    assert(systeme_depuis_noyau("6.1.0-perso\n",1)==SYS_WSL2);
    assert(distribution_depuis_ligne("PRETTY_NAME=\"Ubuntu 24.04.5 LTS\"\n",nom,sizeof nom) && !strcmp(nom,"Ubuntu 24.04.5 LTS"));
    assert(!distribution_depuis_ligne("NAME=\"Ubuntu\"\n",nom,sizeof nom));
    assert(passerelle_depuis_ligne("eth0\t00000000\t018014AC\t0003\t0\t0\t0\t00000000\n")==inet_addr("172.20.128.1"));
    assert(passerelle_depuis_ligne("eth0\t008014AC\t00000000\t0001\t0\t0\t0\t00F0FFFF\n")==0);
    assert(passerelle_depuis_ligne("Iface\tDestination\tGateway\tFlags\n")==0);
    const Environnement *e=environnement();
    assert(e==environnement() && e->libelle[0] && (e->nat || !e->passerelle));
    printf("OK environnement : %s\n",e->libelle);
    return 0;
}
