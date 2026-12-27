/* Only request one visible thumbnail each sync. Keep pixel data out of message comparisons. */
static char wantedPhoto[33],paperKey[33];
static unsigned char paperRaw[144*72*2];
static void drawPaper(int extra){
 int h=135+extra;
 for(int j=0;j<h;j++){
  int row=j*72/h;
  int edge=j<h-1-j?j:h-1-j;
  int pad=!classic&&edge<8?8-edge:0;
  for(int i=pad;i<144-pad;i++){
   const unsigned char *p=paperRaw+2*(row*144+i);
   uint16_t rgb=p[0]|((uint16_t)p[1]<<8);
   int x=16+i*2,y=43+j;
#ifdef GEKKO
   for(int r=y*height/240;r<(y+1)*height/240;r++)
    for(int col=x*width/640;col<(x+2)*width/640;col++)nfb[r*(width/2)+col]=lut[rgb];
#else
   rect(lower,x,y,2,1,rgb);
#endif
  }
 }
}
static struct { char id[33];unsigned char raw[80*56*2];int ok; } photos[16];
static int photoSlot(const char *id){
 if(!id||strlen(id)!=32)return -1;
 for(int i=0;i<16;i++)if(!strcmp(id,photos[i].id))return i;
 return -1;
}
static void acceptPhotos(cJSON *data){
 const char *key=cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(data,"paper"));
 const char *pixels=cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(data,"pixels"));
 if(!key||strlen(key)!=32)paperKey[0]=0;
 else if(strcmp(key,paperKey)){
  size_t len=0;paperKey[0]=0;
  if(pixels&&*pixels&&!mbedtls_base64_decode(paperRaw,sizeof paperRaw,&len,(const unsigned char*)pixels,strlen(pixels))&&len==sizeof paperRaw)memcpy(paperKey,key,33);
 }
 cJSON_DeleteItemFromObjectCaseSensitive(data,"pixels");
 static unsigned pos=0;
 cJSON *m;
 cJSON_ArrayForEach(m,cJSON_GetObjectItemCaseSensitive(data,"messages")){
  cJSON *p=cJSON_GetObjectItemCaseSensitive(m,"pixels");
  if(!p)continue;
  const char *id=cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(m,"image"));
  if(cJSON_IsString(p)&&id&&strlen(id)==32&&photoSlot(id)<0){
   int i=pos++%16;size_t length=0;
   memcpy(photos[i].id,id,33);
   photos[i].ok=!mbedtls_base64_decode(photos[i].raw,sizeof photos[i].raw,&length,(const unsigned char*)p->valuestring,strlen(p->valuestring))&&length==sizeof photos[i].raw;
  }
  cJSON_DeleteItemFromObjectCaseSensitive(m,"pixels");
 }
}
static void drawPhoto(int x,int y,int slot){
 const unsigned char *p=photos[slot].raw;
 for(int j=0;j<56;j++)for(int i=0;i<80;i++,p+=2){
  uint16_t rgb=p[0]|((uint16_t)p[1]<<8);
#ifdef GEKKO
  for(int r=(y+j)*height/240;r<(y+j+1)*height/240;r++)
   nfb[r*(width/2)+(x+i)*width/640]=lut[rgb];
#else
  rect(lower,x+i,y+j,1,1,rgb);
#endif
 }
}


#ifdef GEKKO
#include "viewer.inc"
#endif
