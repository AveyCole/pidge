using System;using System.IO;using System.Drawing;using System.Windows.Forms;using System.Linq;using System.Net.Http;using System.Text;using System.Web.Script.Serialization;using System.Security.Cryptography;using System.Threading.Tasks;using System.Collections.Generic;
public class R{
 public string paper; public bool offered;public string group,style,wall; public R[] changes; public bool online,history,folded;public string kind,id,name,status,away,author,body,file,code,key,avatar; public string filename{get;set;} public bool owner,buddy,device,approved;public R[] people,pending,messages;public string[] typing;public Dictionary<string,int> latest;public int seq,color,dmSeq;public bool dmTyping; public long stamp;
 public override string ToString(){return (buddy?"★ ":"")+name+(status==null?"":"    "+status);}
}
partial class Pidge:Form{
 static string dir=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"Pidge Community");
 static string read(string f){string p=Path.Combine(dir,f);return File.Exists(p)?Encoding.UTF8.GetString(ProtectedData.Unprotect(File.ReadAllBytes(p),null,DataProtectionScope.CurrentUser)):"";}
 static void save(string f,string s){Directory.CreateDirectory(dir);File.WriteAllBytes(Path.Combine(dir,f),ProtectedData.Protect(Encoding.UTF8.GetBytes(s),null,DataProtectionScope.CurrentUser));}
 string key=read("key"),first=read("first"),pending=read("pending"),room="plaza",signature="";
 Timer pulse=new Timer{Interval=240};
 int phase;string typingCaption="";
 void showTyping(bool active){pulse.Enabled=active;if(log!=null&&!log.IsDisposed)log.Typing(active?typingCaption:"");}
 bool wasTyping;int seen=-1,lobbySeen=-1;double quietUntil;
 int directSeq=-1;bool directWriting;
 static System.Media.SoundPlayer clip(string name){return new System.Media.SoundPlayer(typeof(Pidge).Assembly.GetManifestResourceStream(name+".wav"));}
 System.Media.SoundPlayer dmCoo=clip("dm-received"),dmWing=clip("dm-typing");
 System.Media.SoundPlayer coo=new System.Media.SoundPlayer(typeof(Pidge).Assembly.GetManifestResourceStream("received.wav")),dots=new System.Media.SoundPlayer(typeof(Pidge).Assembly.GetManifestResourceStream("typing.wav"));
 string style=read("style");
 bool glass,pixel,pocket,busy;
 Color paper,side,bar,ink;
 static readonly System.Drawing.Text.PrivateFontCollection fonts=new System.Drawing.Text.PrivateFontCollection();
 static bool dotLoaded;
 void setup(){
 if(style=="")style="plum";glass=style=="glass";pocket=style=="pocket";pixel=pocket||style=="post";
 paper=ColorTranslator.FromHtml(pocket?"#fff1eb":"#fffff6");bar=ColorTranslator.FromHtml(pocket?"#ed93a4":"#204477");side=ColorTranslator.FromHtml(pocket?"#f9d3ca":"#e4edf6");ink=ColorTranslator.FromHtml(pocket?"#432747":"#193960");studioColors();}
 void choose(string mode){
 string draft=entry.Text,filter=key==""?"":search.Text;style=mode;save("style",style);draw();if(key!="")search.Text=filter;entry.Text=draft;entry.SelectionStart=draft.Length;entry.Focus();}
 void decorate(){
 if(!pixel)return;
 foreach(Control v in Controls){
 if(v is Button){var b=(Button)v;b.FlatStyle=FlatStyle.Flat;b.FlatAppearance.BorderColor=ink;b.BackColor=side;b.ForeColor=ink;}
 if(v is TextBoxBase||v is ListBox||v is ComboBox){v.BackColor=paper;v.ForeColor=ink;}
 }
 if(key!=""){heading.BackColor=bar;heading.ForeColor=pocket?ink:paper;log.Font=new Font("Consolas",11);pals.BackColor=side;}
 }R data;DateTime typed;Timer timer=new Timer{Interval=1500};
 HttpClient client=new HttpClient(new HttpClientHandler{AllowAutoRedirect=false}){BaseAddress=new Uri("https://"+ServerName+"/pidge/"),Timeout=TimeSpan.FromSeconds(30)};
 JavaScriptSerializer json=new JavaScriptSerializer{MaxJsonLength=16000000};
 Label info,heading,online;TextBox entry,search;BuddyPane pals;Conversation log;Button review;ToolStripItem clear;Font lobbyFace;
 Color blue=Color.FromArgb(28,67,126);
 T put<T>(T v,int x,int y,int w,int h)where T:Control{v.SetBounds(x,y,w,h);Controls.Add(v);return v;}
 Button button(string s,int x,int y,int w,Action act){var b=put(new ActionButton(this){Text=s,BackColor=glass?Color.AliceBlue:Color.LightGray,FlatStyle=glass?FlatStyle.Flat:FlatStyle.Standard,ForeColor=glass?blue:Color.Black},x,y,w,34);b.FlatAppearance.BorderColor=Color.SteelBlue;b.Click+=(o,e)=>act();return b;}
 Label label(string t,int x,int y,int w,int h){return put(new Label{Text=t,TextAlign=ContentAlignment.MiddleLeft,BackColor=Color.Transparent},x,y,w,h);}
 static string ServerName;
 [STAThread]static void Main(){
 try{Directory.CreateDirectory(dir);string file=Path.Combine(dir,"host.txt");
 ServerName=File.Exists(file)?File.ReadAllText(file).Trim():Microsoft.VisualBasic.Interaction.InputBox("Your Pidge HTTPS hostname, without https:// or /pidge/. Use only a trusted server.","Connect to Pidge","",-1,-1).Trim();
 if(Uri.CheckHostName(ServerName)!=UriHostNameType.Dns||!ServerName.Contains(".")){MessageBox.Show("Enter a valid DNS name.");return;}
 if(!File.Exists(file))File.WriteAllText(file,ServerName);
 }catch(Exception){MessageBox.Show("Cannot save Pidge server setting.");return;}System.Net.ServicePointManager.SecurityProtocol=System.Net.SecurityProtocolType.Tls12;Application.EnableVisualStyles();Application.Run(new Pidge());}
 readonly ContextMenuStrip attachmentMenu=new ContextMenuStrip();

 public Pidge(){
 var saveItem=attachmentMenu.Items.Add("Save file…");
 var usePaper=attachmentMenu.Items.Add("Use as my background");
 var offerPaper=attachmentMenu.Items.Add("Offer background to this chat…");
 usePaper.Click+=(s,e)=>wallAction("paper "+((R)saveItem.Tag).file);
 offerPaper.Click+=(s,e)=>{if(MessageBox.Show("Let everyone in this chat use this photo as a background?","Pidge",MessageBoxButtons.YesNo)==DialogResult.Yes)wallAction("sharewall "+((R)saveItem.Tag).file);};
 var copyItem=attachmentMenu.Items.Add("Copy message");
 copyItem.Click+=(s,e)=>{try{Clipboard.SetText((string)copyItem.Tag);}catch{info.Text="Could not copy message.";}};
 attachmentMenu.ShowImageMargin=false;
 attachmentMenu.Opening+=(s,e)=>{
  var source=attachmentMenu.SourceControl;
  saveItem.Tag=source!=log?null:log.FileAt(log.PointToClient(Cursor.Position));
  var row=source==log?log.MessageAt(log.PointToClient(Cursor.Position)):null;
  copyItem.Tag=row==null?null:row.body;
  var photo=saveItem.Tag as R;
  usePaper.Available=photo!=null&&photo.kind=="photo";
  offerPaper.Available=usePaper.Available&&data!=null&&data.owner&&photo.author==data.id;
  saveItem.Available=saveItem.Tag!=null;
  copyItem.Available=saveItem.Tag==null&&!String.IsNullOrEmpty(copyItem.Tag as string);
  e.Cancel=!saveItem.Available&&!copyItem.Available;
 };
 saveItem.Click+=(s,e)=>download(saveItem.Tag as R);
 FormClosed+=(s,e)=>{if(lobbyFace!=null)lobbyFace.Dispose();attachmentMenu.Dispose();};
 if(!dotLoaded)using(var st=typeof(Pidge).Assembly.GetManifestResourceStream("dot.ttf")){
  var bytes=new BinaryReader(st).ReadBytes((int)st.Length);
  fonts.AddMemoryFont(PinFont(bytes),bytes.Length);dotLoaded=true;
 }
 Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);StartPosition=FormStartPosition.CenterScreen;MaximizeBox=false;FormBorderStyle=FormBorderStyle.FixedSingle;Text="Pidge";DoubleBuffered=true;
 pulse.Tick+=(s,e)=>{phase=(phase+1)%3;log.Invalidate();};
 timer.Tick+=(s,e)=>{timer.Interval=key==""?3000:1500;refresh();};
