/* libogc checks the host address during asynchronous initialization.
   A screen change must not launch another request or tear down IOS. */
static int wifiPending,wifiError,wifiAttempts;
static uint64_t wifiNext;
extern volatile int pidgeNetStage,pidgeKDRecovery;
static const char *wifiStage(void){
 static const char *stages[]={"Network service","Network service","Link status","Link status","IP service","WiiConnect24","WiiConnect24","WiiConnect24","WiiConnect24","Socket startup","IP address"};
 int s=pidgeNetStage;
 return s>=0&&s<=10?stages[s]:"Network memory";
}
static int wifiFailure(int status){
 wifiPending=0;wifiError=status;
 if(wifiAttempts>=3)return -1;
 if(status!=-EMFILE&&status!=-EAGAIN&&status!=-ETIMEDOUT&&status!=-ENETDOWN)return -1;
 if(status==-EMFILE&&pidgeNetStage==8)pidgeKDRecovery=1;
 wifiNext=NTIME+1500*wifiAttempts;
 return 0;
}
static int wifiPoll(void){
 if(nready)return 1;
 if(!wifiPending){
  if(NTIME<wifiNext)return 0;
  if(!wifiAttempts)pidgeKDRecovery=0;
  pidgeNetStage=-1;
  int rc=net_init_async(NULL,NULL);
  wifiAttempts++;
  if(rc<0&&rc!=-EBUSY)return wifiFailure(rc);
  wifiPending=1;
 }
 int status=net_get_status();
 if(status==-EBUSY)return 0;
 wifiPending=0;wifiError=status;
 if(status>=0){nready=1;return 1;}
 return wifiFailure(status);
}
