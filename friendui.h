/* Menu thread owns the UI and game. The worker only touches the current
   request and TLS state until the menu joins it. */
#ifdef GEKKO
#define FV3 0
#define FB_MORE_LABEL "+"
#define FB_MORE WPAD_BUTTON_PLUS
#define FB_UP WPAD_BUTTON_UP
#define FB_DOWN WPAD_BUTTON_DOWN
#define FB_LEFT WPAD_BUTTON_LEFT
#define FB_RIGHT WPAD_BUTTON_RIGHT
#define FB_A WPAD_BUTTON_A
#define FB_B (WPAD_BUTTON_B|WPAD_BUTTON_MINUS)
#include "wii/usbkeys.inc"
static lwp_t fthread;
static unsigned char fstack[98304] __attribute__((aligned(32)));
#else
#define FV3 0
#define FB_MORE_LABEL "X"
#define FB_MORE KEY_X
#define FB_UP KEY_UP
#define FB_DOWN KEY_DOWN
#define FB_LEFT KEY_LEFT
#define FB_RIGHT KEY_RIGHT
#define FB_A KEY_A
#define FB_B (KEY_B|KEY_START)
static Thread fthread;
#endif
static volatile int fdone;
static int fbusy;
static cJSON *fdata;
static char fnick[17],pairedName[80]="Buddy";
static int bubbleColor=3;
#include "smile.inc"
static char fsel[13],fnotice[80],ftyped[121];
static uint64_t fnext;
static void fjob(void *p){fwork();__sync_synchronize();fdone=1;}
#ifdef GEKKO
static void *flwp(void *p){fjob(p);return NULL;}
#endif
static void fjoin(void){
 if(!fbusy)return;
#ifdef GEKKO
 LWP_JoinThread(fthread,NULL);
#else
 threadJoin(fthread,UINT64_MAX);threadFree(fthread);
#endif
 fbusy=0;
}
#include "wii/photos.inc"
#ifdef GEKKO
#include "wii/portraits.inc"
#endif
static char inkFile[5900];
static void fsubmit(const char *op,const char *to){
 if(fbusy||tl.live)return;
#ifdef __3DS__
 if(!*to)to="plaza";
#endif
 snprintf(tl.to,sizeof tl.to,"%s",to);snprintf(tl.op,sizeof tl.op,"%s",op);
 /* A physical keyboard can type JSON metacharacters. Drafts never go on sync. */
 char escaped[sizeof ftyped*8];size_t out=0;
 if(!strcmp(op,"send"))for(const char *src=ftyped;*src;src++){
  unsigned u=(unsigned char)*src;if(u>=128&&u<208){const char*t=smTokens[u-128];size_t n=strlen(t);memcpy(escaped+out,t,n);out+=n;continue;}
  if(*src=='"'||*src=='\\')escaped[out++]='\\';
  escaped[out++]=*src;
 }
 escaped[out]=0;
 /* Send the profile on sync so new contacts can see it before chatting. */
 snprintf(tl.body,sizeof tl.body,"{\"emoji\":1,\"op\":\"%s\",\"to\":\"%s\",\"name\":\"%s\",\"color\":%d,\"paper\":\"%s\",\"thumb\":\"%s\",\"typing\":%s,\"confirm\":%s,\"text\":\"%s\"}",!strcmp(op,"typing")?"sync":op,to,!strcmp(op,"rename")?fnick:"",bubbleColor,paperKey,wantedPhoto,!strcmp(op,"typing")?"true":"false",!strcmp(op,"clear")?"true":"false",escaped);
#ifdef __3DS__
 if(!strcmp(op,"profile"))
  snprintf(tl.body,sizeof tl.body,"{\"op\":\"profile\",\"to\":\"%s\",\"name\":\"%s\",\"away\":\"%.60s\",\"color\":%d}",to,fnick,ftyped,bubbleColor);
#endif
#ifdef GEKKO
 if(!*to&&!strcmp(op,"sync"))requestFaces(tl.body,sizeof tl.body);
#endif
 if(*inkFile&&!strcmp(op,"send"))snprintf(tl.body,sizeof tl.body,"{\"emoji\":1,\"op\":\"send\",\"to\":\"%s\",\"filename\":\"Drawing.png\",\"file\":\"%s\"}",to,inkFile);
 tl.result=NULL;fdone=tl.stop=0;fnext=NTIME+3500;
#ifdef GEKKO
 fbusy=LWP_CreateThread(&fthread,flwp,NULL,fstack,sizeof fstack,62)==0;
#else
 fthread=threadCreate(fjob,NULL,98304,0x32,-2,false);fbusy=fthread!=NULL;
#endif
 if(!fbusy)strcpy(fnotice,"Worker unavailable");
}
static const char *fstr(cJSON *obj,const char *key);
static int fbegin(void){
#ifdef GEKKO
 if(quit)return 0;
 flip^=1;nfb=fb[flip];display(nfb);
#else
 if(!aptMainLoop())return 0;
 next_frame();game_frame();
#endif
 if(themeId>=2)nbox(0,0,320,240,0,0);
 nbox(8,4,304,232,1,19);const char *wall=fstr(fdata,"wall");
 nbox(11,7,298,226,!wall?0:!strcmp(wall,"mint")?2:!strcmp(wall,"lilac")?5:!strcmp(wall,"peach")?1:!strcmp(wall,"sky")?4:0,17);return 1;
}
static int fx,fy;
#ifdef __3DS__
static void topChat(void);
static int dsSkip;
#endif
static int fkeys(void){
#ifdef GEKKO
 tick380();
#endif
 fx=fy=-1;
#ifdef GEKKO
 update_aim();if(aim.ok&&!viewer)pointer(nfb);
 VIDEO_SetNextFramebuffer(nfb);VIDEO_Flush();VIDEO_WaitVSync();WPAD_ScanPads();u32 k=WPAD_ButtonsDown(0);
 if(k&WPAD_BUTTON_HOME)return -1;
 if(aim.ok&&(k&FB_A)){fx=aim.x/2;fy=aim.y/2;}
#else
 topChat();present_frame();gspWaitForVBlank();hidScanInput();u32 k=hidKeysDown();
 if(k&KEY_TOUCH){touchPosition t;hidTouchRead(&t);fx=t.px;fy=t.py;k|=FB_A;}
#endif
 return k;
}
#if defined(GEKKO) || defined(__3DS__)
#include "wii/chat_sound.inc"
#endif
static void ftext(int y,const char*s,int bg){
 char line[54];int n=0,w=0;while(*s&&n<53){
  unsigned char ch=*s++;if(ch<32||ch>126)ch='?';
  w+=nadv[ch-32];if(w>244)break;line[n++]=ch;
 }line[n]=0;nlabel(y,line,bg);
}
#ifdef GEKKO
#include "wii/k380_menu.inc"
#define PIDGE_LOBBY_LABEL "Pidge | Lobby"
#define BUDDY_HINT "A Select    + K380    B Back"
#else
#define PIDGE_LOBBY_LABEL "Pidge   /   Lobby"
#define BUDDY_HINT "A   Select      B   Back"
#endif
static const char *fstr(cJSON *obj,const char *key){
 const char *v=cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(obj,key));return v?v:"";
}
static const char *toolPrompt;

