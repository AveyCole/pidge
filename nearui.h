#include "nearfont.h"

static uint16_t nc[]={0xffff,0xa71f,0xd77f,0x11cb,0x976c,0xefff,0xfe5b,0xfeb6,0xff73,0xaf7a,0xbf1f,0xde5f};
#ifdef GEKKO
static u32 *nfb;
#define NTIME ticks_to_millisecs(gettime())
#define NSKIN 0
#else
#define NTIME osGetTime()
#define NSKIN (face>=0&&face<39?face:1)
#endif
#define TAMAFRIENDS
#include "nearby.h"
static int themeId;
static void skin(int value){
 static const uint16_t palette[5][12]={{0xffff,0xa71f,0xd77f,0x11cb,0x976c,0xefff,0xfe5b,0xfeb6,0xff73,0xaf7a,0xbf1f,0xde5f},{0xd699,0xbdf7,0xffff,0x0000,0x957f,0xffff,0xfe5b,0xfeb6,0xff73,0xaf7a,0xbf1f,0xde5f},{0xff7e,0xeedd,0xfffe,0x3928,0xd5bb,0xfffe,0xff1b,0xfef9,0xff77,0xe77c,0xdf5f,0xeefe},{0xef9c,0xdf39,0xfffe,0x21e6,0xa6b5,0xfffe,0xf6db,0xf719,0xf757,0xdf7a,0xdf3e,0xdedd},{0x10c3,0x2166,0x29a8,0xffbb,0x5a22,0x1904,0x4967,0x4984,0x41c3,0x2207,0x21ca,0x3948}};
 themeId=value>=0&&value<5?value:2;
 classic=themeId==1;memcpy(nc,palette[themeId],sizeof nc);
}
static void nbox(int x,int y,int w,int h,int color,int radius){
 int bevel=classic&&radius&&h>10&&w>10;
 if(classic)radius=0;else if(themeId>=3&&radius>3)radius=themeId==3?1:3;
 for(int j=0;j<h;j++){
  int edge=j<h-1-j?j:h-1-j,pad=0;
  while(pad<radius&&edge<radius&&(radius-pad)*(radius-pad)+(radius-edge)*(radius-edge)>radius*radius)pad++;
  if(w<=2*pad)continue;
  uint16_t rgb=nc[color];
  if(bevel&&(j==0||j==h-1))rgb=j?0x528a:0xffff;
  if(themeId==0&&radius&&h<42&&j<h/2&&color<6&&color!=3)rgb=((rgb&0xf7de)>>1)+0x7bef;
#ifdef GEKKO
  int ay=(y+j)*height/240,by=(y+j+1)*height/240;
  for(int r=ay;r<by;r++)for(int col=x+pad;col<x+w-pad;col++)nfb[r*(width/2)+col*width/640]=lut[rgb];
#else
  rect(lower,x+pad,y+j,w-2*pad,1,rgb);
#endif
 }
}
static void nlabel(int y,const char *s,int bg){
 int w=0;
 for(const char*p=s;*p;p++)w+=nadv[*p-32];
 int x=160-w/2;
 if(bg>=0)nbox(32,y,256,26,bg,10);
 for(;*s;s++){
  int c=*s-32;
  for(int j=0;j<17;j++)for(int i=0;i<16;i++)if((nfont[c][j]>>i)&1&&x+i>=0&&x+i<320)nbox(x+i,y+j+4,1,1,3,0);
  x+=nadv[c];
 }
}

