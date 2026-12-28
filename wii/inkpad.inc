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
static int wireView(void){
 static const char *art[]={"............dddd......","...........dssssdd....","..........dsssgggsd...","..........dsssodod....","..........dsssoosswwbb","..........dssssssdbb..",".........dtttttttd....","........dggttppptd....",".......dllllgtttggd...","......dlgggllgggggd...",".....dglddggglggggd...","....dgldggddgglggd....","...dgldggdggggggsd....","..dssggddggggsssd.....","ddssssssssssdddsd.....","dddddddddssddd........",".........b...b........","........bbb.bbb......."};
 cJSON *roster=cJSON_GetObjectItemCaseSensitive(fdata,"friends"),*p;int total=0,page=0;
 cJSON_ArrayForEach(p,roster)if(!strcmp(fstr(p,"status"),"friends")||!strcmp(fstr(p,"status"),"online")||!strcmp(fstr(p,"status"),"away")||!strcmp(fstr(p,"status"),"offline"))total++;
 while(fbegin()){
  char head[50];snprintf(head,sizeof head,"The Roost    %d / %d",page+1,total?(total+5)/6:1);ftext(9,head,1);
  uint16_t prev=nc[3];nc[3]=0xb699;nbox(10,37,300,161,3,0);
  nc[3]=0xd6fa;nbox(10,111,300,87,3,0);
  nc[3]=0xffff;nbox(74,49,48,4,3,0);nbox(88,45,24,4,3,0);nbox(191,118,38,5,3,0);
  nc[3]=0x5a8d;
  for(int x=10;x<310;x+=20){int y=191-x%6;nbox(x,y,20,198-y,3,0);nbox(x+4,y-3,5,3,3,0);}
  for(int x=14;x<=302;x+=288){nbox(x,47,4,151,3,0);nbox(x-4,61,12,4,3,0);nbox(x-4,134,12,4,3,0);}
  nc[3]=0x21aa;
  for(int x=10;x<310;x++){int sag=(x-10)*(310-x)/2800;nbox(x,61+sag,1,1,3,0);nbox(x,134+sag,1,1,3,0);}
  int n=0;
  cJSON_ArrayForEach(p,roster){
   const char *status=fstr(p,"status");if(!strcmp(status,"add")||!strcmp(status,"room"))continue;
   int i=n++-6*page;if(i<0||i>=6)continue;
   int x=19+i%3*94,y=(i%3==1?69:65)+i/3*73,off=!strcmp(status,"offline"),away=!strcmp(status,"away");
   uint16_t pal[]={0x3189,0x52f1,0x9537,0xc69b,0x2410,0x8b52,0xffff,0xed44,0xd36a};
   int hop=!off&&!away&&((NTIME/420+i)%7==0)?3:0;
   for(int j=0;j<18;j++)for(int a=0;a<22;a++){
    const char *keys="dsgltpwob",*at=strchr(keys,art[j][a]);if(!at||(off&&j>=16))continue;
    int col=at-keys;if((off||away)&&col==7)col=j==3?0:1;
    nc[3]=off&&col>1?0x94b2:pal[col];nbox(x+25+(i%2?21-a:a)*2,y-36+j*2-hop+(off?4:away&&j<6?2:0),2,2,3,0);
   }
   nc[3]=0x21aa;bubbleText(x+5,y+2,fstr(p,"name"),86);bubbleText(x+5,y+18,status,86);
  }
  nc[3]=prev;
  if(!total)ftext(96,"Add buddies to see them here",-1);
  ftext(202,total>6?"<     Back     >":"Back",5);
  int k=fkeys();if(k<0)return -2;
  if(fy>=200)k=total>6&&fx<108?FB_LEFT:total>6&&fx>212?FB_RIGHT:FB_B;
  if(k&FB_B)return -1;
  if((k&FB_RIGHT)&&page*6+6<total)page++;
  if((k&FB_LEFT)&&page)page--;
 }
 return -2;
}