#if !PROOF
 Shown+=(s,e)=>{refresh();if(fern)displayBuddies();};
#endif
 draw();timer.Start();}
 protected override void OnPaintBackground(PaintEventArgs e){if(custom){backdrop(e.Graphics);return;}if(pixel||studio){e.Graphics.Clear(side);using(var brush=new SolidBrush(bar))e.Graphics.FillRectangle(brush,0,0,Width,59);return;}if(!glass){base.OnPaintBackground(e);return;}using(var b=new System.Drawing.Drawing2D.LinearGradientBrush(ClientRectangle,Color.FromArgb(151,201,235),Color.Azure,90f))e.Graphics.FillRectangle(b,ClientRectangle);}
 bool full,laying;Rectangle previous;FormWindowState previousState;
 Dictionary<Control,Rectangle> original=new Dictionary<Control,Rectangle>();
 Button profileButton;
 Dictionary<string,Bitmap> portraits=new Dictionary<string,Bitmap>();
 static Bitmap portrait(string value){
 if(String.IsNullOrEmpty(value))return null;
 try{using(var input=new MemoryStream(Convert.FromBase64String(value.Split(',')[1])))
 using(var img=Image.FromStream(input)){if(img.Width>1024||img.Height>1024)return null;return new Bitmap(img,36,36);}}catch{return null;}
 }
 void drawBuddy(R person,DrawItemEventArgs e){var area=e.Bounds;
 Bitmap img;if(!portraits.TryGetValue(person.avatar??"",out img))portraits[person.avatar??""]=img=portrait(person.avatar);
 if(img!=null)e.Graphics.DrawImage(img,area.Left+3,area.Top+4,34,34);
 else using(var b=new SolidBrush(person.status=="online"?Color.MediumSeaGreen:person.status=="away"?Color.Goldenrod:Color.Gray))e.Graphics.FillEllipse(b,12,area.Top+14,14,14);
 var flags=TextFormatFlags.NoPrefix|TextFormatFlags.EndEllipsis|TextFormatFlags.SingleLine;
 TextRenderer.DrawText(e.Graphics,(String.IsNullOrEmpty(person.group)?(person.buddy?"★ ":""):person.group+" / ")+person.name,Font,new Rectangle(41,area.Top+2,area.Width-45,21),e.ForeColor,flags);
 using(var f=new Font(Font.FontFamily,8))TextRenderer.DrawText(e.Graphics,String.IsNullOrEmpty(person.away)?person.status:person.away,f,new Rectangle(41,area.Top+23,area.Width-45,17),e.ForeColor,flags);
 }
 void profile(){
 if(data==null)return;
 var me=data.people.First(x=>x.id==data.id);string picture=me.avatar??"";
 using(var d=new Form{Text="Profile",Icon=Icon,Font=Font,BackColor=pixel?side:glass?Color.AliceBlue:BackColor,ClientSize=new Size(440,334),StartPosition=FormStartPosition.CenterParent,FormBorderStyle=FormBorderStyle.FixedDialog,MaximizeBox=false,MinimizeBox=false}){
 var preview=new PictureBox{Left=22,Top=18,Width=90,Height=90,BackColor=Color.White,Image=portrait(picture),SizeMode=PictureBoxSizeMode.Zoom};
 var pick=new ActionButton(this){Text="Choose photo",Left=136,Top=49,Width=145,Height=35};
 var remove=new ActionButton(this){Text="Remove",Left=288,Top=49,Width=122,Height=35};
 var away=new TextBox{Text=me.away,MaxLength=60,Left=22,Top=149,Width=391};
 var done=new ActionButton(this){Text="Save",Left=300,Top=279,Width=113,Height=35,DialogResult=DialogResult.OK};
 var cancel=new ActionButton(this){Text="Cancel",Left=182,Top=279,Width=110,Height=35,DialogResult=DialogResult.Cancel};
 d.Controls.AddRange(new Control[]{preview,pick,remove,away,done,cancel,new Label{Text=me.name,Left=138,Top=18,Width=270},new Label{Text="Away message",Left=22,Top=124,Width=380},new Label{Text="Leave blank to appear online.",Left=22,Top=180,Width=390}});
 int bubble=Math.Max(0,Math.Min(5,me.color));
 d.Controls.Add(new Label{Text="Message color",Left=22,Top=208,AutoSize=true});

 string[] hues={"Rose","Peach","Lemon","Mint","Sky","Lilac"};
 for(int i=0;i<6;i++){
  int index=i;
  var swatch=new RadioButton{Appearance=Appearance.Button,FlatStyle=FlatStyle.Flat,Left=22+i*66,Top=231,Width=62,Height=32,Text=hues[i],TextAlign=ContentAlignment.MiddleCenter,BackColor=Hex(Conversation.colors[i]),ForeColor=Color.MidnightBlue,UseVisualStyleBackColor=false};
  swatch.FlatAppearance.CheckedBackColor=swatch.BackColor;
  swatch.CheckedChanged+=(sender,args)=>{if(swatch.Checked)bubble=index;swatch.FlatAppearance.BorderSize=swatch.Checked?3:1;swatch.FlatAppearance.BorderColor=swatch.Checked?Color.MidnightBlue:Color.Silver;};
  d.Controls.Add(swatch);swatch.Checked=i==bubble;
 }
 d.AcceptButton=done;d.CancelButton=cancel;
 remove.Click+=(o,e)=>{picture="";preview.Image=null;};
 pick.Click+=(o,e)=>{using(var fd=new OpenFileDialog{Filter="Pictures|*.jpg;*.jpeg;*.png;*.bmp"}){
 if(fd.ShowDialog(d)!=DialogResult.OK)return;
 try{using(var src=Image.FromFile(fd.FileName))using(var dest=new Bitmap(96,96))using(var buffer=new MemoryStream()){
 int n=Math.Min(src.Width,src.Height);
 using(var g=Graphics.FromImage(dest)){g.Clear(Color.White);g.InterpolationMode=System.Drawing.Drawing2D.InterpolationMode.HighQualityBicubic;g.DrawImage(src,new Rectangle(0,0,96,96),new Rectangle((src.Width-n)/2,(src.Height-n)/2,n,n),GraphicsUnit.Pixel);}
 dest.Save(buffer,System.Drawing.Imaging.ImageFormat.Jpeg);picture="data:image/jpeg;base64,"+Convert.ToBase64String(buffer.ToArray());preview.Image=new Bitmap(dest);}
 }catch{MessageBox.Show(d,"Choose a readable photo.","Profile");}}};
 timer.Stop();try{if(d.ShowDialog(this)==DialogResult.OK)call(new{op="profile",to=room,name=me.name,color=bubble,away=away.Text.Trim(),avatar=picture});}finally{timer.Start();}
 }}
 void fullscreen(){
 if(key=="")return;
 if(!full){previousState=WindowState;previous=WindowState==FormWindowState.Normal?Bounds:RestoreBounds;var screen=Screen.FromControl(this);WindowState=FormWindowState.Normal;FormBorderStyle=FormBorderStyle.None;full=true;Bounds=screen.Bounds;arrange();}
 else{FormBorderStyle=custom?FormBorderStyle.None:FormBorderStyle.Sizable;full=false;Bounds=previous;WindowState=previousState;arrange();}
 }
 protected override bool ProcessCmdKey(ref Message m,Keys k){
 if(drawingMode){
  if(k==Keys.Escape){endInk();return true;}
  if(k==(Keys.Control|Keys.Z)||k==(Keys.Control|Keys.Y)||k==(Keys.Control|Keys.Shift|Keys.Z)){if(inlineInk.Enabled)inlineInk.Step(k!=(Keys.Control|Keys.Z));return true;}
  if(k==(Keys.Control|Keys.Enter)){sendDrawing();return true;}
 }
 if(k==(Keys.Control|Keys.D)&&!String.IsNullOrEmpty(key)){drawNote();return true;}
 if(k==(Keys.Control|Keys.E)&&!String.IsNullOrEmpty(key)){ShowSmileys();return true;}
 if(k==Keys.Escape&&log!=null&&log.expanded!=null){log.ClosePhoto();return true;}
 if(k==Keys.F11||(full&&k==Keys.Escape)){fullscreen();return true;}return base.ProcessCmdKey(ref m,k);}
 protected override void OnResize(EventArgs e){base.OnResize(e);arrange();}
 void arrange(){
 if(laying||original==null||original.Count==0||WindowState==FormWindowState.Minimized)return;
 if(custom){if(full||WindowState==FormWindowState.Maximized)Region=null;else using(var path=Curve(ClientRectangle,plum?20:6))Region=new Region(path);Invalidate();}
 int dx=ClientSize.Width-854,dy=ClientSize.Height-565;
 foreach(var pair in original){
 var c=pair.Key;var r=pair.Value;
 if(c is DraftRail){r.X+=dx;r.Y+=dy;}
 else if(c==log){r.Width+=dx;r.Height+=dy;}
 else if(c==pals)r.Height+=dy;
 else if(c==heading)r.Width=342+dx;
 else if(c==info||c==composer){r.Y+=dy;r.Width+=dx;}
 else{if(r.X>=464)r.X+=dx;if(r.Y>=386)r.Y+=dy;}
 if(custom&&slots.ContainsKey(c))r=slots[c](ClientSize.Width,ClientSize.Height);
 else studioLayout(c,ref r,dx,dy);
 if(drawingMode){
  int extra=Math.Max(0,Math.Min(custom?275:206,(ClientSize.Height-(custom?300:280))*55/100));
  if(c==log)r.Height-=extra;
  else if(c==composer){r.Y-=extra;r.Height+=extra;}
  else if(fern&&r.Y==ClientSize.Height-143)r.Y-=extra;
 }
 c.Bounds=r;
 }
 layoutInk();
 }
 void draw(){
 drawingMode=false;inkHidden.Clear();
 laying=true;resetStudio();original.Clear();pulse.Stop();setup();SuspendLayout();while(Controls.Count>0)Controls[0].Dispose();signature="";Font=studio?face(bodyIndex,11):glass?face(pairing*2+1,11):new Font(pixel?"Consolas":"Tahoma",10,FontStyle.Regular,GraphicsUnit.Point);ForeColor=studio?ink:Color.Black;BackColor=studio?side:Color.FromArgb(212,208,200);
 bool login=key=="";
 if(login)ClientSize=new Size(466,300);
 else frame();
 var logo=pigeon();
 var brand=label(pixel?"PIDGE":"Pidge",64,9,pixel?(login?273:155):122,43);brand.Font=studio?face(logoIndex,21):glass?face(pairing*2,23):new Font(Font.FontFamily,19,FontStyle.Bold);brand.ForeColor=studio?blue:glass?blue:Color.Navy;
 if(pixel){brand.UseCompatibleTextRendering=true;brand.Font=new Font(fonts.Families[0],login?26:19,FontStyle.Regular,GraphicsUnit.Pixel);brand.ForeColor=pocket?ink:paper;}
 var menu=settingsMenu=new ContextMenuStrip{Font=Font};attachmentMenu.Font=Font;
 if(!login){menu.Items.Add("Draw a note",null,(o,e)=>drawNote());}
 var themes=new ToolStripMenuItem("Theme");menu.Items.Add(themes);
 foreach(string mode in new[]{"Plum","Fern","Nightshift","Classic","Glass","Post","Pocket"}){
 var option=new ToolStripMenuItem(mode){Checked=style==mode.ToLowerInvariant()};option.Click+=(s,e)=>choose(mode.ToLowerInvariant());themes.DropDownItems.Add(option);}
 if(glass)typeMenu(menu);
 if(!login){
 var backgrounds=new ToolStripMenuItem("Chat background");menu.Items.Add(backgrounds);
 var shared=backgrounds.DropDownItems.Add("Use shared picture",null,(o,e)=>wallAction("followwall"));
 var revoke=backgrounds.DropDownItems.Add("Stop sharing",null,(o,e)=>wallAction("unsharewall"));
 backgrounds.DropDownOpening+=(o,e)=>{shared.Enabled=data!=null&&data.offered;revoke.Available=data!=null&&data.owner&&data.offered;};
 foreach(string tone in new[]{"Mint","Peach","Sky","Lilac","Off"})backgrounds.DropDownItems.Add(tone,null,(o,e)=>wallAction("wall "+tone.ToLowerInvariant()));
 menu.Items.Add("Record voice clip…",null,(o,e)=>recordVoice());
 var tools=new ToolStripMenuItem("Messenger tools");menu.Items.Add(tools);
 tools.DropDownItems.Add("Open");
 tools.DropDownOpening+=(s,e)=>buildTools(tools);
 }
 if(!login&&studio)menu.Items.Add("Profile",null,(o,e)=>profile());
 if(!login)menu.Items.Add("Full screen    F11",null,(o,e)=>fullscreen());
 menu.Items.Add("Recording credits",null,(o,e)=>{using(var reader=new StreamReader(typeof(Pidge).Assembly.GetManifestResourceStream("credits.txt")))MessageBox.Show(reader.ReadToEnd(),"Pidge");});
 var tooltip=new ToolTip();tooltip.SetToolTip(logo,"Settings");tooltip.SetToolTip(brand,"Settings");
 brand.Cursor=Cursors.Hand;
 EventHandler settings=(s,e)=>menu.Show(logo,new Point(0,logo.Height+3));
 logo.Click+=settings;brand.Click+=settings;
 logo.Disposed+=(s,e)=>{tooltip.Dispose();menu.Dispose();};
 info=label("",16,login?255:520,login?434:822,40);

 if(login){
 if(pending!=""&&first==""){
 label("Waiting for approval",27,76,400,28);
 entry=put(new TextBox{ReadOnly=true,Text=read("approvalCode"),TextAlign=HorizontalAlignment.Center,Font=new Font(Font.FontFamily,14)},27,110,410,34);
 AcceptButton=button("Check now",27,164,197,refresh);
 button("Start over",236,164,201,delegate{
  if(busy){info.Text="Checking approval. Try again in a moment.";return;}
  if(MessageBox.Show("Stop checking this code? Only approve a code still on your screen.","Pidge",MessageBoxButtons.YesNo,MessageBoxIcon.Question,MessageBoxDefaultButton.Button2)==DialogResult.Yes&&key==""){
   clearPending();draw();
  }
 });
 label("Match this code with the person approving you.",27,211,420,38);
 info.Text="Checking automatically…";
 }else{
 label(first!=""?"Choose your screen name":"Screen name",27,76,400,28);
 entry=put(new TextBox{MaxLength=16,Font=new Font(Font.FontFamily,14)},27,110,410,34);
 var start=button(first!=""?"Start Pidge":"Create account",27,164,197,()=>join(false));AcceptButton=start;
 if(first=="")button("Link existing account",236,164,201,()=>join(true));
 label(first!=""?"This PC is ready for the first sign-in.":"Match the code on the approving device.",27,213,410,32);
 }
 }else{
 if(lobbyFace!=null)lobbyFace.Dispose();lobbyFace=face(studio?(night?9:6):0,plum||night?18:16);
 heading=label(room=="plaza"?"Lobby":"",360,13,342,36);heading.TextAlign=ContentAlignment.MiddleCenter;
 heading.Font=room=="plaza"?lobbyFace:Font;rounded(heading,fern||night?3:16);heading.BackColor=glass?blue:Color.Navy;heading.ForeColor=Color.White;
 clear=menu.Items.Add("Clear Lobby",null,(sender,args)=>{
 if(room!="plaza"||data==null||!data.owner)return;
 if(MessageBox.Show("Permanently delete all Lobby messages and files for everyone? Private chats will stay intact.","Clear Lobby",MessageBoxButtons.YesNo,MessageBoxIcon.Warning,MessageBoxDefaultButton.Button2)==DialogResult.Yes)call(new{op="clear",to="plaza",confirm=true});
 });clear.Available=false;
 review=button("Requests",712,14,128,()=>{if(custom)peopleMenu();else approve();});
 online=label("",222,13,128,36);online.TextAlign=ContentAlignment.MiddleCenter;online.ForeColor=pixel&&!pocket?paper:ink;
 profileButton=button("Profile",14,66,98,profile);profileButton.Enabled=false;button("Lobby",116,66,95,()=>change("plaza"));findBuddy();
 pals=put(new BuddyPane(this),14,152,197,314);if(!studio)rounded(pals,fern||night?3:16);
 button("Add selected buddy",14,476,197,()=>{var r=pals.SelectedItem as R;if(custom&&(r==null||r.buddy)){search.Focus();search.SelectAll();info.Text="Find a buddy, select their name, then add them.";return;}if(r!=null)call(new{op="buddy",to=r.id});});
 log=put(new Conversation(this){Font=studio?face(bodyIndex,12):glass?face(pairing*2+1,12):new Font(pixel?"Consolas":"Verdana",11)},222,66,618,311);
 if(!studio)rounded(log,fern||night?3:18);log.ContextMenuStrip=attachmentMenu;
 var attachAction=button("Attach",746,386,94,attach);
 var nudgeAction=button("Nudge",746,431,94,()=>call(new{op="nudge",to=room}));
 if(!studio){attachAction.Height=23;button("Draw",746,411,94,drawNote).Height=23;nudgeAction.SetBounds(746,436,94,23);button("Smileys",746,461,94,ShowSmileys).Height=23;}
 composer=put(new Panel{BackColor=pixel||studio?paper:Color.White},222,386,514,124);
 if(!fern)rounded(composer,night?5:plum?16:18);
 entry=new Input{Multiline=true,MaxLength=800,ScrollBars=ScrollBars.None,BorderStyle=BorderStyle.None,
 BackColor=composer.BackColor,ForeColor=pixel||studio?ink:Color.Black,Bounds=new Rectangle(14,11,479,102),Anchor=AnchorStyles.Left|AnchorStyles.Right|AnchorStyles.Top|AnchorStyles.Bottom};
 composer.Controls.Add(entry);
 var draftRail=new DraftRail(this,entry){Bounds=new Rectangle(494,8,16,108),Anchor=AnchorStyles.Right|AnchorStyles.Top|AnchorStyles.Bottom};
 composer.Controls.Add(draftRail);composer.Click+=(s,e)=>entry.Focus();
 entry.HandleCreated+=draftRail.Sync;entry.TextChanged+=(s,e)=>{typed=DateTime.Now;if(entry.TextLength==1&&!busy){timer.Stop();timer.Interval=200;timer.Start();}};entry.KeyDown+=(s,e)=>{if(e.KeyCode==Keys.Enter&&!e.Shift){e.SuppressKeyPress=true;send();}};
 var sendAction=button("Send",746,476,94,send);if(!studio)sendAction.SetBounds(746,486,94,24);}
 decorate();styleStudio();if(!login&&data!=null)render(data);ResumeLayout();if(!login){foreach(Control c in Controls)original[c]=c.Bounds;}laying=false;arrange();Invalidate();entry.Focus();}
 void clearPending(){pending="";save("pending","");save("approvalCode","");}
 void join(bool existing){if(busy||pending!=""||entry.Text.Trim()=="")return;if(first!=""){call(new{op="join",invite=first,name=entry.Text.Trim()});return;}
 byte[] a=new byte[32];using(var rng=RandomNumberGenerator.Create())rng.GetBytes(a);pending=BitConverter.ToString(a).Replace("-","").ToLowerInvariant();var request=new{op="request",name=entry.Text.Trim(),secret=pending,existing=existing};
 save("approvalCode","");save("pending",pending);draw();call(request);}
 void refresh(){if(busy)return;if(key!="")call(new{op="sync",to=room,typing=entry.Text.Length>0&&(DateTime.Now-typed).TotalSeconds<4},null,true);else if(pending!="")call(new{op="poll",secret=pending});}
 Dictionary<string,byte[]> photoCache=new Dictionary<string,byte[]>();
 System.Threading.SemaphoreSlim photoSlots=new System.Threading.SemaphoreSlim(2);
 void change(string id){if(busy||room==id)return;if(entry.Text!=""&&MessageBox.Show("Discard this draft?","Pidge",MessageBoxButtons.YesNo)!=DialogResult.Yes)return;endInk();entry.Clear();clear.Available=false;showTyping(false);seen=-1;wasTyping=false;data=null;room=id;signature="";updatePaper("");log.Clear();heading.Font=Font;heading.Text="Connecting…";refresh();}
 void send(){if(drawingMode){sendDrawing();return;}if(entry.Text.Trim()!="")call(new{op="send",text=entry.Text,to=room},entry.Text);}
 void approve(){if(busy||data==null||data.pending.Length==0)return;var r=data.pending[0];var a=MessageBox.Show((r.device?"Grant access to your account on another device?":"Allow "+r.name+" to join?")+"\nOnly approve if the code matches  "+r.code,"Pidge",MessageBoxButtons.YesNoCancel,MessageBoxIcon.Question,MessageBoxDefaultButton.Button3);if(a!=DialogResult.Cancel)call(new{op=a==DialogResult.Yes?"approve":"deny",code=r.code,to=room});}
 string previousRoom;int previousSeq=-1;
 void toolRun(string action){
  var dest=room;
  if(busy){
   var wait=new Timer{Interval=180};
   wait.Tick+=(s,e)=>{if(!IsDisposed&&dest==room&&busy)return;wait.Stop();wait.Dispose();if(!IsDisposed&&dest==room)toolRun(action);};wait.Start();return;
  }
  call(new{op=action=="nudge"?"nudge":"send",to=room,text="/"+action},null,false,null,action);
 }
 void toolInput(string label,string prompt,string op,int limit){
  using(var win=new Form{Text=label,Icon=Icon,BackColor=paper,ForeColor=ink,Font=Font,StartPosition=FormStartPosition.CenterParent,FormBorderStyle=FormBorderStyle.FixedDialog,MaximizeBox=false,MinimizeBox=false,ShowInTaskbar=false,ClientSize=new Size(378,156)}){
   var hint=new Label{Text=prompt,Bounds=Box(18,14,342,30),TextAlign=ContentAlignment.MiddleLeft};
   var edit=new TextBox{Bounds=Box(18,50,342,34),MaxLength=limit,BackColor=side,ForeColor=ink};
   var date=new DateTimePicker{Bounds=edit.Bounds,Value=DateTime.UtcNow.Date};
   var cancel=new Button{Text="Cancel",Bounds=Box(18,100,96,37),DialogResult=DialogResult.Cancel,FlatStyle=FlatStyle.Flat};
   var apply=new Button{Text=label,Bounds=Box(125,100,235,37),FlatStyle=FlatStyle.Flat,BackColor=blue,ForeColor=night?Color.Black:Color.White};
   cancel.FlatAppearance.BorderSize=apply.FlatAppearance.BorderSize=0;
   if(style!="classic"){rounded(cancel,9);rounded(apply,9);}
   win.Controls.AddRange(new Control[]{hint,op=="date"?(Control)date:edit,cancel,apply});
   win.AcceptButton=apply;win.CancelButton=cancel;
   apply.Click+=(s,e)=>{
    string value=op=="date"?date.Value.ToString("yyyy-MM-dd",System.Globalization.CultureInfo.InvariantCulture):edit.Text.Trim();
    if(value.Length==0){edit.Focus();return;}
    if((op=="stamp"||op=="use")&&!System.Text.RegularExpressions.Regex.IsMatch(value,"^[a-zA-Z0-9_]+$")){hint.Text="Use letters, numbers or underscores.";return;}
    if(op=="room"&&!System.Text.RegularExpressions.Regex.IsMatch(value,@"^[\w .!?-]+$")){hint.Text="Choose a room name without special symbols.";return;}
    win.DialogResult=DialogResult.OK;
   };
   if(win.ShowDialog(this)==DialogResult.OK)toolRun(op+" "+(op=="date"?date.Value.ToString("yyyy-MM-dd",System.Globalization.CultureInfo.InvariantCulture):edit.Text.Trim()));
  }
 }
 ToolStripMenuItem toolGroup(ToolStripMenuItem parent,string label){
  var node=new ToolStripMenuItem(label);parent.DropDownItems.Add(node);
  node.DropDown.BackColor=paper;node.DropDown.ForeColor=ink;return node;
 }
 void toolChoices(ToolStripMenuItem parent,params string[] items){
  foreach(string item in items){
   var spec=item.Split('|');
   parent.DropDownItems.Add(spec[0],null,(s,e)=>{if(spec.Length==2)toolRun(spec[1]);else toolInput(spec[0].TrimEnd('…'),spec[2],spec[1],int.Parse(spec[3]));});
  }
 }
 void buildTools(ToolStripMenuItem parent){
  parent.DropDownItems.Clear();
  var all=data==null?new R[0]:data.people;
  var current=all.FirstOrDefault(v=>v.id==room);
  bool group=current!=null&&current.status=="room",buddy=current!=null&&!group&&current.buddy;
  var rooms=toolGroup(parent,"Rooms and household board");
  toolChoices(rooms,"Create or find Household|board","Create private room…|room|Room name (up to 16 characters)|16");
  if(group){
   toolChoices(rooms,"View or edit pinned notes|pins","Pin a note…|pin|What should people remember?|140","Show members|members");
   var invite=toolGroup(rooms,"Invite a buddy");
   foreach(var user in all.Where(v=>v.id!=data.id&&v.buddy&&v.status!="room")){
    string name=user.name;invite.DropDownItems.Add(name.Replace("&","&&"),null,(s,e)=>{
     if(MessageBox.Show(this,"Invite "+name+" to "+current.name+"? They can read previous messages.","Room invitation",MessageBoxButtons.YesNo)==DialogResult.Yes)toolRun("invitebuddy "+name);
    });
   }
   invite.Enabled=invite.DropDownItems.Count>0;
  }else rooms.DropDownItems.Add("Open a room for notes and invites").Enabled=false;
  var history=toolGroup(parent,"Search and history");
  toolChoices(history,"Find messages…|find|Words or filename|100","Choose a date…|date|Message date (UTC)|10","Older messages|older","Back to live chat|live");
  var reaction=toolGroup(parent,"Pictures and reactions");
  toolChoices(reaction,"Send a heart|wink heart","Wave|wink wave","Send a star|wink star","Nudge|nudge","Save my last photo…|stamp|Choose a shortcut name|16","Send saved photo…|use|Shortcut name|16");
  var status=toolGroup(parent,"Status and auto reply");
  toolChoices(status,"Back online|back","Set away message…|away|Away message|60","Appear offline|invisible on","Show my presence|invisible off","Set auto reply…|reply|Reply when away|80","Turn off auto reply|reply off","Now playing…|playing|Artist and song|80","Clear now playing|playing off");
  var text=toolGroup(parent,"Message style");
  var selections=new List<ToolStripMenuItem>();
  foreach(string name in new[]{"Bold","Italic","Underline","Serif","Mono","Plum","Navy","Forest"}){
   var choice=new ToolStripMenuItem(name){CheckOnClick=true};
   selections.Add(choice);text.DropDownItems.Add(choice);
   choice.Click+=(s,e)=>{if(!choice.Checked)return;foreach(var other in selections)if(other!=choice&&(new[]{"Serif","Mono"}.Contains(name)&&new[]{"Serif","Mono"}.Contains(other.Text)||new[]{"Plum","Navy","Forest"}.Contains(name)&&new[]{"Plum","Navy","Forest"}.Contains(other.Text)))other.Checked=false;};
  }
  text.DropDown.Closing+=(s,e)=>{if(e.CloseReason==ToolStripDropDownCloseReason.ItemClicked&&selections.Any(v=>v.Selected))e.Cancel=true;};
  text.DropDownItems.Add("Apply style",null,(s,e)=>toolRun("style "+String.Join(" ",selections.Where(v=>v.Checked).Select(v=>v.Text.ToLowerInvariant()))));
  toolChoices(text,"Reset style|style off");
  var people=toolGroup(parent,"Buddy groups and alerts");
  toolChoices(people,"Enable buddy sounds|sounds on","Mute buddy sounds|sounds off");
  if(buddy)toolChoices(people,"Group this buddy…|group|Group name|20","Remove from group|group off","Watch this buddy|watch on","Stop watching|watch off");
  else people.DropDownItems.Add("Open a buddy chat for more options").Enabled=false;
  foreach(string g in all.Where(v=>v.status!="room"&&!String.IsNullOrEmpty(v.group)).Select(v=>v.group).Distinct()){
   var groupMenu=toolGroup(people,g.Replace("&","&&"));groupMenu.DropDownItems.Add("Collapse",null,(s,e)=>toolRun("fold "+g));groupMenu.DropDownItems.Add("Expand",null,(s,e)=>toolRun("unfold "+g));
  }
 }
 void toolResults(R r,string action){
  if(r.messages==null)return;
  var menu=action=="pins"?new ContextMenuStrip{Font=Font,BackColor=paper,ForeColor=ink}:null;
  var filtered=new List<R>();
  foreach(var m in r.messages){
   if(m.kind!="notice"){filtered.Add(m);continue;}
   string line=m.body??"";
   var note=System.Text.RegularExpressions.Regex.Match(line,@"^\[([ x])\](\d+) (.*)$");
   if(note.Success){
    if(menu!=null){
     string id=note.Groups[2].Value,body=note.Groups[3].Value;bool done=note.Groups[1].Value=="x";
     var row=new ToolStripMenuItem((done?"✓  ":"○  ")+(body.Length>52?body.Substring(0,52)+"…":body).Replace("&","&&")){ToolTipText=body};
     row.DropDownItems.Add(done?"Reopen":"Mark done",null,(s,e)=>toolRun((done?"reopen ":"done ")+id));
     row.DropDownItems.Add("Remove note…",null,(s,e)=>{if(MessageBox.Show(this,body,"Remove note?",MessageBoxButtons.YesNo)==DialogResult.Yes)toolRun("unpin "+id);});
     menu.Items.Add(row);
    }
    continue;
   }
   if(line.StartsWith("Empty board."))continue;
   if(line.StartsWith("History"))m.body="Viewing history. Open Search and history to return to live chat.";
   else if(line.StartsWith("Open #"))m.body=line.Split(new[]{". ",", "},StringSplitOptions.None)[0]+". Use Rooms to invite a buddy.";
   else if(line.StartsWith("Saved. Send"))m.body="Saved. Use Pictures and reactions to send it.";
   else if(line.StartsWith("Board full"))m.body="Board full. Remove an old note first.";
   filtered.Add(m);
  }
  r.messages=filtered.ToArray();
  if(menu!=null){
   if(menu.Items.Count==0)menu.Items.Add("No pinned notes yet").Enabled=false;
   menu.Items.Add("Pin a note…",null,(s,e)=>toolInput("Pin a note","What should people remember?","pin",140));
   menu.Closed+=(s,e)=>BeginInvoke((Action)(()=>menu.Dispose()));
   menu.Show(this,new Point(log.Left+12,log.Top+12));
  }
 }
 void wallAction(string action){call(new{op="send",to=room,text="/"+action});}
 string wallKey="";
 async void updatePaper(string id){
  id=id??"";var panel=log;if(wallKey==id&&(id==""||panel.BackgroundImage!=null))return;
  wallKey=id;var old=panel.BackgroundImage;panel.BackgroundImage=null;if(old!=null)old.Dispose();
  if(id=="")return;
  string target=room;
  try{var bytes=await client.GetByteArrayAsync("preview/"+id);
   if(panel.IsDisposed||id!=wallKey||room!=target||panel.BackgroundImage!=null)return;
   using(var stream=new MemoryStream(bytes))using(var img=Image.FromStream(stream)){
    panel.BackgroundImageLayout=ImageLayout.Zoom;panel.BackgroundImage=new Bitmap(img);
   }
  }catch{if(target==room)info.Text="Background unavailable";}
 }
 void retro(R r){
 updatePaper(r.paper);
 log.BackColor=night?paper:r.wall=="mint"?Hex(0xe1faef):r.wall=="sky"?Hex(0xe2f0ff):r.wall=="peach"?Hex(0xffebda):r.wall=="lilac"?Hex(0xeee4ff):pixel||studio?paper:Hex(glass?0xf6f8ff:0xf6f5f1);
 if(r.changes!=null&&r.changes.Length>0)(r.changes[0].online?coo:dots).Play();
 R msg=r.messages.LastOrDefault(x=>x.seq>0);
 bool fresh=!r.history&&previousRoom==room&&previousSeq>=0&&msg!=null&&msg.seq>previousSeq;
 previousRoom=room;previousSeq=r.history?-1:msg==null?0:msg.seq;
 if(!fresh||(msg.kind!="wink"&&msg.kind!="nudge"))return;
 var panel=log;var tag=new Label{AutoSize=true,Text=msg.kind=="nudge"?"Nudge!":msg.body=="<3"?"♥":msg.body=="Wave!"?"Wave!":"★",Font=new Font("Segoe UI Symbol",26),ForeColor=Color.DarkMagenta,BackColor=panel.BackColor};
 panel.Controls.Add(tag);tag.BringToFront();var t=new Timer{Interval=40};int i=0;
 t.Tick+=(s,e)=>{if(panel.IsDisposed||++i>26||room!=previousRoom){t.Dispose();tag.Font.Dispose();tag.Dispose();return;}
 tag.Left=(panel.Width-tag.Width)/2+(msg.kind=="nudge"?(i%2==0?8:-8):0);tag.Top=panel.Height/2-i*2;};t.Start();
 }
 [System.Runtime.InteropServices.DllImport("winmm.dll",CharSet=System.Runtime.InteropServices.CharSet.Unicode)]
 static extern int mciSendString(string cmd,StringBuilder response,int length,IntPtr hwnd);
 static int media(string cmd){return mciSendString(cmd,null,0,IntPtr.Zero);}
 void recordVoice(){
 string path=Path.Combine(Path.GetTempPath(),Guid.NewGuid()+".wav");
 try{
 if(media("open new type waveaudio alias pidgeMic")!=0||media("record pidgeMic")!=0)throw new Exception("Microphone unavailable");
 using(var d=new Form{Text="Voice clip",Icon=Icon,StartPosition=FormStartPosition.CenterParent,ClientSize=new Size(310,106),BackColor=BackColor,FormBorderStyle=FormBorderStyle.FixedDialog})
 using(var t=new Timer{Interval=1000}){
 var status=new Label{Text="Recording · 30 seconds left",Left=15,Top=14,Width=280,Font=Font};
 var stop=new Button{Text="Stop",Left=15,Top=54,Height=34};
 var sendClip=new Button{Text="Send",Left=110,Top=54,Height=34,Enabled=false,DialogResult=DialogResult.OK};
 var cancel=new Button{Text="Cancel",Left=205,Top=54,Height=34,DialogResult=DialogResult.Cancel};
 d.Controls.AddRange(new Control[]{status,stop,sendClip,cancel});d.CancelButton=cancel;
 stop.Click+=(s,e)=>{t.Stop();media("stop pidgeMic");stop.Enabled=false;sendClip.Enabled=true;status.Text="Ready to send";};
 int left=30;t.Tick+=(s,e)=>{status.Text="Recording · "+(--left)+" seconds left";if(left<=0)stop.PerformClick();};t.Start();
 if(d.ShowDialog(this)!=DialogResult.OK)return;
 if(media("save pidgeMic \""+path+"\"")!=0||new FileInfo(path).Length>8388608)throw new Exception("Could not save voice clip under 8 MB");
 call(new{op="send",to=room,filename="Voice.wav",file=Convert.ToBase64String(File.ReadAllBytes(path))});
 }
 }catch(Exception ex){info.Text=ex.Message;}finally{media("close pidgeMic");try{File.Delete(path);}catch{}}
 }
 async void playVoice(R m){
 string ext=Path.GetExtension(m.filename).ToLowerInvariant();if(ext!=".wav"&&ext!=".m4a")return;
 string id="clip"+Guid.NewGuid().ToString("N"),path=Path.Combine(Path.GetTempPath(),id+ext);
 try{File.WriteAllBytes(path,await client.GetByteArrayAsync("file/"+m.file));
 if(media("open \""+path+"\" type "+(ext==".wav"?"waveaudio":"mpegvideo")+" alias "+id)!=0||media("play "+id)!=0)throw new Exception("Cannot play here. Right-click to save.");
 await Task.Delay(32000);
 }catch(Exception ex){info.Text=ex.Message;}finally{media("close "+id);try{File.Delete(path);}catch{}}
 }
 void attach(){using(var d=new OpenFileDialog()){if(d.ShowDialog()!=DialogResult.OK)return;try{if(new FileInfo(d.FileName).Length>8388608)throw new Exception("8 MB maximum");call(new{op="send",to=room,filename=Path.GetFileName(d.FileName),file=Convert.ToBase64String(File.ReadAllBytes(d.FileName))});}catch(Exception e){info.Text=e.Message;}}}
 async void download(R r){if(r==null)return;using(var d=new SaveFileDialog{FileName=Path.GetFileName(r.filename)})if(d.ShowDialog()==DialogResult.OK)try{var bytes=await client.GetByteArrayAsync("file/"+r.file);File.WriteAllBytes(d.FileName,bytes);}catch(Exception e){info.Text=e.Message;}}

 async void call(object q,string sent=null,bool polling=false,InkPaper posted=null,string action=null){
 if(busy){info.Text="Connecting… try again in a moment.";return;}busy=true;
 try{if(key!="")client.DefaultRequestHeaders.Authorization=new System.Net.Http.Headers.AuthenticationHeaderValue("Bearer",key);
 using(var res=await client.PostAsync("api",new StringContent(json.Serialize(q),Encoding.UTF8,"application/json"))){
 int status=(int)res.StatusCode;if(status!=200){if(key==""&&pending!=""&&(status==400||status==404||status==409||status==410)){clearPending();draw();}info.Text=status==409?"Name taken. Try linking an existing account.":status==410?"Approval expired. Try again.":status==404?"Name not found.":status==429?"Please wait a moment.":"Request failed ("+status+").";return;}
 var r=json.Deserialize<R>(await res.Content.ReadAsStringAsync());
 if(r.code!=null&&key==""&&pending!=""){
  if(entry.Text!=r.code){save("approvalCode",r.code);entry.Text=r.code;}
  info.Text="Checking automatically…";return;}
 if(r.key!=null||(r.approved&&pending!="")){key=r.key??pending;save("key",key);clearPending();AcceptButton=null;draw();BeginInvoke(new Action(refresh));return;}
 if(posted!=null&&!posted.IsDisposed)posted.ResetPage();
 if(sent==entry.Text)entry.Clear();toolResults(r,action);data=r;render(r,polling);}
 }catch(Exception e){showTyping(false);info.Text=e.Message;}finally{busy=false;if(posted!=null&&!posted.IsDisposed)posted.Enabled=true;}}
 void roster(){if(data!=null)pals.RefreshPeople(data.people.Where(x=>x.id!=data.id&&(!x.folded||search.Text.Length>0)&&x.name.IndexOf(search.Text,StringComparison.OrdinalIgnoreCase)>=0).OrderByDescending(x=>x.buddy).ThenBy(x=>x.group).ThenBy(x=>x.name));}
 string cue(R r,bool polling,double now){
 int newest=r.messages.Select(m=>m.seq).DefaultIfEmpty(0).Max();
 int lobby=0;
 if(r.latest!=null)r.latest.TryGetValue("plaza",out lobby);
 bool active=r.typing.Length>0;
 bool here=seen>=0&&r.messages.Any(m=>m.seq>seen&&(polling||m.author!=r.id));
 bool dm=(directSeq>=0&&r.dmSeq>directSeq)||(here&&room!="plaza");
 bool pub=(lobbySeen>=0&&lobby>lobbySeen)||(here&&room=="plaza");
 string sound=null;
 if(dm||pub){sound=dm?"dm-received":"received";quietUntil=now+1100;}
 else if(now>=quietUntil){
  if(directSeq>=0&&r.dmTyping&&!directWriting)sound="dm-typing";
  else if(seen>=0&&active&&!wasTyping)sound=room=="plaza"?"typing":"dm-typing";
 }
 directSeq=r.dmSeq;directWriting=r.dmTyping;seen=newest;lobbySeen=lobby;wasTyping=active;
 return sound;
 }
 void render(R r,bool polling=false){
 countIncoming(r);
 bool typingNow=r.typing.Length>0;
 typingCaption=!typingNow?"":(r.typing.Length==1?r.typing[0]+" is typing":r.typing.Length==2?String.Join(" and ",r.typing)+" are typing":r.typing[0]+" and "+(r.typing.Length-1)+" others are typing")+"   ";
 retro(r);switch(cue(r,polling,System.Diagnostics.Stopwatch.GetTimestamp()*1000.0/System.Diagnostics.Stopwatch.Frequency)){
 case "received":coo.Play();break;
 case "dm-received":dmCoo.Play();break;
 case "typing":dots.Play();break;
 case "dm-typing":dmWing.Play();break;
 }
 profileButton.Enabled=true;clear.Available=room=="plaza"&&r.owner;clear.Enabled=r.messages.Length>0;if(!studio)heading.Width=342+(laying?0:ClientSize.Width-854);syncTabs();var names=r.people.ToDictionary(p=>p.id,p=>p.name);roster();heading.AutoEllipsis=true;heading.Font=room=="plaza"?lobbyFace:Font;heading.Text=(room=="plaza"?"Lobby":names[room]+"   "+r.people.First(x=>x.id==room).away);review.Text="Requests ("+r.pending.Length+")";review.Enabled=custom||r.pending.Length>0;if(custom){profileButton.Invalidate();lobbyBtn.Invalidate();}
 if(!studio)info.Width=laying?822:ClientSize.Width-32;info.AutoEllipsis=true;info.Text="Signed in as "+names[r.id];online.Text=fern?String.Join(", ",r.people.Where(x=>x.status=="online").Select(x=>x.name)):r.people.Count(x=>x.status=="online")+" online";
 var sig=room+String.Join(",",r.messages.Select(x=>x.seq.ToString()))+String.Join(",",names.Values)+String.Join(",",r.people.Select(p=>p.color.ToString()));
 if(signature!=sig){signature=sig;log.Set(r,names);}
 showTyping(typingNow);
 }
}


