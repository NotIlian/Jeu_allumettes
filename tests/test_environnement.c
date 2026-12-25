#include "P2P/environnement.h"
#include "P2P/config.h"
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
    Config c; config_defaut(&c);
    assert(config_pair(&c,"2@localhost:5001") && !strcmp(c.pairs[1].ip,"127.0.0.1") && c.pairs[1].port==5001);
    assert(config_pair(&c,"3@192.168.1.20:5000") && !strcmp(c.pairs[2].ip,"192.168.1.20"));
    assert(!config_pair(&c,"4@192.168.1:5000") && !config_pair(&c,"4@:5000") && !config_pair(&c,"4@a b:5000"));
    assert(!config_pair(&c,"4@0.0.0.0:5000") && !config_pair(&c,"2@localhost:5002"));
    const Environnement *e=environnement();
    assert(e==environnement() && e->libelle[0] && (e->nat || !e->passerelle));
    printf("OK environnement : %s\n",e->libelle);
    return 0;
}
