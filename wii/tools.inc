/* Selection only sends a command after the user picks an action. */
typedef struct { const char *name,*action; } Tool;
static const Tool sections[]={
 {"Draw a note","draw"},
 {"Backgrounds","wall"},{"Winks and nudges","react"},{"Status and replies","status"},
 {"Buddy groups and sounds","buddy"},{"Private rooms","room"},{"Text style","style"},
 {"Search and history","search"},{"Photo shortcuts","stamp"},{"Household board","board"},{0}};
static const Tool statusTools[]={{"Set away message","?away"},{"Back online","back"},{"Invisible","invisible on"},{"Show presence","invisible off"},{"Custom auto reply","?reply"},{"Disable auto reply","reply off"},{"Now playing","?playing"},{"Clear song","playing off"},{0}};
static const Tool buddyTools[]={{"Group this buddy","?group"},{"Remove from group","group off"},{"Collapse group","?fold"},{"Expand group","?unfold"},{"All buddy sounds on","sounds on"},{"All buddy sounds off","sounds off"},{"Watch this buddy","watch on"},{"Stop watching buddy","watch off"},{0}};
static const Tool boardTools[]={{"Create or find Household","board"},{"View or edit pinned notes","pins"},{"Pin a note","?pin"},{0}};
static const Tool roomTools[]={{"Create private room","?room"},{"Invite buddy to room","@invite"},{"List members","members"},{"Leave this room","!leave"},{0}};
static const Tool reactTools[]={{"Heart","wink heart"},{"Wave","wink wave"},{"Star","wink star"},{"Nudge","nudge"},{0}};
static const Tool searchTools[]={{"Find text","?find"},{"Date   YYYY MM DD","?date"},{"Older messages","older"},{"Return to live chat","live"},{0}};
static const Tool stampTools[]={{"Name my last photo","?stamp"},{"Send saved shortcut","?use"},{0}};
static const Tool styleTools[]={{"Bold","bold"},{"Italic","italic"},{"Underline","underline"},{"Serif","serif"},{"Monospace","mono"},{"Plum","plum"},{"Forest","forest"},{"Navy","navy"},{"Apply style","apply"},{"Reset style","off"},{0}};
static int chooseTool(const char *title,const Tool *items,int flags){
 int n=0,pos=0;
 while(items[n].name)n++;
 if(!n){strcpy(fnotice,"No matching items here");return -1;}
 while(fbegin()){
  int page=pos/5,first=page*5;
  char text[90];snprintf(text,sizeof text,"%.21s   %d/%d",title,page+1,(n+4)/5);ftext(10,text,1);
  for(int i=0;i<5&&i+first<n;i++){
   int j=i+first,y=43+31*i;
   snprintf(text,sizeof text,"%s%.32s",flags>=0&&j<8&&(flags&(1<<j))?"*  ":"",items[j].name);
   nbox(22,y,276,27,pos==j?4:2,11);bubbleText(34,y+5,text,250);
  }
  ftext(204,n>5?"<    Pages    Back    >":"Back",5);
  int k=fkeys();if(k<0)return -2;
  if(fx>=0&&(k&FB_A)){
   k=0;
   if(fy>=204)k=fx<100&&n>5?FB_LEFT:fx>220&&n>5?FB_RIGHT:FB_B;
   else if(fx>=22&&fx<298&&fy>=43&&fy<198&&(fy-43)%31<27){
    int hit=first+(fy-43)/31;if(hit<n){pos=hit;k=FB_A;}
   }
  }
  if(k&FB_B)return -1;
  if(k&FB_UP)pos=(pos+n-1)%n;
  if(k&FB_DOWN)pos=(pos+1)%n;
  if(k&FB_RIGHT)pos=first+5<n?first+5:0;
  if(k&FB_LEFT)pos=first?first-5:(n-1)/5*5;
  if(k&FB_A)return pos;
 }
 return -2;
}
static int toolSending;
#include "inkpad.inc"
static int waitingNotes;
static char notesRoom[16];
static void toolRequest(const char *cmd){
 char draft[121];strcpy(draft,ftyped);snprintf(ftyped,sizeof ftyped,"%.120s",cmd);
 fsubmit("send",fsel);toolSending=fbusy;strcpy(ftyped,draft);
}
static int notePicker(void){
 Tool notes[25];char labels[24][48],ids[24][10];int done[24],n=0;
 cJSON *rows=cJSON_GetObjectItemCaseSensitive(fdata,"messages");
 for(int i=0;i<cJSON_GetArraySize(rows)&&n<24;i++){
  cJSON *m=cJSON_GetArrayItem(rows,i);const char *s=fstr(m,"text");
  if(strcmp(fstr(m,"kind"),"notice")||(*s!='[')||!s[1]||s[2]!=']')continue;
  int j=3;while(s[j]>='0'&&s[j]<='9'&&j<11)j++;
  if(j==3||s[j]!=' ')continue;
  memcpy(ids[n],s+3,j-3);ids[n][j-3]=0;done[n]=(s[1]=='x');
  snprintf(labels[n],48,"%s%.35s",done[n]?"Done: ":"",s+j+1);
  notes[n]=(Tool){labels[n],ids[n]};n++;
 }
 if(!n){strcpy(fnotice,"No notes. Use Pin a note to add one.");return -1;}
 notes[n]=(Tool){0};
 for(;;){
  int choice=chooseTool("Pinned notes",notes,-1);if(choice<0)return choice;
  Tool actions[]={{done[choice]?"Reopen note":"Mark done",done[choice]?"reopen":"done"},{"Remove note","unpin"},{0}};
  int which=chooseTool(labels[choice],actions,-1);if(which==-2)return -2;if(which<0)continue;
  if(which==1){Tool confirm[]={{"Cancel",""},{"Remove note",""},{0}};int answer=chooseTool("Remove this note?",confirm,-1);if(answer==-2)return -2;if(answer!=1)continue;}
  char cmd[48];snprintf(cmd,sizeof cmd,"!%s %s",actions[which].action,ids[choice]);toolRequest(cmd);return 1;
 }
}
static void friendlyTools(cJSON *data){
 cJSON *rows=cJSON_GetObjectItemCaseSensitive(data,"messages");
 for(int i=0;i<cJSON_GetArraySize(rows);i++){
  cJSON *m=cJSON_GetArrayItem(rows,i);if(strcmp(fstr(m,"kind"),"notice"))continue;
  const char *s=fstr(m,"text"),*line=NULL;
  if(!strncmp(s,"History",7))line="History. Use Search and history to go live.";
  else if(!strncmp(s,"Open #",6))line="Open the room from Buddies to invite friends.";
  else if(!strncmp(s,"Empty board",11))line="No notes yet. Choose Pin a note.";
  else if(!strncmp(s,"Open a private",14))line="Open a private room or create Household first.";
  else if(!strncmp(s,"Board full",10))line="Board full. Remove an old note first.";
  else if(!strncmp(s,"Saved. Send",11))line="Saved. Open Photo shortcuts to send it.";
  else if(!strncmp(s,"Choose a short shortcut",23))line="Use letters, numbers and underscores only.";
  else if(!strncmp(s,"Use /date",9))line="Enter year month day, for example 2026 12 27";
  if(line)cJSON_SetValuestring(cJSON_GetObjectItemCaseSensitive(m,"text"),line);
 }
}
static int runTools(void){
 static Tool list[65];static char labels[64][48];
 int flags=0;
 for(;;){
  int s=chooseTool("Messenger tools",sections,-1);
  if(s<0)return s;
  if(s==0)return inkPad();
  s--;
  const Tool *pages[]={NULL,reactTools,statusTools,buddyTools,roomTools,styleTools,searchTools,stampTools,boardTools};
  Tool wall[12]={{"Choose chat photo","@photo"},{"Mint","wall mint"},{"Peach","wall peach"},{"Sky","wall sky"},{"Lilac","wall lilac"},{"Default background","wall off"}};
  int count=6;
  if(cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(fdata,"offered")))wall[count++]=(Tool){"Use shared photo","followwall"};
  if(cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(fdata,"owner"))){
   wall[count++]=(Tool){"Offer my photo to chat","@offer"};
   wall[count++]=(Tool){"Stop sharing","!unsharewall"};
  }
  const Tool *items=s?pages[s]:wall;
  int i;
  while(1){
   i=chooseTool(sections[s+1].name,items,s==5?flags:-1);
   if(s!=5||i<0||i>=8)break;
   if(i>=3&&i<=4)flags&=~(24&~(1<<i));
   if(i>=5)flags&=~(224&~(1<<i));
   flags^=1<<i;
  }
  if(i==-2)return -2;if(i<0)continue;
  const char *cmd=items[i].action;
  char out[121]={0};
  if((s==8&&i>0&&*fsel!='g')||(s==4&&i>0&&*fsel!='g')){
   strcpy(fnotice,"Open a private room in Buddies first.");return -1;
  }
  if(*cmd=='@'){
   int invite=!strcmp(cmd,"@invite"),offer=!strcmp(cmd,"@offer"),n=0;
   cJSON *arr=cJSON_GetObjectItemCaseSensitive(fdata,invite?"friends":"messages");
   for(int a=cJSON_GetArraySize(arr)-1;a>=0&&n<64;a--){
    cJSON *m=cJSON_GetArrayItem(arr,a);
    const char *v=fstr(m,invite?"id":"image");
    if(invite?(!*v||!strcmp(fstr(m,"status"),"room")||!strcmp(fstr(m,"status"),"add")):strlen(v)!=32)continue;
    if(offer&&!cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(m,"own")))continue;
    const char *name=fstr(m,invite?"name":"filename");
    snprintf(labels[n],48,"%d. %.28s",n+1,*name?name:fstr(m,"text"));
    list[n]=(Tool){labels[n],invite?name:v};n++;
   }
   list[n]=(Tool){0};
   int choice=chooseTool(invite?"Invite buddy":"Photos - newest first",list,-1);
   if(!n)return -1;if(choice==-2)return -2;if(choice<0)continue;
   snprintf(out,sizeof out,"!%s %.80s",invite?"invitebuddy":offer?"sharewall":"paper",list[choice].action);
   if(offer||invite){
    Tool check[]={{"Cancel",""},{offer?"Offer to this chat":"Invite with chat history",""},{0}};
    int ok=chooseTool("Confirm",check,-1);if(ok==-2)return -2;if(ok!=1)continue;
   }
  }else if(*cmd=='?'){
   char draft[121];strcpy(draft,ftyped);ftyped[0]=0;toolPrompt=items[i].name;
   int done=fkeyboard(3);toolPrompt=NULL;
   if(!strcmp(cmd,"?date"))for(char *p=ftyped;*p;p++)if(*p==' '||*p=='.')*p='-';
   if(done>0&&*ftyped)snprintf(out,sizeof out,"!%s %.60s",cmd+1,ftyped);
   strcpy(ftyped,draft);if(done<0)return -2;if(!*out)continue;
  }else if(s==5){
   strcpy(out,"!style");
   if(i==9||!flags)strcat(out," off");
   else for(int j=0;j<8;j++)if(flags&(1<<j)){strcat(out," ");strcat(out,items[j].action);}
  }else{
   if(*cmd=='!'){
    Tool check[]={{"Cancel",""},{items[i].name,""},{0}};
    int ok=chooseTool("Confirm",check,-1);if(ok==-2)return -2;if(ok!=1)continue;cmd++;
   }
   snprintf(out,sizeof out,"!%s",cmd);
  }
  toolRequest(out);
  if(fbusy&&!strcmp(out,"!pins")){waitingNotes=1;snprintf(notesRoom,sizeof notesRoom,"%s",fsel);}
  return 1;
 }
}
