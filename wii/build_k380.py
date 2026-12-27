"""Use an app-local HCI build so WPAD and the K380 share the Wii radio."""
from pathlib import Path
import hashlib,tarfile
root=Path(__file__).resolve().parent
archive=Path('G:/Codex/Cache/Pidge/ogc.tar.gz')
if hashlib.sha256(archive.read_bytes()).hexdigest().upper()!='D7B106DD1DCEBE78E30A56700E6DC06E8D7CE932432C254D0D3638FA394B9962':
 raise RuntimeError('Expected devkitPro/libogc v3.2.1 from https://codeload.github.com/devkitPro/libogc/tar.gz/refs/tags/v3.2.1')
inc=Path("bt380")
inc.mkdir(exist_ok=True)
with tarfile.open(archive) as t:
 for m in t:
  if m.name.startswith('libogc-3.2.1/lwbt/') and m.name.endswith('.h'):
   (inc/Path(m.name).name).write_bytes(t.extractfile(m).read())
 s=t.extractfile('libogc-3.2.1/lwbt/hci.c').read().decode('latin1')
 Path('Bluetooth-License.txt').write_bytes(s[:s.index('*/')+2].encode('latin1')+b'\n'+t.extractfile('libogc-3.2.1/LICENSE').read())
def before(a,b):
 global s
 assert s.count(a)==1,a
 s=s.replace(a,b+'\n\t\t\t'+a)
before('static void hci_conn_request_evt(struct pbuf *p)\n{','#include "wii/k380_radio.inc"')
before('lp_connect_cfm(&(link->bdaddr),','if(mine380(&link->bdaddr)){if(phase380==5&&bonded380&&hci_auth_req(&link->bdaddr))phase380=-4;}else')
before('HCI_EVENT_REMOTE_NAME_REQ_COMPLETE(hci_dev','if(name380(bdaddr,p->payload,evthdr->len))break;')
before('HCI_EVENT_LINK_KEY_REQ(hci_dev','if(mine380(bdaddr)){if(bonded380&&phase380==5)hci_link_key_req_reply(bdaddr,bond380);else hci_link_key_req_neg_reply(bdaddr);break;}')
before('HCI_EVENT_LINK_KEY_NOT(hci_dev','if(mine380(bdaddr)){if(phase380==6&&evthdr->len>=22){memcpy(bond380,((u8_t*)p->payload)+6,16);bonded380=1;}break;}')
before('HCI_EVENT_PIN_REQ(hci_dev','if(mine380(bdaddr)){if(phase380==5&&!bonded380){phase380=6;hci_pin_code_request_reply(bdaddr,6,(u8_t*)pin380);}else hci_pin_code_request_neg_reply(bdaddr);break;}')
before('lp_disconnect_ind(&(link->bdaddr),','if(mine380(&link->bdaddr)&&phase380>0)phase380=-6;')
for event,i in [('AUTH_COMPLETE',0),('ENCRYPTION_CHANGE',1)]:
 a='case HCI_'+event+':'
 assert s.count(a)==1
 s=s.replace(a,a+f'\n if(evthdr->len>={3+i}&&secure380(p->payload,{i}))break;')
Path('pidge_hci.c').write_bytes(s.encode('latin1'))

# Build a local variant of the matching network library. Leave the SDK intact.
with tarfile.open(archive) as t:
 net=t.extractfile('libogc-3.2.1/libogc/network_wii.c').read().decode('latin1')
 (inc/'ogc_sockets').mkdir(exist_ok=True)
 (inc/'ogc_sockets/soc.h').write_bytes(t.extractfile('libogc-3.2.1/libogc/ogc_sockets/soc.h').read())
def change(old,new):
 global net
 assert net.count(old)==1,old
 net=net.replace(old,new)
change('#define MAX_IP_RETRIES','/* Modified for Pidge: expose startup progress and recover from KD -33. */\nvolatile int pidgeNetStage, pidgeKDRecovery;\n#define MAX_IP_RETRIES')
change('switch (data->state) {','if(data->state<=10)pidgeNetStage=data->state;\n switch (data->state) {')
# Restrict the fallback to KD's response buffer. IOS failures still abort.
change('if(result==-29 && --data->retries)', 'if(result==-33 && pidgeKDRecovery)result=0;\n if(result==-29 && --data->retries)')
# GETHOSTID returns the IP in a signed integer. Only small negatives are errors.
change('case 10: // done, check result','case 10: // done, check result\n if(result<0 && result>=-127)result=0;')
Path('pidge_net.c').write_bytes(net.encode('latin1'))
