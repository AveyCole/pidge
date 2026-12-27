static int classic;
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <malloc.h>
#include <unistd.h>
#ifdef GEKKO
#include <gccore.h>
#include <ogc/lwp_watchdog.h>
#include <wiiuse/wpad.h>
#include <fat.h>
#include <sdcard/wiisd_io.h>
#include <asndlib.h>
#define ROOT "sd:/apps/PidgeCommunity/"
static int flip,width,height,silent,quit;
static u32 *fb[2],lut[65536];
static struct {int ok,x,y;} aim;
static void update_aim(void){
 ir_t ir={0};WPAD_IR(0,&ir);aim.ok=ir.valid;
 if(ir.valid){aim.x=ir.x;aim.y=ir.y;}
}
static void pointer(u32 *p){
 for(int y=-7;y<=7;y++)for(int x=-4;x<=4;x++){
  int a=(aim.x/2+x)*width/640,b=(aim.y+y)*height/480;
  if(a>=0&&a<width/2&&b>=0&&b<height&&4*x*x+y*y<56)p[b*width/2+a]=lut[4*x*x+y*y>24?0x2124:0xffff];
 }
}
static void display(u32 *p){for(int i=0;i<width*height/2;i++)p[i]=lut[classic?0x0410:0x861d];}
static inline u32 yuv(int r,int g,int b){
 int y=16+((66*r+129*g+25*b+128)>>8);
 int cb=128+((-38*r-74*g+112*b+128)>>8),cr=128+((112*r-94*g-18*b+128)>>8);
 return (y<<24)|(cb<<16)|(y<<8)|cr;
}
#else
#include <3ds.h>
#include "upper.h"
#define BASE "sdmc:/3ds/PidgeCommunity/"
static u16 *lower;
static int utcMinutes;
/* osGetTime is local wall time in ms since 1900. Certificate dates use UTC. */
time_t __wrap_time(time_t *out){
 int64_t seconds=(int64_t)(osGetTime()/1000ULL)-2208988800LL-(int64_t)utcMinutes*60;
 time_t t=(time_t)seconds;if(out)*out=t;return t;
}
static void zoneLoad(void){
 FILE *fp=fopen(BASE "timezone.cfg","r");int n;
 if(fp){if(fscanf(fp,"%d",&n)==1&&n>=-720&&n<=840&&n%15==0)utcMinutes=n;fclose(fp);}
}
static int muted,pcm;
static void rect(u16*p,int x,int y,int w,int h,u16 color){
 for(int i=x;i<x+w;i++)for(int j=y;j<y+h;j++)if((unsigned)i<320&&(unsigned)j<240)p[240*i+239-j]=color;
}
static void next_frame(void){lower=(u16*)gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL);rect(lower,0,0,320,240,classic?0x0410:0x861d);}
static void game_frame(void){
 u16 *top=(u16*)gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL);
 for(int y=0;y<240;y++)for(int x=0;x<400;x++)top[x*240+239-y]=art[y*400+x];
}
static void present_frame(void){gfxFlushBuffers();gfxSwapBuffers();}
#endif
#include "nearui.h"
#include "friendui.h"
int main(void){
#ifdef GEKKO
 VIDEO_Init();WPAD_Init();WPAD_SetDataFormat(0,WPAD_FMT_BTNS_ACC_IR);WPAD_SetVRes(0,640,480);
 GXRModeObj mode=*VIDEO_GetPreferredMode(NULL);width=mode.fbWidth;height=mode.xfbHeight;
 for(int i=0;i<2;i++){fb[i]=MEM_K0_TO_K1(SYS_AllocateFramebuffer(&mode));VIDEO_ClearFrameBuffer(&mode,fb[i],COLOR_BLACK);}
 VIDEO_Configure(&mode);VIDEO_SetNextFramebuffer(fb[0]);VIDEO_SetBlack(false);VIDEO_Flush();VIDEO_WaitVSync();
 if(!fatMountSimple("sd",&__io_wiisd))return 1;
 for(int i=0;i<65536;i++)lut[i]=yuv((i>>11)*255/31,((i>>5)&63)*255/63,(i&31)*255/31);
 ASND_Init();ASND_Pause(0);loadZone();friends_screen();ASND_End();WPAD_Shutdown();
#else
 gfxInit(GSP_RGB565_OES,GSP_RGB565_OES,false);mkdir("sdmc:/3ds",0777);mkdir(BASE,0777);zoneLoad();pcm=R_SUCCEEDED(ndspInit());
 friends_screen();network_exit();if(pcm)ndspExit();gfxExit();
#endif
 return 0;
}

