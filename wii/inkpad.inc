#include "inkpng.inc"
static int inkPad(void){
 static unsigned char png[4400];
 int erase=0,last=0,px=0,py=0,ready=0;inkCount=0;memset(sheet,255,sizeof sheet);
 while(fbegin()){
  ftext(6,"Draw a note",-1);
  uint16_t bg=nc[0],fg=nc[3];nc[0]=65535;nc[3]=0x2107;
  nbox(32,37,256,128,0,0);
  int drawn=0;
  for(int j=0;j<128;j++)for(int i=0;i<256;i++)if(!(sheet[j][i/8]&(128>>(i&7)))){nbox(i+32,j+37,1,1,3,0);drawn=1;}
  nc[0]=bg;nc[3]=fg;
  const char *names[]={erase?"Pen":"Erase","Undo","Clear","Send"};
  for(int i=0;i<4;i++){nbox(26+i*68,172,64,28,i==3?4:2,8);bubbleText(33+i*68,178,names[i],56);}
  ftext(204,"Back",-1);
  int k=fkeys();if(k<0)return -2;if(k&FB_B)return -1;
  int x=-1,y=-1,held=0;
#ifdef GEKKO
  held=WPAD_ButtonsHeld(0)&FB_A;if(aim.ok){x=aim.x/2;y=aim.y/2;}
#else
  held=hidKeysHeld()&KEY_TOUCH;if(held){touchPosition t;hidTouchRead(&t);x=t.px;y=t.py;}
#endif
  if(!held)ready=1;
  if(!ready)continue;
  if(fx>=0&&fy>=204)return -1;
  if(fy>=172&&fy<200&&fx>=26&&fx<298){
   int n=(fx-26)/68;
   if(n==0)erase=!erase;
   if(n==1&&inkCount){inkCount--;memcpy(sheet,inkUndo[inkCount],sizeof sheet);}
   if(n==2&&drawn){inkRemember();memset(sheet,255,sizeof sheet);}
   if(n==3&&drawn){
    size_t size=0;int bytes=inkPNG(png);
    if(mbedtls_base64_encode((unsigned char*)inkFile,sizeof inkFile,&size,png,bytes))return -1;
    inkFile[size]=0;fsubmit("send",fsel);inkFile[0]=0;toolSending=fbusy;return 1;
   }
   ready=last=0;continue;
  }
  if(held&&x>=32&&x<288&&y>=37&&y<165){
   x-=32;y-=37;if(!last){inkRemember();px=x;py=y;}
   inkLine(px,py,x,y,erase);last=1;px=x;py=y;
  }else last=0;
 }
 return -2;
}
