static struct {int x,y,slot;} photoHits[3];
static int photoCount,viewer;
static unsigned char viewThumb[80*56*2];
static char viewId[33];
static int hitPhoto(int x,int y){
 for(int i=0;i<photoCount;i++)
  if(x>=photoHits[i].x&&x<photoHits[i].x+80&&y>=photoHits[i].y&&y<photoHits[i].y+56)return photoHits[i].slot;
 return -1;
}
static void rememberPhoto(int x,int y,int slot){
 if(photoCount>=3||slot<0)return;
 photoHits[photoCount].x=x;photoHits[photoCount].y=y;photoHits[photoCount++].slot=slot;
}
static void paintViewer(void){
 if(viewer==3){
  if(width==640&&height==480){memcpy(nfb,photoFrame,sizeof photoFrame);return;}
  for(int y=0;y<height;y++){
   const unsigned char *row=photoFrame+1280*(y*480/height);
   if(width==640)memcpy(nfb+y*320,row,1280);
   else for(int x=0;x<width/2;x++)memcpy(nfb+y*(width/2)+x,row+4*(x*640/width),4);
  }
 }else{
  const unsigned char *p=viewThumb;
  for(int y=0;y<height;y++){
   int j=y*240/height-8;
   for(int x=0;x<width/2;x++){
    int i=x*640/width/4;
    int k=(j/4*80+i)*2;
    nfb[y*(width/2)+x]=j<0||j>=224?lut[0]:lut[p[k]|(p[k+1]<<8)];
   }
  }
 }
}
