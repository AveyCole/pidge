#include <string.h>
static unsigned char held380[6],caps380;
static int key380(unsigned k,unsigned mod){
 if(mod&0xdd)return 0;
 int shift=!!(mod&0x22);
 if(k==57){caps380^=1;return 0;}
 if(k>=4&&k<=29)return ((shift^caps380)?'A':'a')+k-4;
 if(k>=30&&k<=39)return (shift?"!@#$%^&*()":"1234567890")[k-30];
 if(k>=44&&k<=56)return (shift?" _+{}||:\"~<>?":" -=[]\\#;'\x60,./")[k-44];
 switch(k){
 case 40:case 88:return KS_Return;
 case 41:return KS_Escape;
 case 42:return KS_BackSpace;
 case 79:return KS_Right;
 case 80:return KS_Left;
 case 81:return KS_Down;
 case 82:return KS_Up;
 default:return 0;
 }
}
static void decode380(const unsigned char *p,unsigned n,void (*put)(int)){
 if(n==9&&p[0]==1){p++;n--;}
 else if(n==8&&p[0]==1){p++;n--;}
 else if(n!=8||p[1])return;
 const unsigned char *keys=p+n-6;
 for(int i=0;i<6;i++)if(keys[i]&&keys[i]<4)return;
 for(int i=0;i<6;i++)if(keys[i]&&!memchr(held380,keys[i],6)&&!memchr(keys,keys[i],i)){
  int c=key380(keys[i],p[0]);if(c)put(c);
 }
 memcpy(held380,keys,6);
}
