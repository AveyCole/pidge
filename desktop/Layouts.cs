using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;
using System.Linq;
using System.Collections.Generic;
partial class Pidge {
 bool custom {get{return studio&&key!="";}}
 Color line {get{return Hex(night?0x414953:fern?0x91a58f:0xe1d3df);}}
 Color dim {get{return Hex(night?0xbcc4cd:fern?0x647462:0x79677f);}}
 Color field {get{return night?side:fern?paper:side;}}
 int topBar {get{return fern?35:night?58:68;}}
 ContextMenuStrip settingsMenu;
 Button lobbyBtn,addBtn,attachBtn,nudgeBtn,sendBtn;
 Control mark,word;
 class Input:TextBox {
  public string Hint;
  public Color HintColor;
  protected override void WndProc(ref Message m){
   base.WndProc(ref m);
   if((m.Msg!=15&&m.Msg!=792)||Hint==null||TextLength!=0||!IsHandleCreated)return;
   using(var g=m.Msg==792&&m.WParam!=IntPtr.Zero?Graphics.FromHdc(m.WParam):CreateGraphics())
    txt(g,Hint,Font,HintColor,Box(2,0,Width-3,Height),false);
  }
 }
 readonly Dictionary<string,int> lastByRoom=new Dictionary<string,int>();
 readonly Dictionary<string,int> notices=new Dictionary<string,int>();
 void countIncoming(R state){
  if(state.latest==null)return;
  foreach(var kv in state.latest){
   int prev,count;
   if(kv.Key==room)notices.Remove(room);
   else if(lastByRoom.TryGetValue(kv.Key,out prev)&&kv.Value>prev){
    notices.TryGetValue(kv.Key,out count);notices[kv.Key]=count+1;
   }
   lastByRoom[kv.Key]=kv.Value;
  }
 }
 
