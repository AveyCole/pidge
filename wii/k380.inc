#ifndef K380_HOST_TEST
#include <bte/bte.h>
#endif
#include "k380_keys.h"
extern volatile int phase380,bonded380;
extern char pin380[7];
extern unsigned char bond380[16];
extern struct bd_addr addr380;
void scan380(void),next380(void),stop380(void),restore380(void);
#define BOND_FILE ROOT "k380.dat"
static volatile unsigned write380,read380;
static int queue380[64],saved380,attempted380;
static uint64_t deadline380,retry380;
static unsigned misses380;
static void reconnect380(void){
 read380=write380;memset(held380,0,sizeof held380);
 retry380=0;deadline380=NTIME+20000;restore380();
}
static void put380(int c){
 unsigned next=(write380+1)&63;
 if(next!=read380){queue380[write380]=c;__sync_synchronize();write380=next;}
}
static int get380(void){
 u32 irq=IRQ_Disable();int c=0;
 if(phase380==11&&read380!=write380){c=queue380[read380];read380=(read380+1)&63;}
 IRQ_Restore(irq);return c;
}
static s32 recv380(void *arg,void *buf,u16 n){
 if(phase380==11)decode380(buf,n,put380);
 return 0;
}
static s32 lost380(void *arg,struct bte_pcb *pcb,u8 err){
 if(phase380>0)phase380=-6;
 return 0;
}
static s32 data380(void *arg,struct bte_pcb *pcb,u8 err){
 if(phase380==10)phase380=err?-5:11;
 return 0;
}
static s32 ctl380(void *arg,struct bte_pcb *pcb,u8 err){
 if(phase380==8)phase380=err?-5:9;else if(phase380==5&&err)phase380=-3;
 return 0;
}
static int readBond380(unsigned char record[26]){
 FILE *f=fopen(BOND_FILE,"rb");if(!f)return 0;
 int ok=fread(record,1,26,f)==26&&!memcmp(record,"K38A",4)&&fgetc(f)==EOF;
 fclose(f);return ok;
}
static void tick380(void){
 static struct bte_pcb *pcb;
 if(!attempted380&&WPAD_GetStatus()==WPAD_STATE_ENABLED){
  attempted380=1;
  unsigned char r[26];
  if(readBond380(r)){
   memcpy(&addr380,r+4,6);memcpy(bond380,r+10,16);saved380=1;
   reconnect380();
  }
 }
 if(phase380>0&&phase380<11&&NTIME>deadline380){
  int prev=phase380;stop380();phase380=prev<4?-1:prev>=8?-5:prev==5?-3:-4;
 }
 if(phase380==11){retry380=0;misses380=0;}
 if(phase380<0&&phase380!=-7&&saved380==1&&bonded380){
  if(!retry380){
   int cause=phase380;stop380();phase380=cause;
   retry380=NTIME+(misses380<3?3000:15000);
   if(misses380<3)misses380++;
  }else if(NTIME>=retry380&&WPAD_GetStatus()==WPAD_STATE_ENABLED)reconnect380();
 }
 if(phase380==2)next380();
 if(phase380==4){
  if(!pcb)pcb=bte_new();
  if(!pcb){phase380=-3;return;}
  bte_received(pcb,recv380);bte_disconnected(pcb,lost380);
  phase380=5;
  if(bte_connectasync(pcb,&addr380,ctl380))phase380=-3;
 }
 if(phase380==9){
  phase380=10;
  if(bte_connectasync_step2(pcb,data380))phase380=-5;
 }
 if(phase380==11&&bonded380&&!saved380){
  unsigned char r[26]="K38A",check[26];
  memcpy(r+4,&addr380,6);memcpy(r+10,bond380,16);
  saved380=-1;
  FILE *f=fopen(BOND_FILE,"wb");
  if(f){
   size_t n=fwrite(r,1,26,f);
   if(!fclose(f)&&n==26&&readBond380(check)&&!memcmp(r,check,26))saved380=1;
  }
 }
}
