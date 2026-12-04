#include "transport.h"
#include <string.h>
void udp_envoyer(Transport *t,int id,const char *s) {
    sendto(t->fd,s,strlen(s),0,(struct sockaddr *)&t->adresses[id-1],sizeof(struct sockaddr_in));
}
void udp_tick(Transport *t,Reception cb,void *ctx) {
    /* Limite par iteration pour ne pas affamer X11. */
    for(int k=0;k<128;k++) {
        char buf[MESSAGE_MAX+1]; struct sockaddr_in a; socklen_t len=sizeof a;
        ssize_t n=recvfrom(t->fd,buf,MESSAGE_MAX,0,(struct sockaddr *)&a,&len);
        if(n<0) break;
        if(n<2 || n>=MESSAGE_MAX || buf[n-1]!='\n' || memchr(buf,'\0',(size_t)n) || memchr(buf,'\n',(size_t)n-1)) continue;
        buf[n-1]=0; cb(ctx,buf,a.sin_addr.s_addr,ntohs(a.sin_port));
    }
}
