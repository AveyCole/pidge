#include <nds.h>
#include <fat.h>
#include <dswifi9.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <mbedtls/ssl.h>
#include <mbedtls/ctr_drbg.h>
#include <mbedtls/entropy.h>
#include <mbedtls/error.h>
#include "../handheld.h"
mbedtls_ms_time_t mbedtls_ms_time(void){return (mbedtls_ms_time_t)time(NULL)*1000;}
static mbedtls_ctr_drbg_context drbg;
static mbedtls_ssl_config config;
static mbedtls_x509_crt ca;
static mbedtls_ssl_context ssl;
static mbedtls_entropy_context entropy;
static unsigned char seed[64];
static int entropyIn(void*c,unsigned char*out,size_t len,size_t*got){
 if(len<64)return -1;memcpy(out,seed,64);*got=64;return 0;
}
static int initIdentity(){
 FILE*f=fopen("/pidge-public.key","rb");if(!f)return 0;
 int n=fread(secret,1,64,f);n+=fread(seed,1,64,f);fclose(f);if(n!=128)return 0;
 mbedtls_entropy_init(&entropy);mbedtls_ctr_drbg_init(&drbg);
 mbedtls_entropy_add_source(&entropy,entropyIn,NULL,64,MBEDTLS_ENTROPY_SOURCE_STRONG);
 if(mbedtls_ctr_drbg_seed(&drbg,mbedtls_entropy_func,&entropy,NULL,0))return 0;
 if(mbedtls_ctr_drbg_random(&drbg,seed,sizeof seed))return 0;
 f=fopen("/pidge-public.key","r+b");if(!f)return 0;
 fseek(f,64,SEEK_SET);n=fwrite(seed,1,64,f);if(fclose(f)||n!=64)return 0;
 mbedtls_x509_crt_init(&ca);mbedtls_ssl_init(&ssl);mbedtls_ssl_config_init(&config);
 if(mbedtls_x509_crt_parse(&ca,(const unsigned char*)froots,sizeof froots))return 0;
 if(mbedtls_ssl_config_defaults(&config,MBEDTLS_SSL_IS_CLIENT,MBEDTLS_SSL_TRANSPORT_STREAM,MBEDTLS_SSL_PRESET_DEFAULT))return 0;
 mbedtls_ssl_conf_authmode(&config,MBEDTLS_SSL_VERIFY_REQUIRED);mbedtls_ssl_conf_ca_chain(&config,&ca,NULL);
 mbedtls_ssl_conf_rng(&config,mbedtls_ctr_drbg_random,&drbg);
 return !mbedtls_ssl_setup(&ssl,&config)&&!mbedtls_ssl_set_hostname(&ssl,HOST);
}
static int fd=-1;
static int tx(void*c,const unsigned char*s,size_t n){return send(fd,s,n,0);}
static int rx(void*c,unsigned char*s,size_t n){return recv(fd,s,n,0);}
static int request(char*body){
 int ok=0;char hdr[1800];
 int len=snprintf(hdr,sizeof hdr,"POST /pidge/console HTTP/1.1\r\nHost: %s\r\nAuthorization: Bearer %s\r\nContent-Type: application/json\r\nAccept-Encoding: identity\r\nContent-Length: %u\r\n\r\n%s",HOST,secret,(unsigned)strlen(body),body);
 if(len>=sizeof hdr)return 0;
 if(fd<0){
  struct hostent*h=gethostbyname(HOST);if(!h)return 0;
  struct sockaddr_in sa={0};sa.sin_family=AF_INET;sa.sin_port=htons(443);memcpy(&sa.sin_addr,h->h_addr_list[0],4);
  fd=socket(AF_INET,SOCK_STREAM,0);if(fd<0)return 0;
  struct timeval t={8,0};setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&t,sizeof t);setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&t,sizeof t);
  if(connect(fd,(struct sockaddr*)&sa,sizeof sa)<0)goto done;
  mbedtls_ssl_session_reset(&ssl);mbedtls_ssl_set_bio(&ssl,NULL,tx,rx,NULL);
  if(mbedtls_ssl_handshake(&ssl))goto done;
 }
 for(int off=0;off<len;){int n=mbedtls_ssl_write(&ssl,(unsigned char*)hdr+off,len-off);if(n<=0)goto done;off+=n;}
 int used=0;response[0]=0;
 while(used<sizeof(response)-1){
  int n=mbedtls_ssl_read(&ssl,(unsigned char*)response+used,sizeof(response)-1-used);if(n<=0)break;
  used+=n;response[used]=0;char*start=strstr(response,"\r\n\r\n");if(!start)continue;
  if(strncmp(response,"HTTP/1.1 200",12))goto done;
  char*cl=strstr(response,"\r\nContent-Length: ");if(!cl)cl=strstr(response,"\r\ncontent-length: ");
  if(!cl||cl>=start)goto done;
  long size=strtol(cl+18,NULL,10);start+=4;
  if(size<1||size>=sizeof response)goto done;
  if(used-(start-response)>=size){memmove(response,start,size);response[size]=0;ok=1;break;}
 }