 readonly Dictionary<Control,Func<int,int,Rectangle>> slots=new Dictionary<Control,Func<int,int,Rectangle>>();
 static Rectangle Box(int x,int y,int w,int h){return new Rectangle(x,y,w,h);}
 void slot(Control c,Func<int,int,Rectangle> pos){slots[c]=pos;}
 Button tool(string s,Action click,Func<int,int,Rectangle> pos){
  var c=button(s,0,0,50,click);c.AccessibleName=s;slot(c,pos);return c;
 }
 ContextMenuStrip pop(Control c,params string[] options){
  var m=new ContextMenuStrip{Font=Font};
  foreach(var item in options){var a=item;m.Items.Add(a,null,(s,e)=>{
    switch(a){
    case "Profile":profile();break;
    case "Settings":settingsMenu.Show(c,0,c.Height);break;
    case "Requests":approve();break;
    case "Find a buddy":if(fern)displayBuddies();search.Focus();break;
    case "Add selected buddy":addBtn.PerformClick();break;case "Buddy window":displayBuddies();break;
    case "Lobby":change("plaza");break;
    case "Cut":entry.Cut();break;case "Copy":entry.Copy();break;case "Paste":entry.Paste();break;
    case "Select all":entry.SelectAll();break;
    default:entry.SelectedText=a;entry.Focus();break;
    }
  });}
  // WinForms still reparents the dropdown after Closed. Dispose on the next UI turn.
  m.Closed+=(s,e)=>{
   if(IsHandleCreated&&!Disposing&&!IsDisposed)
    BeginInvoke((Action)(()=>m.Dispose()));
  };
  m.Show(c,0,c.Height);return m;
 }
 void peopleMenu(){if(fern){pop(review,"Buddy window","Requests","Find a buddy","Profile","Lobby");return;}pop(review,"Requests","Find a buddy","Add selected buddy","Profile","Lobby");}
 void toggleSize(){
  if(full){fullscreen();return;}
  MaximizedBounds=Screen.FromControl(this).WorkingArea;
  WindowState=WindowState==FormWindowState.Maximized?FormWindowState.Normal:FormWindowState.Maximized;
 }
 protected override void WndProc(ref Message m){
  base.WndProc(ref m);
  if(m.Msg!=132||!custom||full||m.Result.ToInt64()!=1)return;
  Point pt=PointToClient(new Point(unchecked((int)m.LParam.ToInt64())));
  bool l=pt.X<6,r=pt.X>=Width-6,t=pt.Y<5,d=pt.Y>=Height-6;
  int hit=WindowState==FormWindowState.Maximized?1:t?(l?13:r?14:12):d?(l?16:r?17:15):l?10:r?11:1;
  m.Result=(IntPtr)(hit==1&&pt.Y<topBar?2:hit);
 }
 void frame(){
  if(full)return;
  var state=WindowState;
  bool firstOpen=FormBorderStyle==FormBorderStyle.FixedSingle;
  if(!firstOpen&&custom==(FormBorderStyle==FormBorderStyle.None))return;
  if(state==FormWindowState.Maximized)WindowState=FormWindowState.Normal;
  MinimumSize=Size.Empty;Region=null;
  FormBorderStyle=custom?FormBorderStyle.None:FormBorderStyle.Sizable;
  MaximizeBox=true;
  MinimumSize=custom?new Size(720,520):SizeFromClientSize(new Size(854,565));
  if(firstOpen){ClientSize=custom?new Size(fern?720:976,fern?630:674):new Size(854,565);CenterToScreen();}
  MaximizedBounds=custom?Screen.FromControl(this).WorkingArea:Rectangle.Empty;
  if(state==FormWindowState.Maximized)WindowState=state;
 }
 void backdrop(Graphics g){
  int w=ClientSize.Width,h=ClientSize.Height;
  g.Clear(fern?Hex(0xe5eddb):paper);
  using(var brush=new SolidBrush(bar))g.FillRectangle(brush,0,0,w,topBar);
  using(var p=new Pen(line)){
   if(fern){using(var b=new SolidBrush(Hex(0x396451)))g.FillRectangle(b,4,4,w-8,30);
    g.DrawRectangle(p,0,0,w-1,h-1);g.DrawRectangle(p,9,118,w-19,h-263);g.DrawRectangle(p,9,h-111,w-19,79);return;}
   int edge=night?w-224:247;
   using(var b=new SolidBrush(side))g.FillRectangle(b,night?edge:0,topBar,night?224:247,h);
   g.DrawLine(p,edge,topBar,edge,h);g.DrawLine(p,0,topBar,w,topBar);
   g.DrawLine(p,night?0:edge,night?116:142,night?edge:w,night?116:142);
   g.DrawLine(p,night?edge+15:15,h-77,night?w-15:231,h-77);
  }
 }
 static void txt(Graphics g,string s,Font f,Color c,Rectangle r,bool center=false){
  TextRenderer.DrawText(g,s,f,r,c,TextFormatFlags.NoPadding|TextFormatFlags.NoPrefix|TextFormatFlags.EndEllipsis|TextFormatFlags.SingleLine|TextFormatFlags.VerticalCenter|(center?TextFormatFlags.HorizontalCenter:0));
 }
 void avatar(Graphics g,R p,int x,int y,int size,Color bg){
  if(p==null||data==null)return;
  Bitmap img;if(!portraits.TryGetValue(p.avatar??"",out img))portraits[p.avatar??""]=img=portrait(p.avatar);
  int i=Math.Max(0,Array.FindIndex(data.people,q=>q.id==p.id&&q.id!=data.id));
  int tint=p.id==data.id?0xffd78e:new[]{0xf2b2c6,0xb8e2cf,0xcee0ff,0xfac59a,0xdac4fa}[(i+(data.people[0].id==data.id?4:0))%5];
  var rect=Box(x,y,size,size);
  using(var path=Curve(rect,night?5:size/2)){
   if(img!=null){using(var b=new TextureBrush(img)){b.TranslateTransform(x,y);b.ScaleTransform(size/36f,size/36f);g.FillPath(b,path);}}
   else{using(var b=new SolidBrush(Hex(tint)))g.FillPath(b,path);
    using(var f=face(logoIndex,night?10:12))txt(g,String.IsNullOrEmpty(p.name)?"?":System.Globalization.StringInfo.GetNextTextElement(p.name).ToUpperInvariant(),f,Hex(0x462438),rect,true);}
  }
  using(var b=new SolidBrush(bg))g.FillEllipse(b,x+size-12,y+size-13,13,13);
  using(var b=new SolidBrush(Hex(p.status=="away"?0xe9a73d:p.status=="online"?0x31b881:0x96939c)))g.FillEllipse(b,x+size-10,y+size-11,9,9);
 }
 void person(Graphics g,R u,Rectangle r,bool selected){
  if(u==null)return;g.SmoothingMode=SmoothingMode.AntiAlias;
  var bg=fern?paper:side;
  if(selected){bg=night?paper:fern?Hex(0xdbe7cf):bar;Fill(g,r,fern?0:10,bg);}
  int x=r.X+(fern?22:night?0:10),y=r.Y+r.Height/2;
  string status=String.IsNullOrEmpty(u.away)?u.status:u.away;
  if(fern){
    using(var b=new SolidBrush(u.status=="online"?Color.SeaGreen:u.status=="away"?Color.Orange:Color.Gray))g.FillEllipse(b,x,y-7,10,10);
    txt(g,u.name,Font,ink,Box(x+18,y-(String.IsNullOrEmpty(u.away)?12:19),r.Width-45,20));
    if(!String.IsNullOrEmpty(u.away))using(var f=face(7,10))txt(g,u.away,f,dim,Box(x+18,y,r.Width-45,18));return;
  }
  avatar(g,u,x,y-(night?15:18),night?30:36,bg);x+=night?41:48;
  int count;bool unread=notices.TryGetValue(u.id,out count);
  if(unread){
   var badge=Box(r.Right-31,y-10,25,21);Fill(g,badge,10,blue);
   using(var f=face(bodyIndex,9))txt(g,count>99?"99+":count.ToString(),f,night?side:Color.White,badge,true);
  }
  txt(g,u.name,Font,ink,Box(x,y-19,r.Right-x-(unread?35:6),20));
  using(var f=face(bodyIndex,9.5f))txt(g,String.IsNullOrEmpty(status)?"":Char.ToUpper(status[0])+status.Substring(1),f,dim,Box(x,y+2,r.Right-x-6,18));
 }
 void layoutStudio(){
  mark=Controls.OfType<LogoButton>().First();word=Controls.OfType<Label>().First(c=>c.Text=="Pidge");
  var buttons=Controls.OfType<ActionButton>().Concat(fern?buddyWindow.Controls.OfType<ActionButton>():Enumerable.Empty<ActionButton>()).ToArray();
  lobbyBtn=buttons.First(c=>c.Text=="Lobby");addBtn=buttons.First(c=>c.Text=="Add selected buddy");
  attachBtn=buttons.First(c=>c.Text=="Attach");nudgeBtn=buttons.First(c=>c.Text=="Nudge");sendBtn=buttons.First(c=>c.Text=="Send");
  mark.AccessibleName="Settings";
  slot(mark,(w,h)=>fern?Box(10,9,20,20):night?Box(20,12,34,34):Box(22,15,38,38));
  slot(word,(w,h)=>fern?Box(36,6,240,26):night?Box(63,6,122,46):Box(67,13,132,47));
  word.ForeColor=fern?Color.White:night?blue:ink;
  if(plum)word.Font=face(6,22.5f);
  if(fern){word.Font=Font;word.Text=heading.Text+" — Pidge";heading.TextChanged+=(s,e)=>word.Text=heading.Text+" — Pidge";}
  tool("Minimize",()=>WindowState=FormWindowState.Minimized,(w,h)=>Box(w-(fern?86:136),fern?7:topBar/2-16,fern?24:40,fern?24:32));
  tool("Maximize",toggleSize,(w,h)=>Box(w-(fern?59:95),fern?7:topBar/2-16,fern?24:40,fern?24:32));
  tool("Close",Close,(w,h)=>Box(w-(fern?32:54),fern?7:topBar/2-16,fern?24:40,fern?24:32));
  heading.ForeColor=ink;heading.BackColor=online.BackColor=fern?Hex(0xe5eddb):paper;online.ForeColor=dim;
  online.Font=face(night?10:7,9.5f);pals.BackColor=fern?paper:side;
  slot(heading,(w,h)=>fern?Box(50,61,w-100,32):night?Box(62,66,w-464,38):Box(313,81,w-379,32));
  online.BringToFront();
  slot(online,(w,h)=>fern?Box(48,92,w-96,22):night?Box(w-400,75,110,20):Box(313,112,w-379,20));
  slot(log,(w,h)=>fern?Box(10,119,w-20,h-264):night?Box(0,117,w-225,h-195):Box(248,143,w-248,h-215));
  slot(info,(w,h)=>Box(fern?12:night?20:269,h-(fern?29:18),w-340,18));
  info.Font=face(bodyIndex,9);info.ForeColor=dim;info.BackColor=heading.BackColor;
  info.Visible=false; info.TextChanged+=(s,e)=>{info.Visible=info.Text!=""&&!info.Text.StartsWith("Signed in as ");if(info.Visible)arrange();};
  var find=search.Parent;find.BackColor=night?side:paper;search.BackColor=find.BackColor;
  search.SetBounds(44,12,fern?172:night?107:161,22);
  var hint=find.Controls.OfType<Label>().First();hint.Bounds=Box(44,0,150,43);hint.Text="Find a buddy…";hint.BackColor=find.BackColor;hint.ForeColor=dim;hint.Visible=false;search.Font=face(bodyIndex,10);
  ((Input)search).Hint="Find a buddy…";((Input)search).HintColor=dim;
  search.Top=(43-search.PreferredHeight)/2;
  find.Paint+=(s,e)=>{var g=e.Graphics;g.SmoothingMode=SmoothingMode.AntiAlias;
   using(var p=new Pen(dim,1.5f)){g.DrawEllipse(p,15,14,11,11);g.DrawLine(p,24,23,30,29);}
   using(var pen=new Pen(line))using(var path=Curve(Box(1,1,find.Width-3,find.Height-3),plum?13:1)){
    if(night)g.DrawLine(pen,0,42,find.Width,42);else g.DrawPath(pen,path);}
  };
  slot(find,(w,h)=>night?Box(w-209,69,155,43):Box(15,86,216,43));
  slot(pals,(w,h)=>night?Box(w-209,120,194,h-202):Box(15,244,216,h-325));
  slot(lobbyBtn,(w,h)=>Box(15,145,216,44));
  slot(profileButton,(w,h)=>night?Box(w-209,h-73,194,66):Box(15,h-73,216,66));
  addBtn.BringToFront();
  slot(addBtn,(w,h)=>night?Box(w-46,78,34,27):Box(193,204,38,36));
  slot(review,(w,h)=>fern?Box(165,36,86,27):night?Box(12,66,44,38):Box(259,84,44,38));
  if(!fern)tool("More",()=>settingsMenu.Show(heading,heading.Width-120,heading.Height),(w,h)=>Box(w-(night?281:57),night?66:84,44,38));
  if(plum){var tag=label("B U D D I E S",25,208,130,26);tag.Font=face(7,9);slot(tag,(w,h)=>Box(25,208,130,26));}
  if(night){
   lobbyBtn.Visible=false;
   for(int i=0;i<3;i++){int n=i;slot(roomTabs[i],(w,h)=>Box(185+n*105,10,102,48));}
   tool("New chat",()=>search.Focus(),(w,h)=>Box(502,10,40,48));
  }
  slot(composer,(w,h)=>fern?Box(10,h-110,w-20,78):night?Box(20,h-72,w-370,53):Box(269,h-72,w-403,54));
  slot(sendBtn,(w,h)=>fern?Box(w-106,h-97,82,52):night?Box(w-344,h-72,100,53):Box(w-122,h-72,100,54));
  composer.BackColor=entry.BackColor=field;
  composer.Paint+=(s,e)=>{if(!fern){var g=e.Graphics;g.SmoothingMode=SmoothingMode.AntiAlias;using(var path=Curve(Box(0,0,composer.Width-1,composer.Height-1),night?5:16))using(var p=new Pen(line))g.DrawPath(p,path);}};
  var rail=composer.Controls.OfType<DraftRail>().First();rail.Visible=false;
  entry.Anchor=AnchorStyles.Left|AnchorStyles.Top;
  ((Input)entry).Hint="Write a message…";((Input)entry).HintColor=dim;
  entry.TextChanged+=(s,e)=>{fitEntry();entry.Invalidate();};
  entry.KeyUp+=(s,e)=>fitEntry();composer.Resize+=(s,e)=>fitEntry();
  var smile=tool("Smileys",()=>pop(entry,":)",":D",";)","<3","♥","★","🐦","😂","👍"),(w,h)=>Box(123,h-143,79,31));
  if(!fern){
   foreach(var btn in new[]{attachBtn,nudgeBtn,smile}){composer.Controls.Add(btn);btn.BackColor=field;}
  }else{
   slot(attachBtn,(w,h)=>Box(204,h-143,88,31));slot(nudgeBtn,(w,h)=>Box(294,h-143,82,31));
   composer.Controls.Add(sendBtn);sendBtn.BringToFront();
   tool("Chat",()=>settingsMenu.Show(mark,0,24),(w,h)=>Box(8,36,46,27));
   tool("Edit",()=>pop(entry,"Cut","Copy","Paste","Select all"),(w,h)=>Box(55,36,46,27));
   tool("View",()=>settingsMenu.Show(mark,0,24),(w,h)=>Box(102,36,55,27));
   for(int i=0;i<3;i++){int n=i;tool(new[]{"B","I","U"}[i],()=>{if(entry.TextLength>0){info.Text="Finish your draft first.";return;}entry.Text="/style "+new[]{"bold","italic","underline"}[n];entry.Focus();},(w,h)=>Box(11+n*35,h-143,32,31));}
   fernWindow();
  }
  fitEntry();
 }
 void fitEntry(){
  if(entry.IsDisposed||composer.IsDisposed||!custom)return;
  int w=composer.Width,h=composer.Height;
  entry.Bounds=fern?Box(11,10,w-123,h-20):Box(47,15,w-126,24);
  if(!fern&&entry.GetLineFromCharIndex(entry.TextLength)>0)entry.Bounds=Box(47,6,w-126,42);
  if(fern)sendBtn.Bounds=Box(w-96,13,82,52);
  if(!fern)foreach(Button b in composer.Controls.OfType<Button>())b.Bounds=Box(b==attachBtn?6:b==nudgeBtn?w-42:w-74,7,33,39);
 }
 void fernWindow(){
  var f=buddyWindow;f.FormBorderStyle=FormBorderStyle.None;f.ClientSize=new Size(246,627);f.BackColor=Hex(0xe5eddb);
  f.Paint+=(s,e)=>{using(var b=new SolidBrush(Hex(0x396451)))e.Graphics.FillRectangle(b,4,4,238,30);e.Graphics.DrawRectangle(Pens.DarkSlateGray,0,0,245,626);};
  var cap=new Label{Text="  Pidge",BackColor=Hex(0x396451),ForeColor=Color.White,Bounds=Box(8,6,153,24),TextAlign=ContentAlignment.MiddleLeft};
  f.Controls.Add(cap);Point start=Point.Empty;cap.MouseDown+=(s,e)=>start=e.Location;cap.MouseMove+=(s,e)=>{if(e.Button==MouseButtons.Left)f.Location=new Point(f.Left+e.X-start.X,f.Top+e.Y-start.Y);};
  Action<string,int,int,int,int,Action> add=(s,x,y,w,h,a)=>{var b=button(s,0,0,50,a);f.Controls.Add(b);b.Bounds=Box(x,y,w,h);};
  add("×",214,7,24,23,()=>f.Hide());add("−",185,7,24,23,()=>f.WindowState=FormWindowState.Minimized);
  add("File",7,36,51,27,()=>settingsMenu.Show(cap,0,26));add("Buddies",62,36,86,27,peopleMenu);
  add("Help",149,36,60,27,()=>{if(entry.TextLength==0){entry.Text="/help";entry.Focus();}});
  var bird=pigeon();f.Controls.Add(bird);bird.Bounds=Box(13,69,50,50);bird.Click+=(s,e)=>settingsMenu.Show(bird,0,50);
  var title=new Label{Text="Pidge",Font=face(6,25),ForeColor=ink,Bounds=Box(72,72,166,48)};f.Controls.Add(title);title.Disposed+=(s,e)=>title.Font.Dispose();
  search.Parent.Bounds=Box(10,132,226,43);
  lobbyBtn.Bounds=Box(10,181,226,32);pals.Anchor=AnchorStyles.Left|AnchorStyles.Top;pals.Bounds=Box(10,213,226,334);
  addBtn.Bounds=Box(10,555,110,32);profileButton.Bounds=Box(126,555,110,32);
  add("Presence",9,590,225,31,profile);
  buddyToggle.Visible=false;
 }
 void paintAction(Button c,Graphics g){
  g.SmoothingMode=SmoothingMode.AntiAlias;
  int w=c.Width,h=c.Height;var rect=Box(0,0,w-1,h-1);
  string s=c.Text;
  bool hot=c.Enabled&&c.ClientRectangle.Contains(c.PointToClient(Cursor.Position));
  bool tab=roomTabs.Contains(c),active=c==sendBtn||c==lobbyBtn&&room=="plaza"||tab&&(string)c.Tag==room;
  var fg=active&&!fern?(night?side:Color.White):ink;
  if(c==profileButton&&!fern||s=="Presence"){
   if(data!=null)person(g,data.people.FirstOrDefault(q=>q.id==data.id),rect,hot);return;}
  if(fern&&(c==addBtn||c==profileButton||c==sendBtn||c.Top==7||c.Top<8)){
   Fill(g,rect,3,Hex(0xeff4e7));g.DrawRectangle(Pens.DarkSlateGray,rect);g.DrawLine(Pens.White,2,1,w-2,1);
  }else if(active||hot||tab)Fill(g,rect,plum?c==sendBtn?16:12:3,active?(fern?Hex(0xdbe7cf):blue):night?paper:plum?bar:side);
  if(c==review)s=fern?"People":"Members";
  if(c==addBtn)s=fern?"Add buddy":"+";
  if(c==attachBtn&&fern)s="Send file";
  if(tab&&c.Tag!=null&&notices.ContainsKey((string)c.Tag)){
   txt(g,s,c.Font,fg,Box(7,0,w-32,h),true);
   using(var f=face(10,9))txt(g,notices[(string)c.Tag].ToString(),f,blue,Box(w-24,3,21,21),true);return;
  }
  if(s=="New chat")s="+";
  if(s=="Minimize")s="−";if(s=="Maximize")s="□";if(s=="Close")s="×";
  if(s=="More")s="•••";
  int x=w/2,y=h/2;
  using(var p=new Pen(fg,1.55f)){
   p.StartCap=p.EndCap=LineCap.Round;
   if(s=="Members"){
    g.DrawEllipse(p,x-7,y-8,6,6);g.DrawArc(p,x-12,y+1,16,12,180,180);g.DrawArc(p,x-1,y-8,7,6,-70,140);g.DrawArc(p,x-2,y+1,12,11,-75,75);
    if(data!=null&&data.pending!=null&&data.pending.Length>0)g.FillEllipse(Brushes.Crimson,x+7,y-10,7,7);return;
   }
   if(c==lobbyBtn&&!fern){g.DrawLines(p,new[]{new Point(13,y-7),new Point(26,y-7),new Point(26,y+4),new Point(18,y+4),new Point(13,y+8),new Point(13,y-7)});g.DrawLine(p,17,y-3,22,y-3);g.DrawLine(p,17,y,20,y);txt(g,"Lobby",Font,fg,Box(41,0,130,h));return;}
   if(!fern&&s=="Smileys"){g.DrawEllipse(p,x-8,y-8,16,16);g.DrawArc(p,x-4,y-3,8,7,15,150);g.DrawLine(p,x-3,y-3,x-3,y-2);g.DrawLine(p,x+3,y-3,x+3,y-2);return;}
   if(!fern&&s=="Nudge"){g.TranslateTransform(x,y);g.DrawPolygon(p,new[]{new Point(2,-8),new Point(-6,1),new Point(-1,1),new Point(-2,8),new Point(6,-2),new Point(1,-2)});return;}
   if(!fern&&s=="Attach"){g.TranslateTransform(x,y);g.RotateTransform(43);g.DrawArc(p,-5,-10,10,10,180,180);g.DrawLine(p,-5,-5,-5,6);g.DrawLine(p,5,-5,5,5);g.DrawArc(p,-5,2,8,8,0,180);g.DrawLine(p,3,6,3,-4);g.DrawArc(p,-2,-6,5,5,180,180);g.DrawLine(p,-2,-4,-2,5);return;}
   if(c==sendBtn&&!fern){txt(g,"Send",Font,fg,Box(16,0,51,h));g.DrawLine(p,w-33,y,w-21,y);g.DrawLine(p,w-21,y,w-26,y-5);g.DrawLine(p,w-21,y,w-26,y+5);return;}
  }
  if(s=="+")using(var f=face(bodyIndex,19))txt(g,s,f,fg,rect,true);
  else txt(g,s,c.Font,fg,rect,true);
 }
}
