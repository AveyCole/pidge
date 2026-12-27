/* Same discovery packets and unframed IR byte stream as TamaDesk Link.cs. */
#include <stdint.h>
#include <errno.h>
#ifdef GEKKO
#include <fcntl.h>
#include <network.h>
#define NW(f) net_##f
#define NClose net_close
#elif defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
#define NW(f) f
#define NClose closesocket
#else
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/tcp.h>
#include <fcntl.h>
#define NW(f) f
#define NClose close
#endif
#ifdef _WIN32
typedef intptr_t nfd;
#else
typedef int nfd;
#endif
typedef struct {uint32_t addr,id;uint64_t seen;int skin;} Neighbor;
static Neighbor nearby[12],other;
static nfd beacons=-1,offers=-1,wirefd=-1;
static int nfound,chosen,paired,asking,dialing,nsent;
static uint32_t myid;
static uint64_t advertise,deadline;
static unsigned char nbuf[64];
static int nready;
#ifdef GEKKO
#include "wii/wifi.inc"
#endif
#ifdef __3DS__
static void *socbuf;
#endif
static int network_init(void){
 if(nready)return 1;
#ifdef GEKKO
 return wifiPoll()==1;
#elif defined(__3DS__)
 socbuf=memalign(0x1000,0x100000);
 if(!socbuf||R_FAILED(socInit(socbuf,0x100000))){free(socbuf);socbuf=NULL;return 0;}
#elif defined(_WIN32)
 WSADATA w;if(WSAStartup(MAKEWORD(2,2),&w))return 0;
#endif
 nready=1;return 1;
}
static void dropfd(nfd *fd){if(*fd>=0)NClose(*fd);*fd=-1;}
#ifdef TAMAFRIENDS
#include "friendnet.h"
#endif
static void nstop(void){
#ifdef TAMAFRIENDS
 if(tl.live)fdrop();
#endif
 dropfd(&wirefd);dropfd(&offers);dropfd(&beacons);
 paired=asking=dialing=nfound=chosen=nsent=0;advertise=0;
}
static void network_exit(void){
 nstop();if(!nready)return;
#ifdef __3DS__
 socExit();free(socbuf);socbuf=NULL;
#elif defined(_WIN32)
 WSACleanup();
#endif
 nready=0;
}
static int nnonblock(nfd s){
#ifdef _WIN32
 u_long yes=1;return ioctlsocket(s,FIONBIO,&yes)==0;
#else
 return NW(fcntl)(s,F_SETFL,O_NONBLOCK)>=0;
#endif
}
static struct sockaddr_in naddr(uint32_t addr,int port){
 struct sockaddr_in a;memset(&a,0,sizeof a);
#ifdef GEKKO
 a.sin_len=sizeof a;
#endif
 a.sin_family=AF_INET;a.sin_port=htons(port);a.sin_addr.s_addr=addr;return a;
}
static int canio(nfd s,int writeMode){
 if(s<0)return 0;
#ifndef _WIN32
 if(s>=FD_SETSIZE)return -1;
#endif
 fd_set f,e;FD_ZERO(&f);FD_ZERO(&e);FD_SET(s,&f);FD_SET(s,&e);
 struct timeval tv={0,0};
 int r=NW(select)(s+1,writeMode?NULL:&f,writeMode?&f:NULL,&e,&tv);
 /* libogc leaves the input sets untouched on a zero-result poll. */
 if(r<=0)return r<0?-1:0;
 if(FD_ISSET(s,&e))return -1;
 return FD_ISSET(s,&f)?1:0;
}
