/* Draw chat into the same back buffer as the touch UI, including while typing. */
static void topChat(void){
 if(!*fsel&&(!fdata||!cJSON_GetObjectItemCaseSensitive(fdata,"messages")))return;
 u16 *bottom=lower;
 u16 *top=(u16*)gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL);
 for(int i=0;i<400*240;i++)top[i]=themeId>=2?nc[0]:classic?0x0410:0x3810;
 lower=top+40*240;
 nbox(3,5,314,230,0,16);
 int plaza=!*fsel||!strcmp(fsel,"plaza");
 if(!*fsel)dsSkip=0;
 if(themeId>=2)chatHeader(pairedName,plaza,0);else ftext(10,plaza?"Pidge   /   Lobby":pairedName,1);
 dsSkip=chatBubbles(dsSkip,plaza);
 ftext(186,*fnotice?fnotice:! *fsel?"Select a buddy or the Lobby":dsSkip?"History    /    Down for newer":"L / R   Message size",-1);
 ftext(206,*fnick?fnick:"Pidge",2);
 lower=bottom;
}
static void dsClock(void){
 int offset=utcMinutes;
 while(fbegin()){
  char buf[64];time_t stamp=__wrap_time(NULL)+(utcMinutes-offset)*60;
  struct tm t;gmtime_r(&stamp,&t);
  ftext(14,"Pidge clock",1);
  strftime(buf,sizeof buf,"%Y-%m-%d   %H:%M UTC",&t);ftext(48,buf,5);
  snprintf(buf,sizeof buf,"<    UTC %c%02d:%02d    >",offset<0?'-':'+',abs(offset)/60,abs(offset)%60);
  ftext(82,buf,2);ftext(116,"Left / Right   15 minutes",-1);
  ftext(146,"Set date in 3DS settings",-1);
  ftext(179,"A   Save     B   Cancel",4);
  int k=fkeys();if(k<0||k&FB_B)return;
  if(fx>=0)k=fy>=82&&fy<108?(fx<160?FB_LEFT:FB_RIGHT):fy>=179&&fy<205?(fx<160?FB_A:FB_B):0;
  if(k&FB_B)return;
  if((k&FB_LEFT)&&offset>-720)offset-=15;
  if((k&FB_RIGHT)&&offset<840)offset+=15;
  if(k&FB_A){
   FILE *fp=fopen(BASE "timezone.cfg","w");
   if(fp){fprintf(fp,"%d\n",offset);fclose(fp);utcMinutes=offset;}
   else strcpy(fnotice,"Could not save clock");
   return;
  }
 }
}
static void dsProfile(void){
 char draft[sizeof ftyped];strcpy(draft,ftyped);int pos=0;
 const char *rows[]={"Screen name","Set away message","Appear online","Clock settings","Back"};
 while(fbegin()){
  ftext(12,"Profile",1);ftext(40,*fnick?fnick:"Pidge",-1);
  for(int i=0;i<5;i++)ftext(67+i*31,rows[i],pos==i?4:2);
  int k=fkeys();if(k<0||k&FB_B)break;
  if(fx>=0){if(fx<32||fx>=288||fy<67||fy>=222||(fy-67)%31>=26)continue;pos=(fy-67)/31;}
  if(k&FB_UP)pos=(pos+4)%5;
  if(k&FB_DOWN)pos=(pos+1)%5;
  if(!(k&FB_A))continue;
  if(pos==4)break;
  if(pos==3){dsClock();continue;}
  *ftyped=0;
  if(pos==0){
   strcpy(ftyped,fnick);if(fkeyboard(2)>0&&*ftyped){strcpy(fnick,ftyped);fsubmit("rename",fsel);}
  }else if(pos==2||fkeyboard(3)>0)fsubmit("profile",fsel);
  break;
 }
 strcpy(ftyped,draft);
}
