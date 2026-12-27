/* Wii conversation view, in the same 320x240 coordinates as the pointer. */
typedef struct {char text[56];const char *image;int mine,width,first,color;char author[20];} BubbleLine;
static int bubbleText(int x,int y,const char *s,int limit){
 int start=x;
 for(;*s;s++){
  unsigned c=(unsigned char)*s;if(c>=128&&c<208){if(x+17>start+limit)break;smDraw(x,y,c-128,16);x+=17;continue;}if(c<32||c>126)c='?';c-=32;
  if(x+nadv[c]>start+limit)break;
  for(int j=0;j<17;j++)for(int i=0;i<16;i++)
   if((nfont[c][j]>>i)&1)nbox(x+i,y+j,1,1,3,0);
  x+=nadv[c];
 }
 return x-start;
}
#include "chatfont.h"
static int chatSize=1;
static int chatHeight(void){static const int h[]={15,17,21,25,29};return h[chatSize];}
static int chatWidth(int index){if(index>=96)return chatHeight()+1;return chatAdv[chatSize][index];}
static void messageText(int x,int y,const char *s){
 for(;*s;s++){
  int c=(unsigned char)*s-32;if(c>=96&&c<176){smDraw(x,y,c-96,chatHeight());x+=chatWidth(c);continue;}
  for(int j=0;j<chatHeight();j++)for(int i=0;i<28;i++)
   if((chatFont[chatSize][c][j]>>i)&1)nbox(x+i,y+j,1,1,3,0);
  x+=chatWidth(c);
 }
}
static int cycleColor(void){
 FILE *out=fopen(FBASE "bubble.cfg","wb");if(!out)return 0;
 int next=(bubbleColor+1)%6,ok=fputc('0'+next,out)!=EOF;
 if(fclose(out)||!ok)return 0;
 bubbleColor=next;return 1;
}
static int switchSkin(void){
 FILE *stream=fopen(FBASE "skin.cfg","wb");if(!stream)return 0;
 int next=(themeId+1)%5;int ok=fputc('0'+next,stream)!=EOF;
 if(fclose(stream)||!ok)return 0;skin(next);return 1;
}
static void loadChatSize(void){
 FILE *stream=fopen(FBASE "skin.cfg","rb");
 if(stream){skin(fgetc(stream)-'0');fclose(stream);}else skin(2);
 FILE *c=fopen(FBASE "bubble.cfg","rb");
 if(c){int i=fgetc(c)-'0';if(i>=0&&i<6)bubbleColor=i;fclose(c);}
 FILE *f=fopen(FBASE "chat-size.cfg","rb");
 if(f){int n=fgetc(f)-'0';if(n>=0&&n<5)chatSize=n;fclose(f);}
}
static int resizeChat(int delta){
 int n=chatSize+delta;
 if(n<0||n>4)return 0;
 chatSize=n;FILE *f=fopen(FBASE "chat-size.cfg","wb");
 if(f){fputc('0'+n,f);fclose(f);}
 return 1;
}
static int chatWrap(BubbleLine *out,int cap,const char *text,int mine){
 int n=0;
 while(*text&&n<cap){
  while(*text==' ')text++;
  if(!*text)break;
  BubbleLine *l=out+n;l->image=NULL;l->author[0]=0;int len=0,width=0,space=-1,atSpace=0;
  const char *start=text,*resume=NULL;
  while(*text&&len<55){
   unsigned ch=(unsigned char)*text;
   int used=1;if(ch>126)ch=smMatch(text,&used);if(ch<32)ch='?';
   if(ch==' '){space=len;atSpace=width;resume=text+1;}
   if(width+chatWidth(ch-32)>204)break;
   l->text[len++]=ch;width+=chatWidth(ch-32);text+=used;
   while(((unsigned char)*text&192)==128)text++;
  }
  if(*text&&space>0){len=space;width=atSpace;text=resume;}
  if(text==start)break;
  l->text[len]=0;l->width=width;l->mine=mine;l->first=n==0;n++;
 }
 return n;
}
static int chatBubbles(int skip,int plaza){
#ifdef GEKKO
 photoCount=0;
#endif
 static BubbleLine lines[3600];int count=0;cJSON *msg;
 cJSON_ArrayForEach(msg,cJSON_GetObjectItemCaseSensitive(fdata,"messages")){
  int start=count;
  cJSON *tint=cJSON_GetObjectItemCaseSensitive(msg,"color");
  int color=cJSON_IsNumber(tint)&&tint->valueint>=0&&tint->valueint<6?6+tint->valueint:cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(msg,"mine"))?2:1;
  const char *body=fstr(msg,"text");if(!body)body="";
  int mine=cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(msg,"mine"));
  const char *sep=strstr(body,": ");char by[20]={0};
  if(themeId>=2&&sep&&sep>body&&sep-body<=16){
   snprintf(by,sizeof by,"%.*s",(int)(sep-body),body);
   if(mine)strcpy(by,"You");
   if(themeId!=3&&sep[2])body=sep+2;
  }
  count+=chatWrap(lines+count,3600-count,body,mine);
  for(int k=start;k<count;k++)strcpy(lines[k].author,by);
  for(int k=start;k<count;k++)lines[k].color=color;