static int bubbleText(int,int,const char*,int);
static int smChoose(void){
 int pos=0;
 while(fbegin()){
  for(int i=0;i<80;i++){
   int x=20+i%10*28,y=6+i/10*25;
   if(i==pos)nbox(x,y,27,25,4,6);
   smDraw(x+3,y+2,i,20);
  }
  ftext(207,"A   Insert      B   Back",-1);
  int k=fkeys();if(k<0)return -2;
  if(k&FB_B)return -1;
  if(k&FB_UP)pos=(pos+70)%80;
  if(k&FB_DOWN)pos=(pos+10)%80;
  if(k&FB_LEFT)pos=(pos+79)%80;
  if(k&FB_RIGHT)pos=(pos+1)%80;
  if(k&FB_A){
   if(fx<0)return pos;
   if(fx>=20&&fx<300&&fy>=6&&fy<206)return (fy-6)/25*10+(fx-20)/28;
   if(fy>=206)return -1;
  }
 }
 return -2;
}
#ifdef GEKKO
#define SM_KEY WPAD_BUTTON_2
#define SM_LABEL "Write     2   Smileys"
#else
#define SM_KEY KEY_X
#define SM_LABEL "Write     X   Smileys"
#endif
static int fkeyboard(int digits){
 int name=digits==2,away=digits==3;if(name||away)digits=0;
 const char *keys=digits?"1234567890":"abcdefghij""klmnopqrst""uvwxyz .!?""1234567890";
 int pos=0,last=digits?1:4;
#if defined(GEKKO) || defined(__3DS__)
 int shift=0,caps=0,changed=0;
 if(!digits)keys="abcdefghijklmnopqrstuvwxyz.,!?1234567890";
#endif
 while(fbegin()){
#if defined(GEKKO) || defined(__3DS__)
  if(!name&&!digits&&!away&&*fsel){composing(changed);changed=0;if(fbusy&&fdone&&tl.live)return 0;}
#endif
  ftext(12,toolPrompt?toolPrompt:away?"Away message   /   B to cancel":name?"Chat name   /   16 letters":digits?"Add friend   /   12 digits":SM_LABEL,1);
  int allowSmile=!toolPrompt&&!name&&!digits&&!away&&*fsel;if(allowSmile)smDraw(259,15,0,19);
  size_t len=strlen(ftyped);ftext(42,"",2);const char*tail=ftyped+len;int tw=0;while(tail>ftyped){unsigned a=(unsigned char)tail[-1];tw+=a>=128?17:nadv[(a<32||a>126?63:a)-32];if(tw>236)break;tail--;}bubbleText(42,47,tail,236);
  for(int i=0;i<last*10;i++){
   int x=24+(i%10)*27,y=74+(i/10)*25,c=keys[i]-32;if(!c)c='_' -32;
#if defined(GEKKO) || defined(__3DS__)
   if((caps^shift)&&i<26&&!digits)c-=32;
#endif
   nbox(x,y,25,23,i==pos?4:5,6);
   for(int j=0;j<17;j++)for(int t=0;t<16;t++)if((nfont[c][j]>>t)&1)nbox(x+7+t,y+j+3,1,1,3,0);
  }
#if defined(GEKKO) || defined(__3DS__)
  if(!digits){
   const char *actions[]={"Shift","Space","Caps",(name||away)?"Save":"Send"};
   for(int i=0;i<4;i++){
    int x=24+68*i,w=0;
    const char *label=actions[i];
    for(const char *p=label;*p;p++)w+=nadv[*p-32];
    int active=(i==0&&shift)||(i==2&&caps);
    nbox(x,174,65,24,pos==40+i?4:active?1:2,7);
    if(active)nbox(x+19,194,27,2,3,0);
    int left=x+(65-w)/2;
    for(;*label;label++){
     int c=*label-32;
     for(int j=0;j<17;j++)for(int t=0;t<16;t++)if((nfont[c][j]>>t)&1)nbox(left+t,177+j,1,1,3,0);
     left+=nadv[c];
    }
   }
  }else
#endif
  ftext(75+last*25,name?"Save name":digits?"Add friend":"Send message",pos/10==last?4:2);
  if(digits){char own[40];snprintf(own,sizeof own,"My code   %s",tl.mine);ftext(161,own,1);}
#if defined(GEKKO) && !defined(CHAT_TEST)
  kbPoll(0);
  ftext(205,usbReady?"B   Delete or back    USB on":kbPending?"B   Back     USB starting...":kbFailed?"B   Back    +   Retry USB":"B   Delete/back    +   USB",-1);
#else
  ftext(205,"B   Delete or back",-1);
#endif
  int k=fkeys();if(k<0)return -1;
  if(allowSmile&&((k&SM_KEY)||((k&FB_A)&&fx>=0&&fy<40))){
   int id=smChoose();if(id==-2)return -1;
   if(id>=0&&len<120){ftyped[len]=(char)(128+id);ftyped[len+1]=0;changed=1;}
   continue;
  }
#ifdef GEKKO
#ifndef CHAT_TEST
  if(k&WPAD_BUTTON_PLUS){kbPoll(1);continue;}
#endif
  int usbDone=usbEdit(ftyped,digits,name,&changed);
  if(usbDone>=0)return usbDone;
  len=strlen(ftyped);
#endif
#if defined(GEKKO) || defined(__3DS__)
  if(!digits){
   if(fx>=0){
    k=0;
    if(fx>=24&&fx<294&&fy>=74&&fy<174){pos=(fy-74)/25*10+(fx-24)/27;k=FB_A;}
    if(fx>=24&&fx<296&&fy>=174&&fy<198){pos=40+(fx-24)/68;k=FB_A;}
    if(fy>=205)k=FB_B;
   }
   if(k&FB_B){if(len)ftyped[len-1]=0;else return 0;}
   int row=pos/10,col=pos%10,count=row==4?4:10;
   if(k&FB_LEFT)pos=row*10+(col+count-1)%count;
   else if(k&FB_RIGHT)pos=row*10+(col+1)%count;
   else if(k&(FB_UP|FB_DOWN)){
    int next=(row+((k&FB_UP)?4:1))%5;
    pos=next*10+(next==4?(27*col+13)/68:row==4?(68*col+32)/27:col);
   }else if(k&FB_A){
    if(pos==40)shift=!shift;
    else if(pos==42)caps=!caps;
    else if(pos==43){if(name||away||len)return 1;}
    else if(len<(name?16:away?60:120)){
     char ch=pos==41?' ':keys[pos];
     if(ch>='a'&&ch<='z'){if(shift^caps)ch-=32;shift=0;}
     changed=1;ftyped[len]=ch;ftyped[len+1]=0;
    }
   }
   continue;
  }
#endif
  if(fx>=24&&fx<294&&fy>=74&&fy<74+25*(last+1)){pos=(fy-74)/25*10+(fx-24)/27;k=FB_A;}
  if(fy>=205)k=FB_B;
  if(k&FB_B){if(len)ftyped[len-1]=0;else return 0;}
  if(k&FB_LEFT)pos=pos/10*10+(pos+9)%10;
  if(k&FB_RIGHT)pos=pos/10*10+(pos+1)%10;
  if(k&FB_UP)pos=(pos+10*last)%(10*(last+1));
  if(k&FB_DOWN)pos=(pos+10)%(10*(last+1));
  if(k&FB_A){
   if(pos>=last*10){if(name||(digits?len==12:len>0))return 1;}
   else if(len<(name?16:digits?12:120)){ftyped[len]=keys[pos];if(name&&(!len||ftyped[len-1]==32)&&ftyped[len]>=97&&ftyped[len]<=122)ftyped[len]-=32;ftyped[len+1]=0;if(digits&&len==11)pos=10;}
  }
 }return -1;
}
static int fchat(int skip){
 static char lines[1100][48];int n=0;
 cJSON *msg;
 cJSON_ArrayForEach(msg,cJSON_GetObjectItemCaseSensitive(fdata,"messages")){
  const char *s=fstr(msg,"text");int first=1;
  while(*s&&n<1100){
   char *l=lines[n++];strcpy(l,first?(cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(msg,"mine"))?"You: ":""):"  ");first=0;
   int col=strlen(l),w=44;
   while(*s&&col<46){unsigned char ch=*s;if(ch<32||ch>126)ch='?';if((w+=nadv[ch-32])>236)break;l[col++]=ch;s++;}
   l[col]=0;
  }
 }
 if(skip>n-3)skip=n>3?n-3:0;
 for(int i=0;i<3;i++){int j=n-3-skip+i;if(j>=0)ftext(70+18*i,lines[j],-1);}
 if(!n)ftext(86,"No messages yet",-1);
 return skip;
}
#if defined(GEKKO) || defined(__3DS__)
#include "wii/chat.inc"
#include "wii/tools.inc"
#ifdef GEKKO
#include "wii/cards.inc"
#endif
#ifdef __3DS__
#include "split3ds.h"
#endif
#endif
/* Only background failures are cleared by a successful refresh. */
static void refreshNotice(char notice[80],int *missed,const char *op,const char *error,int cached){
 int background=!strcmp(op,"sync")||!strcmp(op,"typing");
 if(!background){
  *missed=0;
  if(*error&&!strcmp(op,"send"))snprintf(notice,80,"Send unconfirmed - check chat");
  else snprintf(notice,80,"%s",error);
 }else if(!*error){
  if(*missed)notice[0]=0;
  *missed=0;
 }else if(*missed||!*notice){
  if(*missed<2)(*missed)++;
  if(!cached||*missed>=2)snprintf(notice,80,"%s",error);
 }
}
static int friends_screen(void){
 int missed=0;
#ifdef GEKKO
 int want380=0,cardSaved=2;
 uint64_t usbLastEdit=0,kbRetryAt=0;
#endif
#if defined(GEKKO) || defined(__3DS__)
 int more=0,option=0,backPending=0,sendPending=0;
#endif
 int pos=0,skip=0,confirm=0,init=1,ok=0,exitcode=0;
#ifdef GEKKO
 pos=2;
#endif
 fnotice[0]=fsel[0]=ftyped[0]=0;
 fnick[0]=0;FILE *nf=fopen(FBASE "friend-name.txt","rb");
 if(nf){size_t n=fread(fnick,1,16,nf);fnick[n]=0;fclose(nf);
 fnick[strspn(fnick,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .!?")]=0;}
 while(fbegin()){
  char line[96];
  snprintf(line,sizeof line,"Pidge   /   %s",*fnick?fnick:fstr(fdata,"name"));ftext(11,line,1);
  if(init){
#ifdef GEKKO
   if(init==4){
    ftext(84,"Pidge is offline",2);
    ftext(132,"A   Connect     HOME   Exit",-1);
    int k=fkeys();if(k<0){init=5;continue;}
    if(k&FB_A){wifiNext=0;wifiAttempts=0;init=1;}
    continue;
   }
   if(init==5){
    if(!wifiPending||net_get_status()!=-EBUSY)return -1;
    ftext(98,"Finishing network setup...",2);
    int k=fkeys();if(k>0&&(k&FB_B))init=4;
    continue;
   }
   if(init==1){
    ftext(98,"Loading profile...",2);
    int k=fkeys();if(k<0){init=5;continue;}if(k&FB_B){init=4;continue;}
    loadChatSize();usbConnected=0;
    if(!fprofile()){snprintf(fnotice,sizeof fnotice,"%s",tl.err[0]?tl.err:"Check SD card");init=0;continue;}
    init=2;
   }else{
    int result=init==3?-1:wifiPoll();
    if(result==1){ok=1;init=0;fsubmit("sync","");continue;}
    if(result<0)init=3;
    if(init==3)snprintf(line,sizeof line,"Network setup failed (%d)",wifiError);
    else snprintf(line,sizeof line,"Connecting to Wi-Fi%s  %d/3",(NTIME/450)%2?"...":".",wifiAttempts);
    ftext(98,line,2);
    if(init==3)ftext(124,wifiError==-ETIMEDOUT?"No IP address received":wifiStage(),-1);
    ftext(155,init==3?"A   Retry     B   Back":"B   Back",-1);
    int k=fkeys();if(k<0){init=5;continue;}if(k&FB_B){init=4;continue;}
    if(init==3&&(k&FB_A)){wifiNext=0;wifiAttempts=0;init=2;}
   }
   continue;
#else
   ftext(98,"Opening Pidge...",2);if(fkeys()<0)return -1;
   loadChatSize();
   ok=fprofile()&&network_init();init=0;
   if(!ok)snprintf(fnotice,sizeof fnotice,"%s",tl.err[0]?tl.err:"Check Wi-Fi");
   else fsubmit("sync","");
   continue;
#endif
  }
#ifdef GEKKO
  if(ok){
   int start=!usbReady&&!kbPending&&NTIME>=kbRetryAt;
   if(start)kbRetryAt=NTIME+10000;
   kbPoll(start);
  }
#endif
  if(fbusy&&fdone){
   fjoin();fnext=NTIME+(*fsel?1350:3000);
#ifdef GEKKO
   if(!strcmp(tl.op,"view")){
    if(viewer==2&&!strcmp(viewId,photoRequest))viewer=tl.err[0]?4:3;
    fnext=0;continue;
   }
#endif
   const char *msg=tl.err[0]?tl.err:fstr(tl.result,"error");
   refreshNotice(fnotice,&missed,tl.op,msg,fdata!=NULL);
   if(*msg){waitingNotes=0;toolSending=0;cJSON_Delete(tl.result);}
   else{
    snprintf(fnick,sizeof fnick,"%s",fstr(tl.result,"name"));
    if(!strcmp(tl.op,"remove")){fsel[0]=ftyped[0]=0;pos=skip=confirm=0;}
    if((!strcmp(tl.op,"send")&&!toolSending)||!strcmp(tl.op,"add"))ftyped[0]=0;
    if(cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(tl.result,"left")))strcpy(fsel,"plaza");
#if defined(GEKKO) || defined(__3DS__)
#ifdef GEKKO
    acceptFaces(tl.result);
#endif
    toolSending=0;friendlyTools(tl.result);chatUpdate();
    if(waitingNotes){
     waitingNotes=0;
     if(!strcmp(notesRoom,fsel)&&notePicker()==-2){exitcode=-1;break;}
    }
#else
    cJSON_Delete(fdata);fdata=tl.result;
#endif
   }tl.result=NULL;
   
  }
#if defined(GEKKO) || defined(__3DS__)
#ifdef GEKKO
  if(viewer){
   if(viewer==1&&!fbusy){
    memcpy(photoRequest,viewId,33);fsubmit("view",fsel);viewer=fbusy?2:4;
   }
   paintViewer();
   if(viewer!=3)ftext(203,viewer==4?"Preview only   B  Back":"Loading photo...   B  Back",1);
   int k=fkeys();if(k<0){exitcode=-1;break;}
   if(k&(FB_B|FB_A)){viewer=0;fnext=0;}
   else if(viewer>=3&&!fbusy&&NTIME>=fnext)fsubmit("sync",fsel);
   continue;
  }
#endif
  if(!fbusy&&sendPending){sendPending=0;fsubmit("send",fsel);}
#endif
#ifdef __3DS__
  if(!fdata&&(*fnotice||!ok)){
   ftext(65,*fnotice?fnotice:"Connection failed",1);
   ftext(102,"SELECT   Clock settings",2);
   ftext(138,"A   Retry     B   Back",4);
   int k=fkeys();if(k<0||k&FB_B)break;
   if(!fbusy&&(k&KEY_SELECT||(fx>=0&&fy>=102&&fy<130))){dsClock();fnotice[0]=0;if(ok)fsubmit("sync","");else init=1;}
   else if(!fbusy&&((k&FB_A)||NTIME>=fnext+4000)){if(ok)fsubmit("sync","");else init=1;}
   continue;
  }
#endif
  if(cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(fdata,"signup"))){
   const char *code=fstr(fdata,"code");
   ftext(60,"Pidge   /   Sign on",2);
   ftext(99,*code?"Waiting for approval":"Choose a screen name",-1);
   if(*code)ftext(127,code,4);
   ftext(176,*code?"B   Exit":"A   Enter name     B   Exit",1);
   ftext(205,fnotice,-1);
   int key=fkeys();if(key<0||key&FB_B)break;
   if(!fbusy&&!*code&&(key&FB_A)){
    ftyped[0]=0;
    if(fkeyboard(2)>0&&*ftyped){snprintf(fnick,sizeof fnick,"%.16s",ftyped);fsubmit("rename","");}
    ftyped[0]=0;
   }else if(!fbusy&&NTIME>=fnext)fsubmit("sync","");
   continue;
  }
  cJSON *arr=cJSON_GetObjectItemCaseSensitive(fdata,"friends"),*item;
  int count=cJSON_GetArraySize(arr);if(count==1&&!strcmp(fstr(cJSON_GetArrayItem(arr,0),"id"),"plaza"))count=0;const char *state=NULL,*label="Buddy";
  cJSON_ArrayForEach(item,arr)if(!strcmp(fstr(item,"id"),fsel)){state=fstr(item,"status");label=fstr(item,"name");snprintf(pairedName,sizeof pairedName,"%s",label);}
  int plaza=!strcmp(fsel,"plaza");if(plaza)state="public";
  if(fsel[0]&&!state&&fbusy)state="loading";if(fsel[0]&&!state){fsel[0]=0;pos=0;}
  int request=state&&!strcmp(state,"request"),sent=state&&!strcmp(state,"sent");
  const char *link=state&&!strcmp(state,"invite")?"join":state&&!strcmp(state,"invited")?"cancel":"invite";
  int rows=!state?count+3:plaza?1:sent?1:request||!FV3?2:3;
#if defined(GEKKO) || defined(__3DS__)
  if(state){
   int canInvite=FV3&&!plaza&&!request&&!sent&&strcmp(state,"loading");
   int options=plaza&&cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(fdata,"owner"))?5:4;
   if(option>=options){option=0;confirm=0;}
#ifdef __3DS__
   dsSkip=skip;
   ftext(12,plaza?"Lobby":label,1);
   if(themeId>=2){
    nbox(20,45,280,29,5,12);bubbleText(32,51,"Write a message...",194);
    nbox(231,48,64,23,4,10);bubbleText(241,51,"A   >",46);
   }else ftext(46,"A    Write a message",4);
   ftext(78,"B    Buddies",2);
   ftext(110,"Y    Profile",2);
   ftext(142,"X    Chat options",2);
   ftext(174,"Up / Down    History",-1);
#else
   chatHeader(label,plaza,more);
   skip=chatBubbles(skip,plaza);
   int shift=*fnotice?0:16;
   nbox(23,183+shift,274,26,5,12);
#ifdef GEKKO
   if(!sent&&!request&&*ftyped){
    const char *tail=ftyped+strlen(ftyped);
    int width=0;
    while(tail>ftyped){
     unsigned char c=(unsigned char)tail[-1];
     int advance=c>=128?17:nadv[(c>=32&&c<=126?c:'?')-32];
     if(width+advance>192)break;
     width+=advance;tail--;
    }
    bubbleText(35,188+shift,tail,194);
    if((usbConnected||phase380==11)&&(NTIME/500)%2==0)nbox(36+width,189+shift,1,14,3,0);
   }else
#endif
   bubbleText(35,188+shift,sent?"Request sent":request?"Accept request":*ftyped?"Edit message...":"Write a message...",198);
   if(!sent){
    nbox(239,185+shift,55,22,2,10);
    if(request)bubbleText(256,188+shift,"OK",32);
#ifdef GEKKO
    else{
     nbox(251,188+shift,31,16,3,4);nbox(253,190+shift,27,12,2,2);
     for(int row=0;row<2;row++)for(int col=0;col<6;col++)
      nbox(255+4*col+row,191+shift+3*row,3,2,3,0);
     nbox(255,198+shift,3,2,3,0);nbox(260,198+shift,13,2,3,1);nbox(275,198+shift,3,2,3,0);
    }
#else
    else bubbleText(249,188+shift,"A  >",42);
#endif
   }
#endif
   if(more)chatOptions(options==5,link,option,confirm);
#ifdef GEKKO
   if(*fnotice)ftext(208,fnotice,-1);
#else
   char sizeHint[64];snprintf(sizeHint,sizeof sizeHint,"L / R   Size %d     X   More",chatSize+1);
   ftext(208,*fnotice?fnotice:more?"A   Choose     B   Back":sizeHint,-1);
#endif
   int key=fkeys();if(key<0){exitcode=-1;break;}
#ifdef GEKKO
   if(!more&&(key&FB_A)&&fx>=0){
    int slot=hitPhoto(fx,fy);
    if(slot>=0){
     memcpy(viewThumb,photos[slot].raw,sizeof viewThumb);memcpy(viewId,photos[slot].id,33);
     viewer=1;continue;
    }
    if(fy>=183+shift&&fy<209+shift)fy-=shift;
    else if(fy>=183&&fy<183+shift)key=FB_DOWN;
   }
   if(!more&&(key&(WPAD_BUTTON_1|WPAD_BUTTON_2))){
    resizeChat((key&WPAD_BUTTON_2)?1:-1);continue;
   }
   if(!key&&!backPending&&!sendPending){
    if(more||request||sent){if(!fbusy)key=usbNavigate(key);}
    else if(!fbusy||!strcmp(tl.op,"sync")||!strcmp(tl.op,"typing")){
     int changed=0,submit=0;
     key=usbChat(ftyped,&changed,&submit);
     if(changed){
      int fresh=!usbLastEdit||NTIME-usbLastEdit>3500;
      usbLastEdit=*ftyped?NTIME:0;
      if(fresh||!*ftyped)fnext=0;
      skip=0;
     }
     if(submit){
      usbLastEdit=0;skip=0;fnotice[0]=0;
      if(fbusy)sendPending=1;else fsubmit("send",fsel);
      continue;
     }
    }
   }
#else
   if(!more&&!backPending&&(key&(KEY_L|KEY_R))){
    int delta=!!(key&KEY_R)-!!(key&KEY_L);
    if(delta)resizeChat(delta);
    continue;
   }
#endif
#ifdef __3DS__
   skip=dsSkip;
   if(!more&&fx>=0){
    key=0;
    if(fx>=32&&fx<288&&fy>=46&&fy<168&&(fy-46)%32<26){
     const int actions[]={FB_A,FB_B,KEY_Y,FB_MORE};
     key=actions[(fy-46)/32];
    }
    fx=fy=-1;
   }
   if(!more&&(key&KEY_Y)&&!fbusy){dsProfile();continue;}
#endif
   if(fx>=0&&fy>=9&&fy<39){
    if(fx<53)key=FB_B;else if(fx>=260)key=FB_MORE;else key=0;
   }else if(fx>=0&&(key&FB_A)){
    if(more){
     int hit=(fy-52)/32;
     if(fx<52||fx>=268||fy<52||hit>=options||((fy-52)%32)>=27)key=FB_B;
     else{if(option!=hit)confirm=0;option=hit;}
    }else if(fy<183||fy>=209)key=fy<105?FB_UP:FB_DOWN;
   }
   if(key&FB_B){
    if(more){more=confirm=0;continue;}
    backPending=1;
   }
   if(backPending&&!fbusy){
#ifdef GEKKO
    usbLastEdit=0;read380=write380;if(usbReady)KEYBOARD_FlushEvents();
#endif
    fsel[0]=fnotice[0]=ftyped[0]=0;pos=skip=confirm=more=backPending=0;
#ifdef GEKKO
    pos=cardSaved;
#endif
    cJSON_Delete(fdata);fdata=NULL;fsubmit("sync","");continue;
   }
   if(key&FB_MORE){more=!more;option=confirm=0;}
   if(more){
    if(key&FB_UP){option=(option+options-1)%options;confirm=0;}
    if(key&FB_DOWN){option=(option+1)%options;confirm=0;}
    if(key&FB_A){
     if(!option){
      if(fbusy){fnext=NTIME+2000;strcpy(fnotice,"Syncing - choose again");continue;}
      fnotice[0]=0;
      int done=runTools();
      if(done==-2){exitcode=-1;break;}
      if(done>0){more=confirm=skip=0;}
      continue;
     }
     if(option==2){if(!switchSkin())strcpy(fnotice,"Could not save theme");continue;}
     if(option==1){if(!cycleColor())strcpy(fnotice,"Could not save color");continue;}
     if(fbusy)continue;
     if(option==4&&options==5){
      if(!confirm){confirm=1;continue;}
      fsubmit("clear",fsel);skip=0;
     }else if(option==3){
      fsubmit("nudge",fsel);
     }else fsubmit(link,fsel);
     more=confirm=0;continue;
    }
   }else{
    if(key&(FB_UP|FB_LEFT))skip++;
    if(key&(FB_DOWN|FB_RIGHT))skip=skip?skip-1:0;
#ifdef __3DS__
    if((key&FB_A)&&!sent&&!request&&fbusy&&!sendPending&&(!strcmp(tl.op,"sync")||!strcmp(tl.op,"typing"))){
     int done=fkeyboard(0);if(done<0){exitcode=-1;break;}
     if(done){if(fbusy)sendPending=1;else fsubmit("send",fsel);skip=0;}
     continue;
    }
#endif
    if((key&FB_A)&&!sent&&!fbusy){
     fnotice[0]=0;
     if(request)fsubmit("accept",fsel);
     else{
      int done=fkeyboard(0);if(done<0){exitcode=-1;break;}
      if(done){if(fbusy)sendPending=1;else fsubmit("send",fsel);skip=0;}
     }
     continue;
    }
   }
#ifdef GEKKO
   if(!more&&!fbusy&&NTIME>=fnext)
    fsubmit(!more&&*ftyped&&usbLastEdit&&NTIME-usbLastEdit<3500?"typing":"sync",fsel);
#else
   if(!more&&!fbusy&&NTIME>=fnext)fsubmit("sync",fsel);
#endif
   continue;
  }
  more=option=backPending=0;
#endif
#ifdef GEKKO
  if(pos>=rows)pos=2;
  if(!state&&portraitPage!=pageStart(pos)){portraitPage=pageStart(pos);fnext=0;}
  if(!state)cards(arr,count,pos,aim.ok?cardHit(aim.x/2,aim.y/2,pageStart(pos),count):-1,fnick,*fnotice?fnotice:fbusy&&!fdata?"Syncing...":"");
  else
#endif
  {
  if(pos>=rows)pos=0;
  if(!state){
   int first=pos>4?pos-4:0;
   for(int i=first;i<rows&&i<first+5;i++){
    item=cJSON_GetArrayItem(arr,i-3);
    if(i==2)strcpy(line,PIDGE_LOBBY_LABEL);
#ifdef __3DS__
    else if(i==1)snprintf(line,sizeof line,"Profile   /   %.16s",fnick);
#else
    else if(i==1)snprintf(line,sizeof line,"Name   /   %s",*fnick?fnick:"Set chat name");
#endif
    else snprintf(line,sizeof line,"%s   %s",i?fstr(item,"name"):"Find buddy",i?fstr(item,"status"):"");
    if(themeId>=2){
     int y=44+(i-first)*30;
     nbox(32,y,256,26,pos==i?4:2,12);
     if(i>=3&&themeId==2){char init[]={line[0],0};nbox(37,y+2,22,22,6+i%6,11);bubbleText(42,y+4,init,15);}
     bubbleText(themeId==2?66:44,y+4,line,214);
    }else ftext(44+(i-first)*30,line,pos==i?4:2);
   }
  }else{
   if(plaza)strcpy(line,PIDGE_LOBBY_LABEL);else snprintf(line,sizeof line,"%s    %s",label,state);ftext(40,line,2);
   skip=fchat(skip);
   if(!sent)ftext(124,request?"Accept request":"Write message",pos==0?4:5);
   if(rows==3)ftext(151,*link=='j'?"Join V3":*link=='c'?"Cancel invite":"Invite to V3",pos==1?4:5);
   if(!plaza)ftext(124+(rows-1)*27,confirm?"A again to remove chat":"Remove friend",pos==rows-1?4:1);
  }
  ftext(204,*fnotice?fnotice:fbusy&&!fdata?"Syncing...":state?"Left / right   History     B   Back":BUDDY_HINT,-1);
  }
  int k=fkeys();if(k<0){exitcode=-1;break;}
#ifdef GEKKO
  if(!state&&ok){
   if((k&FB_A)&&fx>=0){
    int hit=cardHit(fx,fy,pageStart(pos),count);
    if(hit==-4)k=FB_MORE;
    else if(hit==-2||hit==-3){
     int first=pageStart(pos);
     pos=3+(hit==-2?(first?first-3:((count-1)/3)*3):(first+3<count?first+3:0));k=0;
    }else if(hit>=0)pos=hit;else k=0;
   }
   if(k&WPAD_BUTTON_1){pos=0;k=FB_A;}
   if(k&FB_MORE)want380=1;
  }
  if(want380&&(k&FB_B))want380=0;
  if(want380&&!fbusy){want380=0;if(menu380()<0){exitcode=-1;break;}continue;}
  if(!fbusy)k=usbNavigate(k);
#endif
  if(k&FB_B){if(!state||fbusy)break;fsel[0]=fnotice[0]=ftyped[0]=0;pos=skip=confirm=0;cJSON_Delete(fdata);fdata=NULL;fsubmit("sync","");continue;}
#ifdef __3DS__
  if((k&KEY_SELECT)&&!fbusy){dsClock();fnext=0;continue;}
#endif
  if(!ok||fbusy)continue;
#ifdef GEKKO
  if(!state){pos=moveCard(pos,count,k);cardSaved=pos;}
  else
#endif
  {
  if(fx>=32&&fx<288){
   int idx=-1;
   if(!state&&fy>=44&&fy<194)idx=(pos>4?pos-4:0)+(fy-44)/30;
   if(state&&fy>=124&&fy<205)idx=(fy-124)/27;
   if(idx>=0&&idx<rows){if(pos!=idx)confirm=0;pos=idx;k=FB_A;}
  }
  if(k&FB_UP)pos=(pos+rows-1)%rows;
  if(k&FB_DOWN)pos=(pos+1)%rows;
  if(k&FB_LEFT)skip+=2;
  if(k&FB_RIGHT)skip=skip>2?skip-2:0;
  }
  if(k&&(k&FB_A)==0)confirm=0;
  if(k&FB_A){
   fnotice[0]=0;
   if(!state&&pos==0){
    ftyped[0]=0;int done=fkeyboard(0);
    if(done<0){exitcode=-1;break;}
    if(done){
     int found=0;for(int j=0;j<count;j++){
      const char*str=fstr(cJSON_GetArrayItem(arr,j),"name");
      for(;*str;str++)if(!strncasecmp(str,ftyped,strlen(ftyped))){pos=j+3;found=1;break;}
      if(found)break;
     }
     if(!found)strcpy(fnotice,"No matching buddy");
    }
    ftyped[0]=0;
   }else if(!state&&pos==1){
#ifdef __3DS__
    dsProfile();continue;
#endif
    strcpy(ftyped,fnick);int done=fkeyboard(2);
    if(done<0){exitcode=-1;break;}
    if(done){FILE *file=fopen(FBASE "friend-name.txt","wb");
     int good=file&&fwrite(ftyped,1,strlen(ftyped),file)==strlen(ftyped);if(file&&fclose(file))good=0;
     if(good){strcpy(fnick,ftyped);fsubmit("rename","");}else strcpy(fnotice,"Could not save name");}
    ftyped[0]=0;
   }else if(!state&&pos>1){if(pos==2)strcpy(fsel,"plaza");else snprintf(fsel,sizeof fsel,"%s",fstr(cJSON_GetArrayItem(arr,pos-3),"id"));int add=pos>2&&!strcmp(fstr(cJSON_GetArrayItem(arr,pos-3),"status"),"add");cJSON_Delete(fdata);fdata=NULL;pos=skip=0;ftyped[0]=0;fsubmit(add?"buddy":"sync",fsel);}
   else if(!plaza&&state&&pos==rows-1){if(confirm){fsubmit("remove",fsel);confirm=0;}else confirm=1;}
   else if(request)fsubmit("accept",fsel);
   else if(state&&pos==1)fsubmit(link,fsel);
   else{int done=fkeyboard(!state);if(done<0){exitcode=-1;break;}if(done)fsubmit(state?"send":"add",state?fsel:ftyped);skip=0;}
  }else if(NTIME>=fnext)fsubmit("sync",fsel);
 }
#ifdef GEKKO
 kbPoll(0);
 if(usbReady)KEYBOARD_Deinit();
 usbReady=usbConnected=0;
#endif
 tl.stop=1;fjoin();cJSON_Delete(tl.result);tl.result=NULL;cJSON_Delete(fdata);fdata=NULL;
 if(!paired)fdrop();
 return exitcode;
}
