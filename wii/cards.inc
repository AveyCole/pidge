#include "card_art.h"
static int pageStart(int pos){return pos<3?0:(pos-3)/3*3;}
static int cardHit(int x,int y,int first,int count){
 if(y>=14&&y<40&&x>=190&&x<300)return 1;
 if(x>=20&&x<300&&y>=50&&y<94)return 2;
 if(y>=210&&y<230&&x>=143&&x<225)return 0;
 if(y>=210&&y<230&&x>=225&&x<302)return -4;
 if(y>=103&&y<201){
  if(count>3&&x>=3&&x<20)return -2;
  if(count>3&&x>=300&&x<317)return -3;
  if(x>=20&&x<300&&(x-20)%96<88){
   int n=first+(x-20)/96;if(n<count)return n+3;
  }
 }
 return -1;
}
static int moveCard(int pos,int count,int key){
 if(key&FB_UP)return pos>=3?2:pos==2?1:count?3:2;
 if(key&FB_DOWN)return pos<2?2:pos==2&&count?3:1;
 if(key&FB_LEFT)return pos<3?(count?count+2:1):pos==3?count+2:pos-1;
 if(key&FB_RIGHT)return pos<3?(count?3:2):pos==count+2?3:pos+1;
 return pos;
}
static void cardBox(int x,int y,int w,int h,int rgb,int radius){
 uint16_t old=nc[6];nc[6]=rgb;nbox(x,y,w,h,6,radius);nc[6]=old;
}
static void cardText(int cx,int y,const char *s,int limit){
 char buf[44];int n=0,w=0;
 while(*s&&n<42){
  unsigned c=(unsigned char)*s++;if(c<32||c>126)c='?';
  if(w+nadv[c-32]>limit)break;
  buf[n++]=c;w+=nadv[c-32];
 }
 buf[n]=0;bubbleText(cx-w/2,y,buf,limit);
}
static void cardFocus(int x,int y,int w,int h){
 cardBox(x,y,w,2,(themeId>=2?nc[3]:0x192b),0);cardBox(x,y+h-2,w,2,(themeId>=2?nc[3]:0x192b),0);
 cardBox(x,y,2,h,(themeId>=2?nc[3]:0x192b),0);cardBox(x+w-2,y,2,h,(themeId>=2?nc[3]:0x192b),0);
}
static void cards(cJSON *arr,int count,int pos,int hover,const char *nick,const char *notice){
 int old=classic;classic=0;
 if(themeId>=2){
  nbox(0,0,320,240,0,0);nbox(12,10,296,34,1,12);
  cardText(68,18,"Pidge",94);
  nbox(20,50,280,44,5,14);cardText(160,64,"Lobby",160);
  cardText(183,211,"Find buddy",80);cardText(264,211,"Keyboard",70);
 }else for(int y=0;y<height;y++){
  const uint16_t *src=cardArt+(y*240/height)*320;
  for(int x=0;x<width/2;x++)nfb[y*(width/2)+x]=lut[src[x*640/width]];
 }
 int first=pageStart(pos),sel=hover>=0?hover:pos;
 cardBox(190,14,110,26,themeId>=2?nc[sel==1?4:2]:sel==1?0xc73f:0xffff,13);
 char buf[64];snprintf(buf,sizeof buf,"%.8s / Profile",*nick?nick:"Wii");
 cardText(245,19,buf,98);
 if(sel==2)cardFocus(20,50,280,44);
 if(count>3){
  bubbleText(6,143,"<",14);bubbleText(303,143,">",14);
  snprintf(buf,sizeof buf,"%d / %d",first/3+1,(count+2)/3);cardText(160,20,buf,54);
 }
 if(!count)cardText(160,144,"Press 1 to find a buddy",245);
 for(int i=0;i<3&&i+first<count;i++){
  int x=20+96*i;
  cJSON *p=cJSON_GetArrayItem(arr,first+i);
  const char *name=fstr(p,"name"),*st=fstr(p,"status");
  int active=sel==first+i+3;
  if(active)cardBox(x-2,102,92,101,(themeId>=2?nc[3]:0x192b),13);
  cardBox(x,104,88,97,themeId>=2?nc[2]:0xffff,11);
  static const uint16_t colors[]={0xbf9b,0xe6ff,0xff14};
  cardBox(x+26,112,36,36,themeId>=2?nc[6+i]:colors[i],18);
  if(!cardPortrait(x+26,112,fstr(p,"portrait"))){char initial[2]={*name,0};cardText(x+44,122,initial,26);}
  cardBox(x+53,140,7,7,!strcmp(st,"online")?0x24cc:!strcmp(st,"away")?0xf560:0x94b6,3);
  int n=0,w=0;while(name[n]&&w<78){unsigned c=(unsigned char)name[n];int a=nadv[c>=32&&c<=126?c-32:31];if(w+a>78)break;w+=a;n++;}
  snprintf(buf,sizeof buf,"%.*s",n,name);cardText(x+44,name[n]?148:155,buf,78);
  if(name[n])cardText(x+44,163,name+n,78);
  cardText(x+44,180,!strcmp(st,"add")?"Add buddy":!strcmp(st,"online")?"Online":!strcmp(st,"offline")?"Offline":st,80);
 }
 if(*notice){cardBox(15,206,290,26,themeId>=2?nc[1]:0xff99,10);cardText(160,210,notice,272);}
 else if(sel==0)cardBox(147,227,65,2,(themeId>=2?nc[3]:0x192b),0);
 classic=old;
}
