/* Wii USB HID input. libwiikeyboard owns device discovery and modifier state. */
#include <wiikeyboard/keyboard.h>
#include "k380.inc"
static int usbReady,usbConnected;
static int usbRead(void){
 int bt=get380();if(bt)return bt;
 keyboard_event e;
 while(usbReady&&KEYBOARD_GetEvent(&e)>0){
  if(e.type==KEYBOARD_CONNECTED){usbConnected=1;continue;}
  if(e.type==KEYBOARD_DISCONNECTED){usbConnected=0;continue;}
  if(e.type==KEYBOARD_PRESSED)usbConnected=1;
  if(e.type!=KEYBOARD_PRESSED||(e.modifiers&(MOD_ANYCONTROL|MOD_ANYMETA)))continue;
  int c=e.symbol;
  if(c==KS_KP_Enter)return KS_Return;
  if(c>=KS_KP_0&&c<=KS_KP_9)return '0'+c-KS_KP_0;
  if(c==KS_KP_Decimal)return '.';
  if((c>=32&&c<=126)||c==KS_Escape||c==KS_Return||c==KS_BackSpace||c==KS_Left||c==KS_Right||c==KS_Up||c==KS_Down)return c;
 }
 return 0;
}
static int usbNavigate(int key){
 if(key)return key;
 int c=usbRead();
 if(c==KS_Escape)return FB_B;
 if(c==KS_Left)return FB_LEFT;
 if(c==KS_Right)return FB_RIGHT;
 if(c==KS_Up)return FB_UP;
 if(c==KS_Down)return FB_DOWN;
 return c==KS_Return?FB_A:0;
}
/* Stop at Enter so keys for the next message stay in the HID queue. */
static int usbChat(char *draft,int *changed,int *submit){
 int c;
 while((c=usbRead())!=0){
  size_t n=strlen(draft);
  if(c==KS_Up)return FB_UP;
  if(c==KS_Down)return FB_DOWN;
  if(c==KS_Escape){
   if(!n)return FB_B;
   draft[0]=0;*changed=1;return 0;
  }
  if(c==KS_Return){
   if(n>strspn(draft," ")){*submit=1;return 0;}
   continue;
  }
  if(c==KS_BackSpace){
   if(n){draft[n-1]=0;*changed=1;}
  }else if(c>=32&&c<=126&&n<120){
   draft[n]=(char)c;draft[n+1]=0;*changed=1;
  }
 }
 return 0;
}
static int usbEdit(char *text,int digits,int name,int *changed){
 int c;
 while((c=usbRead())!=0){
  size_t n=strlen(text);
  if(c==KS_Escape){text[0]=0;return 0;}
  if(c==KS_Return){
   if(name||(digits?n==12:n>strspn(text," ")))return 1;
  }else if(c==KS_BackSpace){
   if(n){text[n-1]=0;*changed=1;}
  }else if(c>=32&&c<=126&&n<(name?16:digits?12:120)){
   if(digits&&(c<'0'||c>'9'))continue;
   if(name&&!strchr("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .!?",c))continue;
   text[n]=c;text[n+1]=0;*changed=1;
  }
 }
 return -1;
}
#ifndef CHAT_TEST
/* Start discovery off the UI thread. libwiikeyboard handles hotplug. */
static lwp_t kbThread;
static unsigned char kbStack[32768] __attribute__((aligned(32)));
static volatile int kbDone;
static int kbPending,kbResult,kbFailed;
static void *kbSetup(void *unused){
 kbResult=KEYBOARD_Init(NULL);
 __sync_synchronize();kbDone=1;return NULL;
}
static void kbPoll(int start){
 if(kbPending&&kbDone){
  LWP_JoinThread(kbThread,NULL);kbPending=0;
  usbReady=kbResult==0;kbFailed=!usbReady;
 }
 if(start&&!usbReady&&!kbPending){
  kbDone=kbFailed=0;
  kbPending=LWP_CreateThread(&kbThread,kbSetup,NULL,kbStack,sizeof kbStack,62)==0;
  kbFailed=!kbPending;
 }
}
#endif
