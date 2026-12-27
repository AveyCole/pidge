#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include "cJSON.h"
#include "friendroots.h"
static char HOST[180],URL[224];
static int server_file(const char*name){
 FILE*f=fopen(name,"r");if(!f)return 0;
 char*ok=fgets(HOST,sizeof HOST,f);fclose(f);if(!ok)return 0;
 HOST[strcspn(HOST,"\r\n")]=0;
 if(!strchr(HOST,'.')||strlen(HOST)>175||strspn(HOST,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-.")!=strlen(HOST))return 0;
 snprintf(URL,sizeof URL,"https://%s/pidge/console",HOST);
 return 1;
}
static char secret[65],response[131072],status[110]="Connecting...",draft[161],room[96]="plaza",title[64]="Lobby",pending[161],code[16];
static int signup,offset,kx,ky,shift,rooms,sel,typing;
static cJSON *data;
static const char *keys[]={"1234567890","qwertyuiop","asdfghjkl'","zxcvbnm,.?"};
static const char *str(cJSON *j,const char *k){cJSON *v=cJSON_GetObjectItemCaseSensitive(j,k);return cJSON_IsString(v)?v->valuestring:"";}
static int yes(cJSON*j,const char*k){return cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(j,k));}
static cJSON *arr(char *k){return cJSON_GetObjectItemCaseSensitive(data,k);}
static void changeRoom(int step){
 if(*draft||signup||!data)return;
 int i=0;cJSON *f;
 rooms=1;sel=0;
 cJSON_ArrayForEach(f,arr("friends"))if(strcmp(str(f,"status"),"add")){if(!strcmp(room,str(f,"id")))sel=rooms;rooms++;}
 sel=(sel+step+rooms)%rooms;
 strcpy(room,"plaza");strcpy(title,"Lobby");offset=0;
 cJSON_ArrayForEach(f,arr("friends"))if(strcmp(str(f,"status"),"add")&&++i==sel){
  snprintf(room,sizeof room,"%s",str(f,"id"));snprintf(title,sizeof title,"%s",str(f,"name"));break;}
 cJSON_DeleteItemFromObject(data,"messages");strcpy(status,"Loading...");
}
static void input(int ch){
 int n=strlen(draft);
 if(ch==8){if(n)draft[n-1]=0;return;}
 if(n<(signup?16:160)){draft[n]=shift&&ch>='a'&&ch<='z'?ch-32:ch;draft[n+1]=0;}
}
static char* payload(int send){
 cJSON *q=cJSON_CreateObject();
 cJSON_AddStringToObject(q,"op",send?(signup?"rename":"send"):"sync");
 cJSON_AddStringToObject(q,"to",room);
 if(send){strcpy(pending,draft);cJSON_AddStringToObject(q,signup?"name":"text",pending);}
 else if(*draft&&!signup)cJSON_AddBoolToObject(q,"typing",1);
 char*s=cJSON_PrintUnformatted(q);cJSON_Delete(q);return s;
}
static void received(int ok,int send){
 cJSON *j=ok?cJSON_Parse(response):NULL;
 if(!j||*str(j,"error")||(!yes(j,"signup")&&!*str(j,"id"))){
 snprintf(status,sizeof status,"%.96s",j&&*str(j,"error")?str(j,"error"):send?"Send unconfirmed. Check chat before retry.":"Offline. Check Wi-Fi and date. Retrying...");cJSON_Delete(j);return;}
 cJSON_Delete(data);data=j;signup=yes(j,"signup");
 if(send&&!strcmp(pending,draft))draft[0]=0;
 if(signup){snprintf(code,sizeof code,"%s",str(j,"code"));snprintf(status,sizeof status,"%s",*code?"Approve in Pidge Requests":"Enter display name");return;}
 if(yes(j,"typing"))strcpy(status,"Someone is typing...");
 else snprintf(status,sizeof status,"Online as %.45s",str(j,"name"));
 if(send)offset=0;
}
static int count(void){return cJSON_GetArraySize(arr("messages"));}
static cJSON *note(int back){int n=count()-1-offset-back;return n<0?NULL:cJSON_GetArrayItem(arr("messages"),n);}
static void history(int n){offset+=n;if(offset>=count())offset=count()-1;if(offset<0)offset=0;}

