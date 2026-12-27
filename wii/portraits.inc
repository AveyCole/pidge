/* Packed YUYV matches the Wii framebuffer. Cache by image revision, not card position. */
static struct {char tag[25];unsigned char pixels[72*72*2];} faces[8];
static int portraitPage;
static int faceIndex(const char *tag){
 if(tag&&strlen(tag)==24)for(int i=0;i<8;i++)if(!strcmp(faces[i].tag,tag))return i;
 return -1;
}
static void requestFaces(char *body,size_t capacity){
 size_t n=strlen(body);if(!n||body[n-1]!='}'||capacity-n<264)return;
 int comma=0;
 n--;
 n+=snprintf(body+n,capacity-n,",\"cardPage\":%d,\"known\":[",portraitPage);
 for(int i=0;i<8;i++)if(faces[i].tag[0]){
  n+=snprintf(body+n,capacity-n,"%s\"%s\"",comma?",":"",faces[i].tag);
  comma=1;
 }
 strcpy(body+n,"]}");
}
static void acceptFaces(cJSON *data){
 static unsigned next;
 cJSON *p;
 cJSON_ArrayForEach(p,cJSON_GetObjectItemCaseSensitive(data,"friends")){
  const char *tag=cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(p,"portrait"));
  const char *img=cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(p,"face"));
  if(!img)continue;
  if(tag&&strlen(tag)==24&&strspn(tag,"0123456789abcdef")==24&&faceIndex(tag)<0&&strlen(img)==13824){
   int i=next%8;size_t len=0;faces[i].tag[0]=0;
   if(!mbedtls_base64_decode(faces[i].pixels,sizeof faces[i].pixels,&len,(const unsigned char*)img,13824)&&len==sizeof faces[i].pixels){
    memcpy(faces[i].tag,tag,25);next++;
   }
  }
  cJSON_DeleteItemFromObjectCaseSensitive(p,"face");
 }
}
static int cardPortrait(int x,int y,const char *tag){
 int slot=faceIndex(tag);if(slot<0)return 0;
 int left=x*width/640,right=(x+36)*width/640;
 int top=y*height/240,bottom=(y+36)*height/240;
 for(int j=top;j<bottom;j++){
  int sy=(j-top)*72/(bottom-top),dy=2*sy-71;
  for(int i=left;i<right;i++){
   int sx=(i-left)*36/(right-left),dx=4*sx-70;
   if(dx*dx+dy*dy<=72*72)
    memcpy(nfb+j*(width/2)+i,faces[slot].pixels+(sy*36+sx)*4,4);
  }
 }
 return 1;
}