#if defined(GEKKO) || defined(__3DS__)
  const char *id=fstr(msg,"image");
  if(start<count&&id&&strlen(id)==32&&strspn(id,"0123456789abcdef")==32){
   int slot=photoSlot(id);
   if(slot>=0&&photos[slot].ok&&count<3600){
    int mine=lines[start].mine;
    lines[count++]=(BubbleLine){.image=id,.width=80,.mine=mine,.first=1,.color=color};
   }else if(slot<0&&count>start)lines[count-1].image=id;
  }
#endif
 }
#ifdef GEKKO
 const int extra=*fnotice?0:16;
#else
 const int extra=0;
#endif
 const char *tone=fstr(fdata,"wall");
 nbox(14,41,292,139+extra,!strcmp(tone,"mint")?9:!strcmp(tone,"sky")?10:!strcmp(tone,"peach")?7:!strcmp(tone,"lilac")?11:5,13);
 if(*paperKey&&!strcmp(paperKey,fstr(fdata,"paper")))drawPaper(extra);
 cJSON *flag=cJSON_GetObjectItemCaseSensitive(fdata,"typing");
 cJSON *writers=cJSON_GetObjectItemCaseSensitive(fdata,"typists");
 if(!cJSON_IsArray(writers)&&cJSON_IsArray(flag))writers=flag;
 int nw=cJSON_GetArraySize(writers);
 int writing=nw>0||cJSON_IsTrue(flag);
 // Append only to the display list. Reserve the full dot width between frames.
 if(writing){
  cJSON *person=cJSON_GetArrayItem(writers,0);
  const char *who=cJSON_IsString(person)&&*person->valuestring?person->valuestring:"Someone";
  char caption[100];
  if(nw>1)snprintf(caption,sizeof caption,"%.32s +%d typing...",who,nw-1);
  else snprintf(caption,sizeof caption,"%.32s is typing...",who);
  int start=count;
  count+=chatWrap(lines+count,3600-count,caption,0);
  for(int i=start;i<count;i++)lines[i].color=1;
  if(count>start){
   char *end=lines[count-1].text;
   int len=strlen(end);
   char *dots=len>=3&&!strcmp(end+len-3,"...")?end+len-3:NULL;
   if(dots)dots[1+(NTIME/320)%3]=0;
  }
 }
 if(!count){ftext(90,!fdata&&fbusy?"Opening chat...":plaza?"Welcome to the Lobby!":"Say hello!",-1);return 0;}
 int maxSkip=count-1,used=0,lineHeight=chatHeight();
 for(int i=0;i<count;i++){
  int h=lines[i].image&&!lines[i].text[0]?68:lineHeight+(lines[i].first?12:0);if(used+h>138+extra)break;
  used+=h;maxSkip=count-i-1;
 }
 if(skip<0)skip=0;
 if(skip>maxSkip)skip=maxSkip;
 if(maxSkip>0){
  int rail=117+extra;nbox(297,52,5,rail,0,2);
  int thumb=rail*(count-maxSkip)/count;if(thumb<12)thumb=12;
  nbox(297,52+(rail-thumb)*(maxSkip-skip)/maxSkip,5,thumb,3,2);
 }
 int last=count-skip,bottom=177+extra;
#if defined(GEKKO) || defined(__3DS__)
 wantedPhoto[0]=0;
 for(int j=last-1;j>=0&&j>=last-9;j--){
  if(lines[j].image&&photoSlot(lines[j].image)<0){memcpy(wantedPhoto,lines[j].image,33);break;}
 }
