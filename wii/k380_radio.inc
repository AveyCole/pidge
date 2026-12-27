/* Included inside the private libogc HCI translation unit. */
volatile int phase380;
char pin380[7];
struct bd_addr addr380;
static struct bd_addr found380[8];
static int count380,index380,claimed380;
unsigned char bond380[16];
volatile int bonded380;
void restore380(void){claimed380=1;bonded380=1;phase380=4;}
static int mine380(struct bd_addr *a){return claimed380&&!memcmp(a,&addr380,6);}
static err_t (*previous380)(void*,struct hci_pcb*,struct hci_inq_res*,u16_t);
static err_t inquiry380(void *arg,struct hci_pcb *pcb,struct hci_inq_res *r,u16_t result){
 pcb->inq_complete=previous380;
 if(phase380!=1)return ERR_OK;
 for(;r&&count380<8;r=r->next)
  if((r->cod[1]&31)==5&&(r->cod[0]&64))found380[count380++]=r->bdaddr;
 phase380=result?-1:2;
 return ERR_OK;
}
void scan380(void){
 u32 level=IRQ_Disable();
 count380=index380=0;phase380=1;
 if(hci_dev->inq_complete!=inquiry380)previous380=hci_dev->inq_complete;
 if(hci_inquiry(0x9e8b33,4,8,inquiry380)){hci_dev->inq_complete=previous380;phase380=-1;}
 IRQ_Restore(level);
}
void next380(void){
 u32 level=IRQ_Disable();
 if(index380>=count380)phase380=-2;
 else{
  addr380=found380[index380++];phase380=3;
  if(hci_read_remote_name(&addr380))phase380=2;
 }
 IRQ_Restore(level);
}
static int name380(struct bd_addr *a,u8_t *data,int len){
 if(phase380!=3||memcmp(a,&addr380,6))return 0;
 char name[49]={0};
 if(!data[0]&&len>7)memcpy(name,data+7,len>55?48:len-7);
 if(strstr(name,"K380")&&!strstr(name,"K380s")){claimed380=1;phase380=4;}
 else phase380=2;
 return 1;
}
void stop380(void){
 u32 level=IRQ_Disable();
 memset(pin380,0,7);
 phase380=claimed380?-7:0;
 if(claimed380)hci_disconnect(&addr380,0x13);
 IRQ_Restore(level);
}
static int secure380(u8_t *d,int encrypted){
 struct hci_link *l=hci_active_links;
 while(l&&l->connhdl!=(d[1]|(d[2]<<8)))l=l->next;
 if(!l||!mine380(&l->bdaddr))return 0;
 if(d[0]||(encrypted&&d[3]!=1))goto fail;
 if(encrypted){
  if(phase380==7){phase380=8;lp_connect_cfm(&l->bdaddr,1,ERR_OK);}
  return 1;
 }
 if(phase380>=7)return 1;
 if(phase380!=6&&!(phase380==5&&bonded380))goto fail;
 memset(pin380,0,7);
 struct pbuf *cmd=btpbuf_alloc(PBUF_RAW,HCI_SET_CONN_ENCRYPT_PLEN,PBUF_RAM);
 if(!cmd)goto fail;
 cmd=hci_cmd_ass(cmd,HCI_SET_CONN_ENCRYPT_OCF,HCI_LINK_CTRL_OGF,HCI_SET_CONN_ENCRYPT_PLEN);
 ((u16_t*)cmd->payload)[2]=htole16(l->connhdl);
 ((u8_t*)cmd->payload)[6]=1;
 phase380=7;
 physbusif_output(cmd,cmd->tot_len);btpbuf_free(cmd);
 return 1;
fail:
 phase380=-4;memset(pin380,0,7);hci_disconnect(&l->bdaddr,0x13);return 1;
}
