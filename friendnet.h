static int canio(nfd,int),nnonblock(nfd);
static struct sockaddr_in naddr(uint32_t,int);
/* Shared console client. Only this host is allowed to receive the bearer secret. */
#include <mbedtls/ssl.h>
#include <mbedtls/ctr_drbg.h>
#include <mbedtls/sha256.h>
#include <mbedtls/sha1.h>
#include <mbedtls/base64.h>
#include "cJSON.h"
#include <strings.h>
#include <time.h>
#include <unistd.h>
#include "friendroots.h"
#ifndef GEKKO
#include <netdb.h>
#endif
static char FH[128];
#ifdef GEKKO
#define FBASE ROOT
#elif defined(__3DS__)
#define FBASE BASE
#else
#define FBASE ""
#endif
static struct {
 mbedtls_ssl_context ssl;mbedtls_ssl_config conf;mbedtls_x509_crt ca;
 mbedtls_ctr_drbg_context rng;
 int fd,init,live,tx,got,need;
 volatile int stop;
 char secret[65],mine[13],op[12],to[13],body[512],err[48];
 unsigned char seed[32],out[144],in[144];
 char response[196608];
 cJSON *result;
} tl={.fd=-1};
static int ferror_msg(const char *s){snprintf(tl.err,sizeof tl.err,"%s",s);return 0;}
static int fent(void *p,unsigned char *out,size_t n){
 if(n>32)return -1;
 memcpy(out,p,n);return 0;
}
static int fprofile(void){
 if(tl.init)return 1;
 FILE *cfg=fopen(FBASE "host.txt","r");if(!cfg)return ferror_msg("Missing host.txt");
 char*line=fgets(FH,sizeof FH,cfg);fclose(cfg);if(!line)return ferror_msg("Empty host.txt");
 FH[strcspn(FH,"\r\n")]=0;
 if(!strchr(FH,'.')||strlen(FH)>120||strspn(FH,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-")!=strlen(FH))return ferror_msg("Invalid host.txt");
 unsigned char raw[64],hash[32];FILE *file=fopen(FBASE "friends.dat","rb");
 if(!file){
#ifdef __3DS__
  if(R_FAILED(psInit()))return ferror_msg("PS service unavailable");
  Result rc=PS_GenerateRandomBytes(raw,64);psExit();
  if(R_FAILED(rc))return ferror_msg("Random service failed");
  file=fopen(FBASE "friends.dat","wb");if(!file)return ferror_msg("Check SD write access");
  size_t wrote=fwrite(raw,1,64,file);int bad=fclose(file);
  if(wrote!=64||bad)return ferror_msg("Could not save profile");
#else
  return ferror_msg("Link in Pidge profile");
#endif
 }else{
  size_t count=fread(raw,1,64,file);fclose(file);
  if(count!=64)return ferror_msg("Invalid friends.dat");
 }
 for(int i=0;i<32;i++)sprintf(tl.secret+i*2,"%02x",raw[i]);
 mbedtls_sha256((unsigned char*)tl.secret,64,hash,0);
 uint64_t uid=0;for(int i=0;i<7;i++)uid=uid*256+hash[i];
 snprintf(tl.mine,sizeof tl.mine,"%012llu",(unsigned long long)(uid%1000000000000ULL));
 memcpy(tl.seed,raw+32,32);
 mbedtls_ctr_drbg_init(&tl.rng);
 mbedtls_ctr_drbg_set_entropy_len(&tl.rng,32);
 mbedtls_ctr_drbg_set_nonce_len(&tl.rng,0);
 uint64_t now=NTIME;
 if(mbedtls_ctr_drbg_seed(&tl.rng,fent,tl.seed,(unsigned char*)&now,sizeof now))return ferror_msg("Seed failed");
 if(mbedtls_ctr_drbg_random(&tl.rng,raw+32,32))return 0;
 file=fopen(FBASE "friends.tmp","wb");if(!file)return ferror_msg("Check SD write access");
 size_t n=fwrite(raw,1,64,file);int bad=fclose(file);
 if(n!=64||bad)return ferror_msg("SD write failed");
 /* Preserve the identity in the first half even during a power loss. */
 file=fopen(FBASE "friends.dat","r+b");if(!file)return 0;
 bad=fseek(file,32,SEEK_SET)||fwrite(raw+32,1,32,file)!=32;bad|=fclose(file);
 if(bad)return ferror_msg("SD write failed");
 remove(FBASE "friends.tmp");
 mbedtls_x509_crt_init(&tl.ca);
 if(mbedtls_x509_crt_parse(&tl.ca,(const unsigned char*)froots,sizeof froots))return ferror_msg("CA load failed");
 mbedtls_ssl_config_init(&tl.conf);
 if(mbedtls_ssl_config_defaults(&tl.conf,MBEDTLS_SSL_IS_CLIENT,MBEDTLS_SSL_TRANSPORT_STREAM,MBEDTLS_SSL_PRESET_DEFAULT))return 0;
 mbedtls_ssl_conf_ca_chain(&tl.conf,&tl.ca,NULL);
 mbedtls_ssl_conf_authmode(&tl.conf,MBEDTLS_SSL_VERIFY_REQUIRED);
 mbedtls_ssl_conf_rng(&tl.conf,mbedtls_ctr_drbg_random,&tl.rng);
 return tl.init=1;
}
static void fdrop(void){
 if(tl.fd>=0)NClose(tl.fd);
 tl.fd=-1;tl.live=tl.got=tl.need=tl.tx=0;
 mbedtls_ssl_free(&tl.ssl);
}
#ifdef GEKKO
static int wii_io_result(int r,int writing){
 if(r>=0)return r;
 if(r==-EAGAIN||r==-EWOULDBLOCK||r==-EINTR)
  return writing?MBEDTLS_ERR_SSL_WANT_WRITE:MBEDTLS_ERR_SSL_WANT_READ;
 snprintf(tl.err,sizeof tl.err,"TLS %s socket %d",writing?"send":"recv",r);
 return -1;
}
#endif
static int fw(void *ctx,const unsigned char *p,size_t n){
 int c=canio(tl.fd,1);if(!c)return MBEDTLS_ERR_SSL_WANT_WRITE;
#ifdef GEKKO
 if(c<0){ferror_msg("TLS send poll failed");return -1;}
 return wii_io_result(NW(send)(tl.fd,(void*)p,n>2048?2048:n,0),1);
#else
 return c<0?-1:NW(send)(tl.fd,(void*)p,n,0);
#endif
}
static int fr(void *ctx,unsigned char *p,size_t n){
 int c=canio(tl.fd,0);if(!c)return MBEDTLS_ERR_SSL_WANT_READ;
#ifdef GEKKO
 if(c<0){ferror_msg("TLS recv poll failed");return -1;}
 return wii_io_result(NW(recv)(tl.fd,(void*)p,n>2048?2048:n,0),0);
#else
 return c<0?-1:NW(recv)(tl.fd,(void*)p,n,0);
#endif
}
static uint64_t fend;
static int fretry(int r){
 if(r!=MBEDTLS_ERR_SSL_WANT_READ&&r!=MBEDTLS_ERR_SSL_WANT_WRITE)return 0;
 if(NTIME>=fend||tl.stop)return 0;
 usleep(3000);return 1;
}
#ifdef GEKKO
static int wiiZone;
time_t wiitama_tls_time(time_t *out){
 time_t t=time(NULL);
 if(t!=(time_t)-1)t-=wiiZone*60;
 if(out)*out=t;
 return t;
}
static void loadZone(void){
 FILE *fp=fopen(FBASE "timezone.cfg","r");
 int m;
 if(fp){if(fscanf(fp,"%d",&m)==1&&m>=-720&&m<=840&&m%15==0)wiiZone=m;fclose(fp);}
}
#endif
static int fopen_tls(void){
 fdrop();mbedtls_ssl_init(&tl.ssl);
 if(mbedtls_ssl_setup(&tl.ssl,&tl.conf)||mbedtls_ssl_set_hostname(&tl.ssl,FH))return 0;
 struct hostent *h=NW(gethostbyname)(FH);
 if(!h||h->h_length!=4||!h->h_addr_list[0])return ferror_msg("DNS unavailable");
 uint32_t ip;memcpy(&ip,h->h_addr_list[0],4);
 struct sockaddr_in addr=naddr(ip,443);
 tl.fd=NW(socket)(AF_INET,SOCK_STREAM,0);
 if(tl.fd<0||!nnonblock(tl.fd))return ferror_msg("Socket unavailable");
 int rc=NW(connect)(tl.fd,(struct sockaddr*)&addr,sizeof addr);
 fend=NTIME+14000;
 if(rc<0)for(;;){
  int ready=canio(tl.fd,1);
  if(ready>0)break;
  if(ready<0){snprintf(tl.err,sizeof tl.err,"TLS connect poll %d",rc);return 0;}
  if(!fretry(MBEDTLS_ERR_SSL_WANT_WRITE))return ferror_msg("TLS connect timed out");
 }
 mbedtls_ssl_set_bio(&tl.ssl,NULL,fw,fr,NULL);
 do{rc=mbedtls_ssl_handshake(&tl.ssl);}while(fretry(rc));
 uint32_t flags=mbedtls_ssl_get_verify_result(&tl.ssl);
 if(rc||flags){
  if(tl.err[0])return 0;
  if(flags!=UINT32_MAX){
   if(flags&MBEDTLS_X509_BADCERT_FUTURE)return ferror_msg("TLS date early - check UTC");
   if(flags&MBEDTLS_X509_BADCERT_EXPIRED)return ferror_msg("TLS expired - check UTC");
   if(flags&MBEDTLS_X509_BADCERT_CN_MISMATCH)return ferror_msg("TLS host mismatch");
   if(flags&MBEDTLS_X509_BADCERT_NOT_TRUSTED)return ferror_msg("TLS issuer not trusted");
  }
  if(rc==MBEDTLS_ERR_SSL_WANT_READ||rc==MBEDTLS_ERR_SSL_WANT_WRITE)return ferror_msg("TLS connection timed out");
  snprintf(tl.err,sizeof tl.err,"TLS %04X / %08X",(unsigned)-rc,(unsigned)flags);
  return 0;
 }
 return 1;
}
static int fwrite_tls(const char *s){
 int left=strlen(s);
 while(left){int n=mbedtls_ssl_write(&tl.ssl,(const unsigned char*)s,left);
  if(fretry(n))continue;
  if(n<=0)return 0;
  left-=n;s+=n;}
 return 1;
}
static int fread_tls(void *p,int len){
 int n;do{n=mbedtls_ssl_read(&tl.ssl,p,len);}while(fretry(n));return n;
}
static int fheader(char *head,const char *name,char *value,int cap){
 char *p=head;while((p=strstr(p,"\r\n"))){p+=2;
  if(strncasecmp(p,name,strlen(name))||p[strlen(name)]!=':')continue;
  p+=strlen(name)+1;while(*p==' ')p++;
  int n=strcspn(p,"\r\n");if(n>=cap)return 0;memcpy(value,p,n);value[n]=0;return 1;
 }return 0;
}
#ifdef GEKKO
static unsigned char photoFrame[640*480*2] __attribute__((aligned(32)));
static char photoRequest[33];
#endif
static int frequest(int ws){
 char hdr[1800],key[84],accept[64],v[96];unsigned char randbuf[16],sha[20];size_t n;
 if(tl.fd<0&&!fopen_tls())return 0;
 fend=NTIME+12000;
 if(ws){
  if(mbedtls_ctr_drbg_random(&tl.rng,randbuf,16))return 0;
  mbedtls_base64_encode((unsigned char*)key,sizeof key,&n,randbuf,16);
  snprintf(hdr,sizeof hdr,"GET /ir HTTP/1.1\r\nHost: %s\r\nAuthorization: Bearer %s\r\nConnection: Upgrade\r\nUpgrade: websocket\r\nSec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\n\r\n",FH,tl.secret,key);
  strcat(key,"258EAFA5-E914-47DA-95CA-C5AB0DC85B11");
  mbedtls_sha1((unsigned char*)key,strlen(key),sha);
  mbedtls_base64_encode((unsigned char*)accept,sizeof accept,&n,sha,20);
 }
#ifdef GEKKO
 else if(!strcmp(tl.op,"view")){
  fend=NTIME+25000;
  snprintf(hdr,sizeof hdr,"GET /pidge/wii-photo/%s HTTP/1.1\r\nHost: %s\r\nAuthorization: Bearer %s\r\nAccept-Encoding: identity\r\n\r\n",photoRequest,FH,tl.secret);
 }
#endif
 else snprintf(hdr,sizeof hdr,"POST %s HTTP/1.1\r\nHost: %s\r\nAuthorization: Bearer %s\r\nContent-Type: application/json\r\nContent-Length: %u\r\n\r\n%s","/pidge/console",FH,tl.secret,(unsigned)strlen(tl.body),tl.body);
 if(!fwrite_tls(hdr))return 0;
 int used=0;
 while(used<sizeof hdr-1){
  if(fread_tls(hdr+used,1)!=1)return 0;
  used++;if(used>=4&&!memcmp(hdr+used-4,"\r\n\r\n",4))break;
 }
 hdr[used]=0;
 if(ws){
  if(strncmp(hdr,"HTTP/1.1 101 ",13)||!fheader(hdr,"Sec-WebSocket-Accept",v,sizeof v)||strcmp(v,accept))return ferror_msg("Link declined");
  unsigned char ready[7];fend=NTIME+30000;
  for(int i=0;i<7;i++)if(fread_tls(ready+i,1)!=1)return 0;
  if(memcmp(ready,"\x81\x05ready",7))return ferror_msg("Friend not ready");
  tl.live=1;return 1;
 }
 if(strncmp(hdr,"HTTP/1.1 200 ",13)||!fheader(hdr,"Content-Length",v,sizeof v))return ferror_msg("Server unavailable");
 long length=strtol(v,NULL,10);
#ifdef GEKKO
 if(!strcmp(tl.op,"view")){
  if(length!=sizeof photoFrame)return 0;
  for(used=0;used<length;){int r=fread_tls(photoFrame+used,length-used);if(r<=0)return 0;used+=r;}
  return 1;
 }
#endif
 if(length<=0||length>=sizeof tl.response)return 0;
 for(used=0;used<length;){int r=fread_tls(tl.response+used,length-used);if(r<=0)return 0;used+=r;}
 tl.response[length]=0;tl.result=cJSON_Parse(tl.response);
 return tl.result!=NULL;
}
static void fwork(void){
 tl.err[0]=0;
 if(!frequest(0)){fdrop();if(!tl.err[0])ferror_msg("Offline - retrying");return;}
 if(cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(tl.result,"ready"))&&tl.to[0]){
  if(!frequest(1)){fdrop();if(!tl.err[0])ferror_msg("Link expired");}
 }
}