done:if(!ok){closesocket(fd);fd=-1;}return ok;
}
static PrintConsole upper,lower;
static void draw(){
 consoleSelect(&upper);consoleClear();iprintf("\x1b[36m PIDGE  /  %.18s\x1b[39m\n\n",signup?"Sign in":title);
 if(signup)iprintf(" %s\n %.8s",*code?"Approve this code in Requests":"Type your display name",code);
 else for(int j=3;j>=0;j--){cJSON*m=note(j);if(!m)continue;iprintf("%s%.118s\n\n",yes(m,"mine")?"\x1b[36m":"\x1b[39m",str(m,"text"));}
 consoleSelect(&lower);consoleClear();iprintf(" %.61s\n\n>%.59s",status,draft+(strlen(draft)>59?strlen(draft)-59:0));
 for(int j=0;j<4;j++){iprintf("\x1b[%d;1H",6+j*3);for(int i=0;i<10;i++){char c=keys[j][i];if(shift&&c>='a')c-=32;iprintf(i==kx&&j==ky?"[%c]":" %c ",c);}}
 iprintf("\x1b[18;0H A Type   B Delete   X Space\n Y Shift  START Send  L/R Chat\n SELECT History   START+B Quit");
}
int main(){
 videoSetMode(MODE_0_2D);videoSetModeSub(MODE_0_2D);vramSetBankA(VRAM_A_MAIN_BG);vramSetBankC(VRAM_C_SUB_BG);
 consoleInit(&upper,0,BgType_Text4bpp,BgSize_T_256x256,31,0,true,true);
 consoleInit(&lower,0,BgType_Text4bpp,BgSize_T_256x256,31,0,false,true);
 iprintf("Pidge / Connecting...");
 if(!fatInitDefault()||!server_file("/pidge-host.txt")||!initIdentity()){iprintf("\nCheck pidge-host.txt and key.");goto stop;}
 if(!Wifi_InitDefault(WFC_CONNECT)){iprintf("\nWi-Fi unavailable.");goto stop;}
 int dirty=1,sendNow=0;time_t due=0;
 while(1){
  swiWaitForVBlank();scanKeys();unsigned k=keysDown();
  if((keysHeld()&(KEY_B|KEY_START))==(KEY_B|KEY_START))return 0;
  if(k&KEY_LEFT)kx=(kx+9)%10;if(k&KEY_RIGHT)kx=(kx+1)%10;if(k&KEY_UP)ky=(ky+3)%4;if(k&KEY_DOWN)ky=(ky+1)%4;
  if(k&KEY_A)input(keys[ky][kx]);if(k&KEY_B)input(8);if(k&KEY_X)input(32);if(k&KEY_Y)shift=!shift;
  if(k&KEY_TOUCH){touchPosition t;touchRead(&t);int x=(t.px-8)/24,y=(t.py-40)/24;if(t.px>=8&&t.py>=40&&x<10&&y<4){kx=x;ky=y;input(keys[y][x]);}}
  if(k&KEY_SELECT){if(offset+4<count())offset+=4;else offset=0;}
  if(k&(KEY_L|KEY_R)){changeRoom(k&KEY_L?-1:1);due=0;}
  sendNow=(k&KEY_START)&&*draft;
  if(sendNow||time(NULL)>=due){char*job=payload(sendNow);strcpy(status,"Syncing...");draw();int ok=request(job);free(job);received(ok,sendNow);due=time(NULL)+(ok?6:15);dirty=1;}
  if(dirty||k){draw();dirty=0;}
 }
stop:while(1){swiWaitForVBlank();scanKeys();if(keysDown()&KEY_START)return 0;}
}