partial class Pidge {
 sealed class InkPaper:Control {
  Bitmap layer=new Bitmap(768,384);
  readonly List<Bitmap> undo=new List<Bitmap>(),redo=new List<Bitmap>();
  int pointer=-1;PointF last;bool erase;
  public int Thickness=5;
  public Color Shade=Color.FromArgb(36,32,57);
  public InkPaper(){
   DoubleBuffered=true;Cursor=Cursors.Cross;AccessibleName="Drawing paper";
   SetStyle(ControlStyles.ResizeRedraw,true);
  }
  static void ClearStack(List<Bitmap> stack){foreach(var a in stack)a.Dispose();stack.Clear();}
  void Stash(List<Bitmap> stack){
   if(stack.Count==10){stack[0].Dispose();stack.RemoveAt(0);}
   stack.Add((Bitmap)layer.Clone());
  }
  void Remember(){Stash(undo);ClearStack(redo);}
  public void ResetPage(){ClearStack(undo);ClearStack(redo);using(var g=Graphics.FromImage(layer))g.Clear(Color.Transparent);Invalidate();}
  public void Step(bool forward){
   if(!Enabled)return;
   var stack=forward?redo:undo;if(pointer!=-1||stack.Count==0)return;
   Stash(forward?undo:redo);
   int i=stack.Count-1;
   using(var g=Graphics.FromImage(layer)){
    g.CompositingMode=System.Drawing.Drawing2D.CompositingMode.SourceCopy;
    Fit(g,stack[i],layer.Width,layer.Height);
   }
   stack[i].Dispose();stack.RemoveAt(i);Invalidate();
  }
  public void Wipe(){if(!Enabled||pointer!=-1)return;Remember();using(var g=Graphics.FromImage(layer))g.Clear(Color.Transparent);Invalidate();}
  public Color Rule;
  static void Fit(Graphics g,Bitmap src,int w,int h){
   float k=Math.Min((float)w/src.Width,(float)h/src.Height);
   if(src.Width==w&&src.Height==h)g.DrawImageUnscaled(src,0,0);
   else g.DrawImage(src,(w-src.Width*k)/2,(h-src.Height*k)/2,src.Width*k,src.Height*k);
  }
  void SizeLayer(){
   if(Width<2||Height<2)return;
   float k=Math.Min(2f,Math.Min(1920f/Width,840f/Height));
   int w=Math.Max(1,(int)Math.Round(Width*k)),h=Math.Max(1,(int)Math.Round(Height*k));
   if(layer.Width==w&&layer.Height==h)return;
   using(var old=layer){
    layer=new Bitmap(w,h);
    using(var g=Graphics.FromImage(layer))Fit(g,old,w,h);
   }
  }
  void Render(Graphics g,int w,int h){
   g.Clear(BackColor);
   float scale=h/(float)Math.Max(Height,1);
   using(var rule=new Pen(Rule,Math.Max(1,scale)))
    for(float y=23*scale;y<h;y+=23*scale)g.DrawLine(rule,0,y,w,y);
   Fit(g,layer,w,h);
  }
  public byte[] Export(){
   SizeLayer();
   bool empty=true;
   for(int j=0;j<layer.Height&&empty;j++)for(int i=0;i<layer.Width;i++)if(layer.GetPixel(i,j).A!=0){empty=false;break;}
   if(empty)return null;
   using(var image=new Bitmap(layer.Width,layer.Height))using(var g=Graphics.FromImage(image))using(var buf=new MemoryStream()){
    Render(g,image.Width,image.Height);image.Save(buf,System.Drawing.Imaging.ImageFormat.Png);return buf.ToArray();
   }
  }
  protected override void OnPaint(PaintEventArgs e){Render(e.Graphics,Width,Height);}
  PointF Map(Point p){return new PointF(p.X*(float)layer.Width/Width,p.Y*(float)layer.Height/Height);}
  void StartInk(int id,Point p,bool rubber){
   if(pointer!=-1)return;SizeLayer();pointer=id;last=Map(p);erase=rubber||Shade==Color.White;Remember();Stroke(id,p,true);
  }
  void Stroke(int id,Point p,bool dot=false){
   if(pointer!=id)return;
   PointF now=Map(p);float w=(erase?Math.Max(26,3*Thickness):Thickness)*layer.Width/(2f*Width);
   using(var g=Graphics.FromImage(layer))using(var pen=new Pen(erase?Color.Transparent:Shade,w)){
    g.SmoothingMode=System.Drawing.Drawing2D.SmoothingMode.AntiAlias;
    if(erase)g.CompositingMode=System.Drawing.Drawing2D.CompositingMode.SourceCopy;
    pen.StartCap=pen.EndCap=System.Drawing.Drawing2D.LineCap.Round;
    if(dot){using(var b=new SolidBrush(pen.Color))g.FillEllipse(b,now.X-w/2,now.Y-w/2,w,w);}
    else if(now!=last)g.DrawLine(pen,last,now);
   }
   last=now;Invalidate();
  }
  protected override void OnMouseDown(MouseEventArgs e){
   if(pointer==-1&&(e.Button==MouseButtons.Left||e.Button==MouseButtons.Right)){Capture=true;StartInk(0,e.Location,e.Button==MouseButtons.Right);}
  }
  protected override void OnMouseMove(MouseEventArgs e){if(pointer==0)Stroke(0,e.Location);}
  protected override void OnMouseUp(MouseEventArgs e){if(pointer==0){Stroke(0,e.Location);pointer=-1;Capture=false;}}
  protected override void OnMouseCaptureChanged(EventArgs e){if(!Capture&&pointer==0)pointer=-1;base.OnMouseCaptureChanged(e);}
  protected override void WndProc(ref Message m){
   // WM_POINTER coordinates are signed screen pixels. Ignore other contacts until lift.
   int id=(int)(m.WParam.ToInt64()&65535);
   if(m.Msg==0x24C&&pointer==id)pointer=-1;
   if(m.Msg==0x246||m.Msg==0x245||m.Msg==0x247){
    long xy=m.LParam.ToInt64(),flags=m.WParam.ToInt64()>>16;
    Point p=PointToClient(new Point(unchecked((short)xy),unchecked((short)(xy>>16))));
    if((flags&0x8000)!=0){if(pointer==id)pointer=-1;}
    else if(m.Msg==0x246)StartInk(id,p,(flags&0x20)!=0);
    else if(pointer==id){Stroke(id,p);if(m.Msg==0x247)pointer=-1;}
    m.Result=IntPtr.Zero;return;
   }
   base.WndProc(ref m);
  }
  protected override void Dispose(bool disposing){
   if(disposing){layer.Dispose();ClearStack(undo);ClearStack(redo);}base.Dispose(disposing);
  }
 }
 InkPaper inlineInk;
 Panel inkBox;
 string inkDest;
 bool drawingMode;
 Button inkWidth;
 readonly List<Control> inkHidden=new List<Control>();
 Button inkButton(string caption,Action run){
  var b=new Button{Text=caption,Font=Font,FlatStyle=FlatStyle.Flat,BackColor=paper,ForeColor=ink,Cursor=Cursors.Hand,TabStop=true};
  b.FlatAppearance.BorderSize=0;b.Click+=(s,e)=>run();inkBox.Controls.Add(b);if(style!="classic"&&caption!=""){
   b.Paint+=(s,e)=>{
    var g=e.Graphics;g.Clear(inkBox.BackColor);g.SmoothingMode=System.Drawing.Drawing2D.SmoothingMode.AntiAlias;
    bool hot=b.Focused||b.ClientRectangle.Contains(b.PointToClient(Cursor.Position));
    Fill(g,Box(1,1,b.Width-2,b.Height-2),plum?12:8,hot?blue:b.BackColor);
    txt(g,b.Text,b.Font,hot?(night?Color.Black:Color.White):b.ForeColor,b.ClientRectangle,true);
   };
  }
  return b;
 }
 void buildInk(){
  inkDest=room;
  inkBox=new Panel{BackColor=composer.BackColor};
  inlineInk=new InkPaper{BackColor=composer.BackColor,Rule=Hex(night?0x36434e:plum?0xe1d3df:fern?0xceddcf:0xd4e2f1)};
  inkBox.Controls.Add(inlineInk);
  var text=inkButton("Text",drawNote);
  int[] colors=night?new[]{0xfaf4dd,0xff88b6,0xffae6a,0x67debb,0x81baff,0xc6a5ff}:new[]{0x242039,0xbd3272,0xc35c19,0x247661,0x356dcc,0x7853bb};
  string[] names={"Ink","Berry","Orange","Forest","Blue","Purple"};
  var chips=new Button[6];int selected=0;
  inlineInk.Shade=Hex(colors[0]);
  var eraser=inkButton("Erase",()=>{});
  Action<int> select=index=>{
   selected=index;inlineInk.Shade=index<0?Color.White:Hex(colors[index]);
   foreach(var button in chips)button.Invalidate();
   eraser.BackColor=index<0?blue:paper;
   eraser.ForeColor=index<0?(night?Color.Black:Color.White):ink;
  };
  eraser.Click+=(s,e)=>select(selected<0?0:-1);
  for(int i=0;i<6;i++){
   int k=i;var c=Hex(colors[k]);
   var b=chips[i]=inkButton("",()=>select(k));
   b.AccessibleName=names[i];b.BackColor=composer.BackColor;
   b.Paint+=(s,e)=>{
    var g=e.Graphics;g.SmoothingMode=System.Drawing.Drawing2D.SmoothingMode.AntiAlias;
    int x=b.Width/2,y=b.Height/2,r=Math.Min(9,Math.Min(x,y)-4);
    if(r<1)return;
    using(var brush=new SolidBrush(c))g.FillEllipse(brush,x-r,y-r,r*2,r*2);
    if(selected==k||b.Focused)using(var pen=new Pen(c,selected==k?2:1))g.DrawEllipse(pen,x-r-3,y-r-3,r*2+6,r*2+6);
   };
  }
  inkWidth=inkButton("Fine",()=>{
   int width=inlineInk.Thickness;
   inlineInk.Thickness=width==5?12:width==12?2:5;
   inkWidth.Text=width==5?"Bold":width==12?"Thin":"Fine";
  });
  var undo=inkButton("Undo",()=>inlineInk.Step(false));
  var redo=inkButton("Redo",()=>inlineInk.Step(true));
  var clearInk=inkButton("Clear",inlineInk.Wipe);
  Action fit=()=>{
   int w=inkBox.ClientSize.Width,h=inkBox.ClientSize.Height;
   if(w<240||h<100)return;
   int unit=Math.Min(79,(w-8)/6),x=4;
   foreach(var button in new[]{text,eraser,inkWidth,undo,redo,clearInk}){
    button.SetBounds(x,h-32,unit-4,30);x+=unit;
   }
   int rows=h>=212?6:3,rail=rows==6?34:62;
   int pitch=Math.Min(36,(h-37)/rows);
   for(int i=0;i<6;i++)chips[i].SetBounds(2+(i/rows)*29,(h-37-pitch*rows)/2+i%rows*pitch,29,pitch);
   inlineInk.SetBounds(rail,0,w-rail,h-36);
  };
  inkBox.Resize+=(s,e)=>fit();
  composer.Controls.Add(inkBox);
  inkBox.Visible=false;
 }
 void layoutInk(){
  if(!drawingMode||inkBox==null||inkBox.IsDisposed)return;
  int margin=fern?110:3;
  inkBox.SetBounds(3,3,composer.Width-3-margin,composer.Height-6);
  inkBox.BringToFront();
 }
 void drawNote(){
  if(drawingMode){endInk();return;}
  if(inkBox==null||inkBox.IsDisposed||inkDest!=room){
   if(inkBox!=null&&!inkBox.IsDisposed)inkBox.Dispose();
   buildInk();
  }
  inkHidden.Clear();
  foreach(Control c in composer.Controls)if(c.Visible&&c!=inkBox&&c!=sendBtn)inkHidden.Add(c);
  foreach(var c in inkHidden)c.Hide();
  drawingMode=true;inkBox.Show();arrange();inlineInk.Focus();typed=DateTime.MinValue;
 }
 void endInk(){
  if(!drawingMode)return;
  drawingMode=false;inkBox.Hide();arrange();
  foreach(var c in inkHidden)if(!c.IsDisposed)c.Show();
  inkHidden.Clear();if(custom)fitEntry();entry.Focus();
 }
 void sendDrawing(){
  if(!drawingMode||room!=inkDest||!inlineInk.Enabled)return;
  if(busy){info.Text="Refreshing chat. Please try Send again.";return;}
  byte[] bytes=inlineInk.Export();
  if(bytes==null){info.Text="Draw something first.";return;}
  inlineInk.Enabled=false;
  call(new{op="send",to=inkDest,filename="Drawing.png",file=Convert.ToBase64String(bytes)},null,false,inlineInk);
 }
}
