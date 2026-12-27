#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/rng.h>
#include <psp2/display.h>
#include <psp2/ctrl.h>
#include <psp2/io/stat.h>
#include <psp2/sysmodule.h>
#include <psp2/net/net.h>
#include <psp2/net/http.h>
#include <psp2/libssl.h>
#include "../nearfont.h"
#include "../handheld.h"
#include "brand.h"
#define KEYFILE "ux0:data/PidgeCommunity/device"
static int identity(){
 sceIoMkdir("ux0:data/PidgeCommunity",0777);
 FILE*f=fopen(KEYFILE,"rb");
 if(f){int n=fread(secret,1,64,f);fclose(f);return n==64;}
 unsigned char rnd[32];if(sceKernelGetRandomNumber(rnd,32)<0)return 0;
 for(int i=0;i<32;i++)sprintf(secret+i*2,"%02x",rnd[i]);
 f=fopen(KEYFILE,"wb");if(!f)return 0;
 int ok=fwrite(secret,1,64,f)==64;return fclose(f)==0&&ok;
}
static int request(char*s){
 int t=sceHttpCreateTemplate("Pidge/1",SCE_HTTP_VERSION_1_1,0);
 if(t<0)return 0;
 int c=-1,r=-1,n=0,q,ok=0,st=0;char auth[76];
 sceHttpSetAutoRedirect(t,0);
 sceHttpSetConnectTimeOut(t,6000000);sceHttpSetRecvTimeOut(t,9000000);
 c=sceHttpCreateConnectionWithURL(t,URL,0);if(c<0)goto end;
 r=sceHttpCreateRequestWithURL(c,SCE_HTTP_METHOD_POST,URL,strlen(s));if(r<0)goto end;
 snprintf(auth,sizeof auth,"Bearer %s",secret);
 sceHttpAddRequestHeader(r,"Authorization",auth,SCE_HTTP_HEADER_OVERWRITE);
 sceHttpAddRequestHeader(r,"Content-Type","application/json",SCE_HTTP_HEADER_OVERWRITE);
 if(sceHttpSendRequest(r,s,strlen(s))<0||sceHttpGetStatusCode(r,&st)<0||st!=200)goto end;
 while(n<sizeof(response)-1&&(q=sceHttpReadData(r,response+n,sizeof(response)-1-n))>0)n+=q;
 response[n]=0;ok=n>0&&n<sizeof(response)-1&&q==0;
 end:if(r>=0)sceHttpDeleteRequest(r);if(c>=0)sceHttpDeleteConnection(c);sceHttpDeleteTemplate(t);return ok;
}
static int busy,success;static char*job;
static int worker(SceSize sz,void*args){success=request(job);free(job);return 0;}
static unsigned *fb;
static void box(int x,int y,int w,int h,unsigned col){
 for(int j=0;j<h;j++)for(int i=0;i<w;i++)if((unsigned)(x+i)<960&&(unsigned)(y+j)<544)fb[(y+j)*960+x+i]=col;
}
static void text(int x,int y,const char*s,int scale,int end,unsigned col){
 while(*s){int c=(unsigned char)*s++-32;if(c<0||c>=95)c=31;if(x+nadv[c]*scale>=end)return;
 for(int j=0;j<17;j++)for(int i=0;i<16;i++)if(nfont[c][j]&(1<<i))box(x+i*scale,y+j*scale,scale,scale,col);x+=nadv[c]*scale;}
}
#define WHITE 0xfffaf6ff
#define MINT 0xffd6eab5
#define PLUM 0xff754461
#define BG 0xff331e21
static void paint(){
 box(0,0,960,544,BG);box(0,0,960,72,0xff48303b);
 for(int j=0;j<64;j++)memcpy(fb+(4+j)*960+16,brand+j*64,256);
 text(94,17,"Pidge",2,236,WHITE);text(248,17,signup?"Sign in":title,2,575,MINT);text(578,26,status,1,950,WHITE);
 if(signup){text(30,126,*code?"Approve this code in Requests":"Type your display name and press START",2,932,WHITE);text(32,172,code,2,900,MINT);}
 else for(int i=0;i<5;i++){cJSON*m=note(i);if(!m)break;int x=yes(m,"mine")?104:24,y=242-i*40;box(x,y,832,37,yes(m,"mine")?PLUM:0xff533d39);
 text(x+12,y+10,str(m,"text"),1,x+819,WHITE);}
 box(20,289,920,44,WHITE);text(34,294,*draft?draft+((strlen(draft)>44)?strlen(draft)-44:0):"Type here",2,928,BG);
 for(int j=0;j<4;j++)for(int i=0;i<10;i++){
 int x=20+60*i,y=342+49*j,on=i==kx&&j==ky;box(x,y,55,44,on?MINT:PLUM);
 char s[2]={keys[j][i],0};if(shift&&s[0]>='a')s[0]-=32;text(x+18,y+5,s,2,x+54,on?BG:WHITE);}
 const char*hint[]={"Cross   Type       Square   Space","Circle   Delete     Triangle   Shift","L / R    Switch chat","Select   Older messages","Start    Send"};
 for(int i=0;i<5;i++)text(646,355+i*36,hint[i],1,955,i==4?MINT:WHITE);
}
int main(){
 sceSysmoduleLoadModule(SCE_SYSMODULE_NET);sceSysmoduleLoadModule(SCE_SYSMODULE_HTTP);sceSysmoduleLoadModule(SCE_SYSMODULE_SSL);sceSysmoduleLoadModule(SCE_SYSMODULE_HTTPS);
 SceNetInitParam p={malloc(1024*1024),1024*1024,0};
 int ready=server_file("ux0:data/PidgeCommunity/host.txt")&&identity()&&sceNetInit(&p)>=0&&sceSslInit(1024*1024)>=0&&sceHttpInit(1024*1024)>=0;
 if(!ready)strcpy(status,"Check host.txt, storage and Wi-Fi.");
 int id=sceKernelAllocMemBlock("Pidge",SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW,0x400000,NULL);void*ptr=NULL;
 if(id<0||sceKernelGetMemBlockBase(id,&ptr)<0)return 1;
 unsigned last=0;int frame=0,due=0,sending=0,flip=0;SceCtrlData pad;
 while(1){
 sceCtrlPeekBufferPositive(0,&pad,1);unsigned k=pad.buttons&~last;last=pad.buttons;
 if(k&SCE_CTRL_LEFT)kx=(kx+9)%10;if(k&SCE_CTRL_RIGHT)kx=(kx+1)%10;
 if(k&SCE_CTRL_UP)ky=(ky+3)%4;if(k&SCE_CTRL_DOWN)ky=(ky+1)%4;
 if(k&SCE_CTRL_CROSS)input(keys[ky][kx]);if(k&SCE_CTRL_SQUARE)input(32);
 if(k&SCE_CTRL_CIRCLE)input(8);if(k&SCE_CTRL_TRIANGLE)shift=!shift;
 if(k&SCE_CTRL_SELECT){if(offset+5<count())offset+=5;else offset=0;}
 if(busy&&sceKernelWaitThreadEnd(busy,NULL,&(unsigned){1})==0){sceKernelDeleteThread(busy);busy=0;received(success,sending);sending=0;due=frame+210;}
 if(!busy&&(k&(SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER))){changeRoom(k&SCE_CTRL_LTRIGGER?-1:1);due=0;}
 if(ready&&!busy&&(due<=frame||((k&SCE_CTRL_START)&&*draft))){
 sending=(k&SCE_CTRL_START)&&*draft;job=payload(sending);
 busy=sceKernelCreateThread("PidgeSync",worker,0x10000100,128*1024,0,0,NULL);
 if(busy<=0||sceKernelStartThread(busy,0,NULL)<0){free(job);busy=0;due=frame+240;strcpy(status,"Worker failed");}}
 fb=(unsigned*)ptr+(flip^=1)*960*544;paint();
 SceDisplayFrameBuf buf={sizeof(buf),fb,960,SCE_DISPLAY_PIXELFORMAT_A8B8G8R8,960,544};
 sceDisplaySetFrameBuf(&buf,SCE_DISPLAY_SETBUF_NEXTFRAME);sceDisplayWaitVblankStart();frame++;
 }}