#endif
 while(last>0&&bottom>=51+lineHeight){
  int first=last-1,wide=lines[first].width;
  while(first>0&&!lines[first].first&&bottom-lineHeight*(last-first+1)-8>=43){
   first--;if(lines[first].width>wide)wide=lines[first].width;
  }
  int photo=lines[first].image&&!lines[first].text[0];
  int h=photo?64:(last-first)*lineHeight+8;
  if(bottom-h<43)break;
  int w=wide+22,mine=lines[first].mine;
  if(w<36)w=36;
  int x=mine?291-w:26,y=bottom-h;
  uint16_t originalAccent=nc[4];int col=lines[first].color;
  if(themeId==2){
   if(mine){col=4;nc[4]=0x61ef;}
   else if(*lines[first].author){
    char initial[]={lines[first].author[0],0};nbox(21,y,22,22,col,11);bubbleText(26,y+3,initial,16);x=48;
   }
  }
  if(themeId==3){x=17;nbox(20,y+3,2,h-6,mine?4:1,0);}
  else if(themeId==4){
   x=78;nbox(19,y,274,1,2,0);
   uint16_t old=nc[3];nc[3]=mine?0xfe88:0x87b9;
   bubbleText(23,y+4,lines[first].author,60);nc[3]=old;
  }else nbox(x,y,w,h,col,10);
  uint16_t originalInk=nc[3];
  if(themeId==2&&mine){nc[4]=originalAccent;nc[3]=0xffff;}
  if(themeId==0)for(int k=0;k<5;k++)nbox(mine?x+w-3:x-4+k,bottom-7+k,7-k,1,lines[first].color,0);
#if defined(GEKKO) || defined(__3DS__)
  if(photo){
   int slot=photoSlot(lines[first].image);
   drawPhoto(x+11,y+4,slot);
#ifdef GEKKO
   rememberPhoto(x+11,y+4,slot);
#endif
  }
  else
#endif
  for(int i=first;i<last;i++)messageText(x+11,y+4+lineHeight*(i-first),lines[i].text);
  nc[3]=originalInk;last=first;bottom=y-4;
 }


 return skip;
}
static void chatHeader(const char *label,int plaza,int menu){
 uint16_t saveInk=nc[3];int dx=effectEnd>(long long)NTIME&&effectKind==1?((NTIME/70)%2?4:-4):0;
 nbox(14+dx,9,292,29,1,13);
 if(themeId==3)nbox(16+dx,9,288,3,4,0);
 if(themeId==4){nbox(94,35,132,2,8,0);nc[3]=0xfe88;}
 if(effectKind>1&&effectEnd>(long long)NTIME)bubbleText(52+(int)((effectEnd-NTIME)*180/1100),15,effectKind==2?"<3":"*",24);
 nbox(20,12,29,23,0,10);bubbleText(29,15,"<",15);
 if(plaza)nlabel(11,"Pidge | Lobby",-1);
 else bubbleText(57,15,label,204);
 {
  nc[3]=saveInk;
  nbox(264,12,36,23,menu?4:0,10);
  for(int i=0;i<3;i++)nbox(272+8*i,22,4,4,3,1);
 }
}
static int chatOptions(int invite,const char *link,int pos,int confirm){
 int rows=invite?5:4;
 static const char *colors[]={"Bubble: Rose","Bubble: Peach","Bubble: Lemon","Bubble: Mint","Bubble: Sky","Bubble: Lilac"};
 nbox(40,43,240,rows*32+13,1,15);nbox(43,46,234,rows*32+7,0,13);
 for(int i=0;i<rows;i++){
  const char *s=i==0?"Messenger tools  >":i==1?colors[bubbleColor]:i==2?((const char*[]){"Theme: Glass","Theme: Classic","Theme: Plum","Theme: Fern","Theme: Nightshift"})[themeId]:i==3?"Send a nudge":i==4?(confirm?"A again: erase for all":"Clear Lobby"):
   *link=='j'?"Join V3":*link=='c'?"Cancel invitation":"Invite to V3";
  int y=52+i*32;if(i==1&&pos==1)nbox(49,y-2,222,31,3,12);
  nbox(52,y,216,27,i==1?6+bubbleColor:i==pos?4:i==rows-1?1:2,10);
  int w=0;for(const char *p=s;*p;p++)w+=nadv[*p-32];bubbleText(160-w/2,y+5,s,208);
 }
 return rows;
}
