static int menu380(void){
 const char *status[]={"Ready to pair","Searching nearby...","Checking keyboards...","Reading keyboard name...",
 "Found K380","Connecting...","Enter PIN on K380","Securing connection...","Opening controls...","Opening keyboard...","Opening keyboard...","Keyboard connected"};
 const char *errors[]={"","Scan timed out","No K380 found","Wake your K380","Pairing failed","HID channel failed","Keyboard disconnected","Pairing stopped"};
 int confirm=0,keys=0;
 while(fbegin()){
  int p=phase380;char line[50];
  ftext(18,"Pidge   /   Logitech K380",1);
  ftext(55,p<0?errors[-p]:status[p],2);
  if(p==6){
   snprintf(line,sizeof line,"Type   %.6s   then Enter",pin380);ftext(105,line,4);
  }else if(p<0&&saved380==1&&bonded380){
   ftext(86,p==-7?"Reconnect paused":"Wake K380 / auto retry",-1);
   ftext(117,"A   Reconnect now",4);
  }else if(p==0||p==-1||p==-2){
   ftext(95,"Hold a spare Easy-Switch key", -1);
   ftext(119,"for 3 seconds until it blinks.",-1);
   ftext(158,"A   Find keyboard",4);
  }else if(p==11){
   while(get380())keys++;
   snprintf(line,sizeof line,"Test typing   /   %d keys",keys);ftext(96,line,-1);
   ftext(123,saved380==1?"Pairing saved on SD":"Connected but not saved", -1);
  }else ftext(109,p<0?"A   Retry pairing":"Keep the keyboard awake",-1);
  if(saved380&& (p<0||p==11))ftext(157,confirm?"2 again to forget":"2   Forget keyboard",4);
  ftext(202,p>0&&p<11?"B   Cancel":"B   Back",-1);
  int k=fkeys();
  if(k<0||(k&FB_B)){
   if(!saved380&&phase380>0&&phase380<11)stop380();
   read380=write380;return k<0?-1:0;
  }
  if((k&WPAD_BUTTON_2)&&saved380&&(p<0||p==11)){
   if(!confirm){confirm=1;continue;}
   if(!remove(BOND_FILE)||saved380<0){
    stop380();memset(bond380,0,16);bonded380=saved380=0;retry380=misses380=0;phase380=0;confirm=0;
   }else confirm=0;
  }
  if((k&FB_A)&&p<0&&saved380==1&&bonded380){confirm=0;reconnect380();continue;}
  if((k&FB_A)&&p<=0&&attempted380&&!saved380){
   unsigned v;
   if(mbedtls_ctr_drbg_random(&tl.rng,(unsigned char*)&v,sizeof v))continue;
   snprintf(pin380,sizeof pin380,"%06u",v%1000000);
   deadline380=NTIME+55000;scan380();
  }
 }
 return -1;
}
