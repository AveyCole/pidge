/* 256x128 bitonal ink, PNG with a single uncompressed DEFLATE block. */
static unsigned char sheet[128][32],inkUndo[8][128][32];
static int inkCount;
static void inkRemember(void){
 if(inkCount==8){memmove(inkUndo,inkUndo+1,7*sizeof sheet);inkCount--;}
 memcpy(inkUndo[inkCount++],sheet,sizeof sheet);
}
static void inkLine(int x,int y,int u,int v,int erase){
 int dx=abs(u-x),dy=abs(v-y),sx=x<u?1:-1,sy=y<v?1:-1,err=dx-dy,r=erase?5:1;
 for(;;){
  for(int j=y-r;j<=y+r;j++)for(int i=x-r;i<=x+r;i++)if((unsigned)j<128&&(unsigned)i<256){
   int bit=128>>(i&7);if(erase)sheet[j][i/8]|=bit;else sheet[j][i/8]&=~bit;
  }
  if(x==u&&y==v)break;
  int e=2*err;if(e>-dy){err-=dy;x+=sx;}if(e<dx){err+=dx;y+=sy;}
 }
}
static void ink32(unsigned char*p,uint32_t n){p[0]=n>>24;p[1]=n>>16;p[2]=n>>8;p[3]=n;}
static void inkChunk(unsigned char*p,const char*tag,int n){
 ink32(p,n);memcpy(p+4,tag,4);uint32_t crc=~0u;
 for(int i=4;i<8+n;i++){crc^=p[i];for(int j=0;j<8;j++)crc=(crc>>1)^((crc&1)?0xedb88320u:0);}
 ink32(p+8+n,~crc);
}
static int inkPNG(unsigned char *p){
 memcpy(p,"\211PNG\r\n\032\n",8);
 ink32(p+16,256);ink32(p+20,128);p[24]=1;memset(p+25,0,4);inkChunk(p+8,"IHDR",13);
 unsigned char*d=p+41;int len=128*33;
 d[0]=120;d[1]=1;d[2]=1;d[3]=len;d[4]=len>>8;d[5]=~len;d[6]=~(len>>8);
 for(int y=0;y<128;y++){d[7+y*33]=0;memcpy(d+8+y*33,sheet[y],32);}
 uint32_t a=1,b=0;for(int i=0;i<len;i++){a=(a+d[7+i])%65521;b=(b+a)%65521;}
 ink32(d+7+len,(b<<16)|a);inkChunk(p+33,"IDAT",len+11);
 inkChunk(p+56+len,"IEND",0);return len+68;
}
