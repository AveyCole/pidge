/* Compare the previous window with the new one, including when the room
   drops older posts. A first sync is history, never a receipt. */
static int chatCue(cJSON *before,cJSON *after){
 cJSON *a=cJSON_GetObjectItemCaseSensitive(before,"messages");
 cJSON *b=cJSON_GetObjectItemCaseSensitive(after,"messages");
 if(!cJSON_IsArray(b))return 0;
 if(cJSON_IsArray(a)){
  int n=cJSON_GetArraySize(a),m=cJSON_GetArraySize(b),k=n<m?n:m;
  for(;k>0;k--){
   int i=0;for(;i<k;i++)if(!cJSON_Compare(cJSON_GetArrayItem(a,n-k+i),cJSON_GetArrayItem(b,i),1))break;
   if(i==k)break;
  }
  for(;k<m;k++)if(cJSON_IsFalse(cJSON_GetObjectItemCaseSensitive(cJSON_GetArrayItem(b,k),"mine")))return 2;
 }
 return cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(after,"typing"))&&!cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(before,"typing"));
}
/* Keep the DM cursor independent of fdata, which is freed on room changes. */
static int dmCue(cJSON *data){
 static int last=-1,writing=0;
 cJSON *seq=cJSON_GetObjectItemCaseSensitive(data,"dmSeq");
 if(!cJSON_IsNumber(seq))return 0;
 int active=cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(data,"dmTyping"));
 int cue=last<0?0:seq->valueint>last?4:active&&!writing?3:0;
 last=seq->valueint;writing=active;
 return cue;
}
#ifndef CHAT_TEST
#include "direct_pcm.h"
#include "chat_pcm.h"
static long long effectEnd;
static int effectKind;
static void chatUpdate(void){
 static int high;static char prev[13];
 int same=!strcmp(prev,fsel);
 if(!same){high=0;effectEnd=0;strcpy(prev,fsel);}
 cJSON *msg;
 cJSON_ArrayForEach(msg,cJSON_GetObjectItemCaseSensitive(tl.result,"messages")){
  cJSON *seq=cJSON_GetObjectItemCaseSensitive(msg,"seq");
  if(!seq||seq->valueint<=high)continue;
  const char *kind=fstr(msg,"kind");
  if(same&&kind&&!cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(tl.result,"history"))&&(!strcmp(kind,"wink")||!strcmp(kind,"nudge"))){
   effectEnd=NTIME+1100;effectKind=!strcmp(kind,"nudge")?1:strstr(fstr(msg,"text"),"<3")!=NULL?2:3;
  }
  high=seq->valueint;
 }

 acceptPhotos(tl.result);
 int cue=dmCue(tl.result);
 cJSON *change=cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(tl.result,"changes"),0);
 if(change&&!cue)cue=cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(change,"online"))?2:1;
 if(!cue&&!strcmp(fsel,"plaza"))cue=chatCue(fdata,tl.result);
 short *p=cue==4?dmCoo:cue==3?dmWings:cue==2?received:typingdots;
 int size=cue==4?sizeof dmCoo:cue==3?sizeof dmWings:cue==2?sizeof received:sizeof typingdots;
#ifdef GEKKO
 if(!silent&&cue){
  DCFlushRange(p,size);ASND_StopVoice(1);
  ASND_SetVoice(1,VOICE_MONO_16BIT,16000,0,p,size,140,140,NULL);
 }
#else
 if(!muted&&pcm&&cue){
  static ndspWaveBuf notification;
  _Static_assert(sizeof dmCoo<=sizeof received && sizeof dmWings<=sizeof received && sizeof typingdots<=sizeof received,"notification buffer too small");
  static s16 *buffer;
  if(!buffer)buffer=linearAlloc(sizeof received);
  if(buffer){
   int bytes=size;
   ndspChnWaveBufClear(1);
   ndspChnSetRate(1,16000);ndspChnSetFormat(1,NDSP_FORMAT_MONO_PCM16);
   float mix[12]={0.7f,0.7f};ndspChnSetMix(1,mix);
   memcpy(buffer,p,bytes);DSP_FlushDataCache(buffer,bytes);
   memset(&notification,0,sizeof notification);notification.data_pcm16=buffer;notification.nsamples=bytes/2;
   ndspChnWaveBufAdd(1,&notification);
  }
 }
#endif
 cJSON_Delete(fdata);fdata=tl.result;tl.result=NULL;
}
static void composing(int changed){
 static uint64_t lastKey,again;
 if(changed)lastKey=NTIME;
 if(fbusy&&fdone&&tl.live)return; if(fbusy&&fdone){
  fjoin();
  if(*tl.err||cJSON_GetObjectItemCaseSensitive(tl.result,"error")){cJSON_Delete(tl.result);tl.result=NULL;}
  else chatUpdate();
 }
 if(!fbusy&&NTIME>=again){
  again=NTIME+2700;
  fsubmit(*ftyped&&lastKey&&NTIME-lastKey<3500?"typing":"sync",fsel);
 }
}
#endif

