using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;
using System.Collections.Generic;
using System.Linq;
using System.IO;
using System.Threading.Tasks;

partial class Pidge {
 static Color Hex(int n){return Color.FromArgb(255,Color.FromArgb(n));}
 static GraphicsPath Curve(Rectangle r,int radius){
  var p=new GraphicsPath();int d=Math.Min(radius*2,Math.Min(r.Width,r.Height));
  if(d<2){p.AddRectangle(r);return p;}
  p.AddArc(r.Left,r.Top,d,d,180,90);p.AddArc(r.Right-d,r.Top,d,d,270,90);
  p.AddArc(r.Right-d,r.Bottom-d,d,d,0,90);p.AddArc(r.Left,r.Bottom-d,d,d,90,90);
  p.CloseFigure();return p;
 }
 static void Fill(Graphics g,Rectangle r,int radius,Color c){
  if(r.Width<1||r.Height<1)return;
  using(var path=Curve(r,radius))using(var brush=new SolidBrush(c))g.FillPath(brush,path);
 }
 class ActionButton:Button {
  readonly Pidge owner;
  public ActionButton(Pidge p){owner=p;DoubleBuffered=true;}
  protected override void OnPaint(PaintEventArgs e){
   if(owner.style=="classic"){base.OnPaint(e);return;}
   Graphics g=e.Graphics;
   if(Parent!=null){
    var saved=g.Save();g.TranslateTransform(-Left,-Top);
    using(var pe=new PaintEventArgs(g,Bounds))InvokePaintBackground(Parent,pe);
    g.Restore(saved);
   }
   if(owner.custom){owner.paintAction(this,g);return;}
   bool hover=Enabled&&ClientRectangle.Contains(PointToClient(Cursor.Position));
   bool active=owner.night&&Tag as string==owner.room||Text=="Send"||Text=="Save"||Text=="Start Pidge"||Text=="Create account";
   Color face=active?Hex(owner.pocket?0x944568:owner.glass?0x365eae:0x204477):Hex(owner.pocket?0xffe5ed:owner.glass?0xf4fbff:0xe1edfc);
   if(owner.studio)face=active?owner.blue:owner.paper;
   if(hover)face=MouseButtons==MouseButtons.Left?ControlPaint.Dark(face,.08f):ControlPaint.Light(face,.24f);
   g.SmoothingMode=SmoothingMode.AntiAlias;
   var rect=new Rectangle(1,1,Width-2,Height-3);
   int rad=owner.fern||owner.night?3:owner.glass?14:10;
   Fill(g,rect,rad,face);
   using(var path=Curve(rect,rad))using(var pen=new Pen(Focused?owner.blue:Color.FromArgb(75,owner.pocket?Color.Purple:owner.blue),Focused?2:1))g.DrawPath(pen,path);
   TextRenderer.DrawText(g,Text,Font,rect,!Enabled?Color.SlateGray:owner.studio?(active?(owner.night?owner.paper:Color.White):owner.ink):active?Color.White:owner.pocket?owner.ink:Hex(0x203b66),TextFormatFlags.HorizontalCenter|TextFormatFlags.VerticalCenter|TextFormatFlags.NoPrefix|TextFormatFlags.EndEllipsis|TextFormatFlags.SingleLine);
  }
 }
 abstract class Rail:Control {
  protected readonly Pidge host;
  protected int offset,total;
  int grip=-1;
  public Rail(Pidge p){host=p;DoubleBuffered=true;ResizeRedraw=true;TabStop=true;}
  protected int limit { get{return Math.Max(0,total-Height);} }
  protected bool moving {get{return grip>=0;}}
  protected virtual void MoveTo(int y){offset=Math.Max(0,Math.Min(y,limit));Invalidate();}
  protected void Extent(int h,bool end){total=h;MoveTo(end?limit:offset);}
  Rectangle thumb {
   get{
    int track=Math.Max(1,Height-16),size=Math.Min(track,Math.Max(30,(int)((long)track*Height/Math.Max(1,total))));
    return new Rectangle(Width-11,8+(int)((long)offset*(track-size)/Math.Max(1,limit)),7,size);
   }
  }
  protected void Scrollbar(Graphics g){
   if(limit==0)return;
   Fill(g,new Rectangle(Width-11,8,7,Height-16),4,Color.FromArgb(28,host.ink));
   Fill(g,thumb,4,moving?host.ink:Hex(host.pocket?0xb46c90:0x8097bd));
  }
  protected override void OnMouseDown(MouseEventArgs e){
   Focus();base.OnMouseDown(e);
   if(e.Button==MouseButtons.Left&&limit>0&&e.X>=Width-16){
    grip=thumb.Contains(e.Location)?e.Y-thumb.Y:thumb.Height/2;
    Capture=true;OnMouseMove(e);
   }
  }
  protected override void OnMouseMove(MouseEventArgs e){
   base.OnMouseMove(e);
   if(moving)MoveTo((int)((long)(e.Y-8-grip)*limit/Math.Max(1,Height-16-thumb.Height)));
  }
  protected override void OnMouseCaptureChanged(EventArgs e){if(!Capture){grip=-1;Invalidate();}base.OnMouseCaptureChanged(e);}
  protected override void OnMouseWheel(MouseEventArgs e){MoveTo(offset-e.Delta*3/5);}
  protected override bool IsInputKey(Keys k){return k==Keys.Up||k==Keys.Down||base.IsInputKey(k);}
  protected override void OnKeyDown(KeyEventArgs e){
   switch(e.KeyCode){
    case Keys.Up:MoveTo(offset-40);break;case Keys.Down:MoveTo(offset+40);break;
    case Keys.Home:MoveTo(0);break;case Keys.End:MoveTo(limit);break;
    case Keys.PageUp:MoveTo(offset-Height+24);break;case Keys.PageDown:MoveTo(offset+Height-24);break;
    default:base.OnKeyDown(e);return;
   }e.Handled=true;
  }
 }
 class DraftRail:Rail {
  [System.Runtime.InteropServices.DllImport("user32.dll",CharSet=System.Runtime.InteropServices.CharSet.Auto)]
  static extern IntPtr SendMessage(IntPtr h,int msg,IntPtr w,IntPtr l);
  readonly TextBox editor;
  public DraftRail(Pidge owner,TextBox edit):base(owner){
   editor=edit;TabStop=false;BackColor=owner.studio||owner.pixel?owner.paper:Color.White;
   edit.TextChanged+=Sync;edit.KeyUp+=Sync;edit.MouseUp+=Sync;edit.Resize+=Sync;
   edit.MouseWheel+=(s,e)=>{MoveTo(offset-e.Delta*3/5);var a=e as HandledMouseEventArgs;if(a!=null)a.Handled=true;};
  }
  int First(){return (int)SendMessage(editor.Handle,206,IntPtr.Zero,IntPtr.Zero);}
  public void Sync(object sender,EventArgs e){
   if(IsDisposed||editor.IsDisposed||!editor.IsHandleCreated)return;
   int lines=(int)SendMessage(editor.Handle,186,IntPtr.Zero,IntPtr.Zero);
   int visible=Math.Max(1,(editor.ClientSize.Height-2)/editor.Font.Height);
   total=Height+Math.Max(0,lines-visible)*editor.Font.Height;
   offset=Math.Min(limit,First()*editor.Font.Height);
   Invalidate();
  }
  protected override void MoveTo(int y){
   int delta=(int)Math.Round((double)Math.Min(limit,Math.Max(0,y))/editor.Font.Height)-First();
   SendMessage(editor.Handle,182,IntPtr.Zero,(IntPtr)delta);Sync(null,null);
  }
  protected override void OnMouseUp(MouseEventArgs e){base.OnMouseUp(e);editor.Focus();}
  protected override void OnPaint(PaintEventArgs e){e.Graphics.SmoothingMode=SmoothingMode.AntiAlias;Scrollbar(e.Graphics);}
 }
 class BuddyPane:Rail {
  List<R> people=new List<R>();
  int rowHeight {get{return host.plum?59:host.night?51:41;}}
  List<int> starts=new List<int>();
  bool grouped {get{return host.fern||host.night;}}
  string Group(R r){return r.status=="away"?"Away":r.status=="online"?"Online":"Offline";}
  void placePeople(){
   int y=0;starts.Clear();string group="";
   foreach(var p in people){if(grouped&&group!=Group(p)){group=Group(p);y+=30;}starts.Add(y);y+=rowHeight;}
   Extent(y,false);
  }
  void paintPeople(Graphics g){
   string group="";
   for(int i=0;i<people.Count;i++){
    var p=people[i];int y=starts[i]-offset;
    if(grouped&&group!=Group(p)){
     group=Group(p);var head=Box(0,y-30,Width-1,28);
     if(host.fern)Fill(g,head,0,Hex(0xdbe7cf));
     using(var f=host.face(host.fern?7:10,host.fern?10:9))txt(g,(host.fern?"  ▾  "+group:group.ToUpperInvariant())+"   "+people.Count(a=>Group(a)==group),f,host.fern?host.ink:host.dim,head);
    }
    if(y+rowHeight<0||y>=Height)continue;
    host.person(g,p,Box(0,y,Width-(limit>0?16:1),rowHeight-1),host.room==p.id);
   }
   Scrollbar(g);
  }
  public R SelectedItem;
  public BuddyPane(Pidge owner):base(owner){BackColor=Color.White;AccessibleName="Buddies";}
  public void RefreshPeople(IEnumerable<R> rows){
   var id=SelectedItem==null?host.room:SelectedItem.id;
   people=rows.ToList();SelectedItem=people.FirstOrDefault(v=>v.id==id);
   if(host.custom){if(host.plum)people=people.OrderByDescending(v=>v.buddy).ThenByDescending(v=>host.notices.ContainsKey(v.id)).ThenBy(v=>v.status=="online"?0:v.status=="away"?1:2).ToList();if(grouped)people=people.OrderBy(p=>Group(p)=="Online"?0:Group(p)=="Away"?1:2).ToList();placePeople();return;}
   Extent(people.Count*43+6,false);
  }
  protected override void OnResize(EventArgs e){base.OnResize(e);MoveTo(offset);}
  protected override void OnMouseDown(MouseEventArgs e){
   base.OnMouseDown(e);if(moving||e.Button!=MouseButtons.Left)return;
   int i=host.custom?starts.FindIndex(y=>offset+e.Y>=y&&offset+e.Y<y+rowHeight):(offset+e.Y-3)/43;if(i<0||i>=people.Count)return;
   SelectedItem=people[i];Invalidate();host.change(SelectedItem.id);
  }
  protected override void OnKeyDown(KeyEventArgs e){
   if(e.KeyCode==Keys.Enter&&SelectedItem!=null){host.change(SelectedItem.id);return;}
   if((e.KeyCode==Keys.Up||e.KeyCode==Keys.Down)&&people.Count>0){
    int i=Math.Max(0,Math.Min(people.Count-1,people.IndexOf(SelectedItem)+(e.KeyCode==Keys.Up?-1:1)));
    SelectedItem=people[i];if(host.custom){MoveTo(Math.Min(starts[i],Math.Max(offset,starts[i]+rowHeight-Height)));return;}MoveTo(Math.Min(3+i*43,Math.Max(offset,46+i*43-Height)));return;
   }base.OnKeyDown(e);
  }
  protected override void OnPaint(PaintEventArgs e){
   var g=e.Graphics;g.SmoothingMode=SmoothingMode.AntiAlias;
   if(host.custom){paintPeople(g);return;}
   for(int i=0;i<people.Count;i++){
    var r=new Rectangle(4,3+i*43-offset,Width-(limit>0?21:8),42);
    if(r.Bottom<=0||r.Top>=Height)continue;
    bool selected=SelectedItem==people[i];
    if(selected)Fill(g,r,10,host.studio?host.side:Hex(host.pocket?0xffedf4:0xdce9fe));
    host.drawBuddy(people[i],new DrawItemEventArgs(g,Font,r,i,DrawItemState.Default,host.ink,BackColor));
   }
   Scrollbar(g);
  }
 }
 class Conversation:Rail {
  public class Row {
   public R msg;public int fill;public string author,day,name,clock;public Rectangle box,media;public bool mine;
  }
  public readonly List<Row> rows=new List<Row>();
  public static readonly int[] colors={0xffcade,0xffd5b0,0xffed99,0xacecd6,0xb8e1ff,0xddcbff};
  readonly Dictionary<string,Bitmap> pics=new Dictionary<string,Bitmap>();
  readonly HashSet<string> pending=new HashSet<string>();
  readonly Font title;
  public R expanded;
  Bitmap original;
  string typing="";
  int distance;
  bool failed;
  Font lettering(R m){
   string s=m.style??"";
   var flags=FontStyle.Regular;
   if(s.Contains("bold"))flags|=FontStyle.Bold;if(s.Contains("italic"))flags|=FontStyle.Italic;if(s.Contains("underline"))flags|=FontStyle.Underline;
   if(s=="")return (Font)Font.Clone();
   return new Font(s.Contains("mono")?"Consolas":s.Contains("serif")?"Georgia":"Segoe UI",Font.SizeInPoints,flags);
  }
  public Conversation(Pidge p):base(p){
   title=p.studio?p.face(p.night?10:p.bodyIndex,10):p.glass?p.face(p.pairing*2+1,10):new Font("Segoe UI",9,FontStyle.Bold);
   BackColor=p.studio||p.pixel?p.paper:Hex(p.glass?0xf6f8ff:0xf6f5f1);
   AccessibleName="Conversation";
  }
  public void Clear(){ClosePhoto();rows.Clear();typing="";Extent(0,true);ClearImages();}
  void ClearImages(){foreach(var img in pics.Values)img.Dispose();pics.Clear();}
  protected override void Dispose(bool disposing){
   if(disposing){ClearImages();if(original!=null)original.Dispose();title.Dispose();}
   base.Dispose(disposing);
  }
  // Keep a stable alternate tint for people sharing the original Sky default.
  static readonly int[] alternates={0xffcade,0xacecd6,0xddcbff,0xffed99,0xffd5b0,0xd6efa3,0xf2cbff,0xabeee9,0xffbfb7,0xc4ccff};
  static Dictionary<string,int> Tints(R data){
   var result=new Dictionary<string,int>();
   var taken=new HashSet<int>(data.people.Select(p=>colors[Math.Max(0,Math.Min(5,p.color))]));
   foreach(var person in data.people.OrderBy(p=>p.id==data.id?0:1)){
    int tint=colors[Math.Max(0,Math.Min(5,person.color))];
    if(person.color==4&&result.Values.Contains(tint)){
     int index=Array.FindIndex(alternates,c=>!taken.Contains(c));
     if(index<0){
      int hash=0;foreach(char c in person.id)hash=(hash*31+c)%1000003;
      tint=((193+hash%61)<<16)|((196+hash/61%57)<<8)|(196+hash/3477%57);
     }else tint=alternates[index];
    }
    taken.Add(tint);result[person.id]=tint;
   }
   return result;
  }
  public void Set(R data,Dictionary<string,string> names){
   bool follow=limit-offset<=12||rows.Count==0;
   rows.Clear();
   var tints=Tints(data);
   foreach(var m in data.messages)rows.Add(new Row{msg=m,fill=m.color==4&&data.people.Any(p=>p.id==m.author&&p.color==4)?tints[m.author]:colors[Math.Max(0,Math.Min(5,m.color))],mine=m.author==data.id,author=names[m.author]+"   "+DateTimeOffset.FromUnixTimeSeconds(m.stamp).ToLocalTime().ToString("h:mm tt")});
   if(expanded!=null&&!rows.Any(x=>x.msg.file==expanded.file))ClosePhoto();
   foreach(var k in pics.Keys.Where(k=>!rows.Any(x=>x.msg.file==k)).ToArray()){pics[k].Dispose();pics.Remove(k);}
   foreach(var row in rows.Where(x=>x.msg.kind=="photo").Reverse())LoadPreview(row.msg.file);
   LayoutRows(follow);
  }
  public void Typing(string s){
   if(s==typing)return;typing=s;LayoutRows(limit-offset<=12);
  }
  protected override void OnResize(EventArgs e){base.OnResize(e);if(rows!=null)LayoutRows(distance<=12);}
  protected override void OnFontChanged(EventArgs e){base.OnFontChanged(e);if(rows!=null)LayoutRows(limit-offset<=12);}
  void placeChat(bool follow){
   int y=0;string last="";
   using(var g=CreateGraphics())foreach(var r in rows){
    var m=r.msg;var dt=DateTimeOffset.FromUnixTimeSeconds(m.stamp).LocalDateTime;
    var day=dt.Date==DateTime.Today?"Today":dt.Date==DateTime.Today.AddDays(-1)?"Yesterday":dt.ToString("MMM d, yyyy");
    r.day=day!=last?day:"";last=day;if(r.day!="")y+=host.plum?39:38;
    r.clock=dt.ToString("h:mm");r.name=r.mine?"You":r.author.Substring(0,r.author.LastIndexOf("   ",StringComparison.Ordinal));
    int left=host.plum?72:host.night?162:Math.Min(164,26+(int)g.MeasureString(r.name+":",Font).Width);
    int cap=host.plum?Math.Min(580,Width-147):Width-left-(host.night?27:74);
    cap=Math.Max(40,cap);
    Size body;using(var f=lettering(m))body=String.IsNullOrEmpty(m.body)?Size.Empty:Size.Ceiling(SmileText.Layout(g,m.body,f,null,new RectangleF(0,0,cap,0)));
    int w=Math.Min(cap,body.Width+2),h=body.Height;
    if(host.plum)y+=20;
    if(!String.IsNullOrEmpty(m.file)){
     bool pic=m.kind=="photo";int mw=Math.Min(cap,pic?270:(int)g.MeasureString(m.filename,Font).Width+10);
     w=Math.Max(w,mw);int mh=pic?156:Font.Height+8;
     r.media=Box(0,y+h+(host.plum?12:3),mw,mh);h+=mh+6;
    }
    if(host.plum){w=Math.Max(42,w+30);h=Math.Max(43,h+21);}
    r.box=Box(host.plum&&r.mine?Width-26-w:left,y,w,h);
    if(!r.media.IsEmpty)r.media.X=r.box.X+(host.plum?15:0);
    y+=h+(host.plum?14:host.night?19:12);
   }
   int end=y+(typing.Length>0?34:0);
   if(!host.fern&&end<Height){int shift=Height-end;foreach(var row in rows){row.box.Y+=shift;if(!row.media.IsEmpty)row.media.Y+=shift;}end=Height;}
   Extent(end,follow);distance=limit-offset;
  }
  Color pastel(Row r){
   if(r.mine)return host.blue;
   int i=Array.IndexOf(colors,r.fill);
   return Hex(i<0?r.fill:new[]{0xfce2d9,0xf9dfcb,0xffedbe,0xe0ede3,0xd9eaf9,0xe9dff7}[i]);
  }
  void paintChat(Graphics g,Row r,Rectangle b){
   int y=b.Y-(host.plum?20:0);
   if(r.day!=""){
    int mid=Width/2,yy=y-20;
    using(var pen=new Pen(host.line)){int n=host.night?mid-21:95,gap=r.day=="Today"?28:48;g.DrawLine(pen,mid-n,yy,mid-gap,yy);g.DrawLine(pen,mid+gap,yy,mid+n,yy);}
    using(var f=host.face(host.night?10:7,8.5f))txt(g,r.day,f,host.dim,Box(mid-48,yy-12,96,24),true);
   }
   var m=r.msg;
   if(host.plum){
    if(!r.mine&&host.data!=null)host.avatar(g,host.data.people.FirstOrDefault(p=>p.id==m.author),26,y+2,36,BackColor);
    using(var clock=host.face(7,8.5f)){
     int nw=Math.Min(Width-155,TextRenderer.MeasureText(g,r.name,title).Width);
     int start=r.mine?b.Right-55:b.X;
     txt(g,r.name,title,host.ink,Box(start,y-3,nw,18));
     txt(g,r.clock,clock,host.dim,Box(start+(r.mine?32:nw+3),y-3,43,18));
    }
    var color=pastel(r);
    using(var path=new GraphicsPath())using(var paint=new SolidBrush(color)){
     int l=r.mine?34:8,rt=r.mine?8:34;
     path.AddArc(b.Left,b.Top,l,l,180,90);path.AddArc(b.Right-rt,b.Top,rt,rt,270,90);
     path.AddArc(b.Right-34,b.Bottom-34,34,34,0,90);path.AddArc(b.Left,b.Bottom-34,34,34,90,90);
     path.CloseFigure();g.FillPath(paint,path);
    }

   }else{
    int n=(m.author??"").Aggregate(0,(a,v)=>unchecked(a*31+v))&3;
    var c=host.night?(r.mine?host.blue:Hex(new[]{0xff938f,0x7ed6bc,0x9ac7ff,0xdbbafc}[n])):Hex(r.mine?0x1353a1:new[]{0x8c2f4c,0x147653,0x60468b,0x96502b}[n]);
    txt(g,r.clock,title,host.dim,Box(host.night?20:Width-58,y,54,21));
    int x=host.night?78:18;txt(g,r.name+(host.fern?":":""),Font,c,Box(x,y,b.X-x-3,21));
   }
   int pad=host.plum?15:0;
   if(!String.IsNullOrEmpty(m.body))using(var face=lettering(m))using(var brush=new SolidBrush(r.mine&&host.plum?Color.White:host.night?host.ink:(m.style??"").Contains("forest")?Color.DarkGreen:(m.style??"").Contains("navy")?Color.Navy:(m.style??"").Contains("plum")?Color.DarkMagenta:host.ink))
    SmileText.Layout(g,m.body,face,brush,new RectangleF(b.X+pad,b.Y+(host.plum?11:0),b.Width-2*pad,b.Height));
  }
  void LayoutRows(bool follow){
   if(Width<100||Height<10||title==null)return;
   if(host.custom){placeChat(follow);return;}
   int cap=Math.Max(50,(int)(Width*(host.fern||host.night?1:.76))-(host.fern||host.night?61:28)),y=12;
   using(var g=CreateGraphics()){
    foreach(var r in rows){
     var m=r.msg;
     Size body;using(var face=lettering(m))body=String.IsNullOrEmpty(m.body)?Size.Empty:Size.Ceiling(SmileText.Layout(g,m.body,face,null,new RectangleF(0,0,cap,0)));
     int w=Math.Min(cap,Math.Max(body.Width+1,(int)g.MeasureString(r.author,title).Width+3));
     int h=title.Height+15+(body.Height>0?body.Height+5:0);
     if(!String.IsNullOrEmpty(m.file)){
      bool pic=m.kind=="photo";int mw=Math.Min(cap,pic?270:(int)g.MeasureString(m.filename,Font).Width+10);
      w=Math.Max(w,mw);
      int mh=pic?156:Font.Height+8;
      r.media=new Rectangle(0,y+h-2,mw,mh);h+=mh+7;
     }
     h+=5;w+=26;
     r.box=new Rectangle(!host.fern&&!host.night&&r.mine?Width-21-w:13,y,w,h);
     if(!r.media.IsEmpty)r.media.X=r.box.X+13;
     y+=h+(host.night||host.fern?0:10);
    }
   }
   Extent(y+(typing.Length>0?44:0),follow);distance=limit-offset;
  }
  async void LoadPreview(string id){
   if(pics.ContainsKey(id)||!pending.Add(id))return;
   await host.photoSlots.WaitAsync();
   try{
    if(IsDisposed||!rows.Any(r=>r.msg.file==id))return;
    byte[] bytes;
    if(!host.photoCache.TryGetValue(id,out bytes)){
     bytes=await host.client.GetByteArrayAsync("preview/"+id);
     if(host.photoCache.Count>=64)host.photoCache.Remove(host.photoCache.Keys.First());
     host.photoCache[id]=bytes;
    }
    if(IsDisposed||!rows.Any(r=>r.msg.file==id))return;
    using(var stream=new MemoryStream(bytes))using(var img=Image.FromStream(stream))pics[id]=new Bitmap(img);
   }catch(Exception){}finally{pending.Remove(id);host.photoSlots.Release();if(!IsDisposed)Invalidate();}
  }
  static Rectangle Fit(Image img,Rectangle area){
   double k=Math.Min((double)area.Width/img.Width,(double)area.Height/img.Height);
   int w=Math.Max(1,(int)(img.Width*k)),h=Math.Max(1,(int)(img.Height*k));
   return new Rectangle(area.X+(area.Width-w)/2,area.Y+(area.Height-h)/2,w,h);
  }
  static void PaintImage(Graphics g,Image img,Rectangle area){
   var fit=Fit(img,area);var state=g.Save();
   using(var curve=Curve(fit,9))g.SetClip(curve,CombineMode.Intersect);
   g.InterpolationMode=InterpolationMode.HighQualityBicubic;
   g.DrawImage(img,fit);g.Restore(state);
  }
  public async void ViewPhoto(R m){
   expanded=m;failed=false;Invalidate();
   try{
    var bytes=await host.client.GetByteArrayAsync("file/"+m.file);
    if(IsDisposed||expanded!=m)return;
    using(var input=new MemoryStream(bytes))using(var img=Image.FromStream(input)){
     if((long)img.Width*img.Height>32000000)throw new InvalidDataException();
     if(img.PropertyIdList.Contains(274)){
      var rot=new[]{0,0,4,2,6,5,1,7,3};
      int k=BitConverter.ToUInt16(img.GetPropertyItem(274).Value,0);
      if(k<rot.Length)img.RotateFlip((RotateFlipType)rot[k]);
     }
     if(original!=null)original.Dispose();
     original=new Bitmap(img);
    }
   }catch(Exception){if(!IsDisposed&&expanded==m)failed=true;}
   if(!IsDisposed)Invalidate();
  }
  public void ClosePhoto(){
   expanded=null;if(original!=null){original.Dispose();original=null;}Invalidate();
  }
  public R MessageAt(Point p){
   if(expanded!=null)return expanded;
   p.Y+=offset;
   foreach(var row in rows)if(row.box.Contains(p))return row.msg;
   return null;
  }
  public R FileAt(Point p){
   if(expanded!=null)return expanded;
   p.Y+=offset;
   foreach(var row in rows)if(!row.media.IsEmpty&&row.media.Contains(p))return row.msg;
   return null;
  }
  protected override void OnMouseDown(MouseEventArgs e){
   if(expanded!=null){if(e.Button==MouseButtons.Left)ClosePhoto();return;}
   base.OnMouseDown(e);if(moving||e.Button!=MouseButtons.Left)return;
   R m=FileAt(e.Location);if(m!=null&&m.kind=="photo")ViewPhoto(m);else if(m!=null)host.playVoice(m);
  }
  protected override void OnKeyDown(KeyEventArgs e){if(expanded==null)base.OnKeyDown(e);}
  protected override void OnMouseWheel(MouseEventArgs e){if(expanded==null)base.OnMouseWheel(e);}
  protected override void OnMouseMove(MouseEventArgs e){
   base.OnMouseMove(e);R m=FileAt(e.Location);Cursor=m!=null&&m.kind=="photo"?Cursors.Hand:Cursors.Default;
  }
  protected override void OnPaint(PaintEventArgs e){
   var g=e.Graphics;g.SmoothingMode=SmoothingMode.AntiAlias;
   if(expanded!=null){
    g.Clear(Hex(0x1d2032));Bitmap pic;
    if(original!=null||pics.ContainsKey(expanded.file)){
     pic=original??pics[expanded.file];PaintImage(g,pic,new Rectangle(6,5,Width-12,Height-31));
    }
    string label=failed?"Original unavailable   ·   Click to close":original==null?"Loading photo…   ·   Click to close":"Click or Esc to close   ·   Right-click to save";
    TextRenderer.DrawText(g,label,title,new Rectangle(0,Height-25,Width,24),Color.White,TextFormatFlags.HorizontalCenter|TextFormatFlags.VerticalCenter);return;
   }
   distance=limit-offset;
   using(var ink=new SolidBrush(host.ink)){
    if(rows.Count==0&&typing.Length==0)TextRenderer.DrawText(g,"No messages yet",Font,ClientRectangle,host.ink,TextFormatFlags.HorizontalCenter|TextFormatFlags.VerticalCenter);
    foreach(var r in rows){
     var b=r.box;b.Y-=offset;if(b.Bottom<0||b.Top>=Height+(host.custom?66:0))continue;
     var m=r.msg;int rad=host.pixel?10:16;
     if(host.custom){g.TextRenderingHint=System.Drawing.Text.TextRenderingHint.AntiAliasGridFit;paintChat(g,r,b);}else{
     bool flat=host.night||host.fern;
     bool own=host.plum&&r.mine;
     if(!flat)Fill(g,b,rad,own?host.blue:Hex(r.fill));
     int hash=(m.author??"").Aggregate(0,(a,v)=>unchecked(a*31+v))&3;
     Color authorColor=host.night?(r.mine?host.blue:Hex(new[]{0xff938f,0x7ed6bc,0x9ac7ff,0xdbbafc}[hash])):host.fern?(r.mine?Hex(0x1353a1):Hex(new[]{0x8c2f4c,0x147653,0x60468b,0x96502b}[hash])):own?Color.White:host.ink;
     using(var by=new SolidBrush(authorColor))g.DrawString(r.author,title,by,b.X+13,b.Y+7);
     if(!String.IsNullOrEmpty(m.body))using(var face=lettering(m))using(var pen=new SolidBrush(own?Color.White:host.night?host.ink:(m.style??"").Contains("plum")?Color.DarkMagenta:(m.style??"").Contains("forest")?Color.DarkGreen:(m.style??"").Contains("navy")?Color.Navy:host.ink))SmileText.Layout(g,m.body,face,pen,new RectangleF(b.X+13,b.Y+title.Height+12,b.Width-26,b.Height-title.Height-12));
     }
     if(!r.media.IsEmpty){
      var area=r.media;area.Y-=offset;Bitmap img;
      if(pics.TryGetValue(m.file,out img))PaintImage(g,img,area);
      else TextRenderer.DrawText(g,pending.Contains(m.file)?"Loading photo…":m.filename,Font,area,host.plum&&r.mine?Color.White:host.ink,TextFormatFlags.NoPrefix|TextFormatFlags.SingleLine|TextFormatFlags.VerticalCenter|TextFormatFlags.EndEllipsis);
     }
    }
    if(typing.Length>0&&host.custom){
     int x=host.plum?104:20,y=total-offset-34;
     Fill(g,Box(x,y,45,25),13,host.plum?Hex(0xfce2d9):host.side);
     for(int i=0;i<3;i++)g.FillEllipse(ink,x+11+i*9,y+(host.phase==i?7:10),5,5);
     txt(g,typing,title,host.ink,Box(x+55,y,Width-x-75,25));
    }else if(typing.Length>0){
     var rect=new Rectangle(13,total-offset-44,Math.Min(Width-38,(int)g.MeasureString(typing,title).Width+64),34);
     Fill(g,rect,16,host.side);
     TextRenderer.DrawText(g,typing,title,new Rectangle(rect.X+10,rect.Y,rect.Width-52,34),host.ink,TextFormatFlags.VerticalCenter|TextFormatFlags.SingleLine|TextFormatFlags.EndEllipsis|TextFormatFlags.NoPrefix);
     for(int i=0;i<3;i++)g.FillEllipse(ink,rect.Right-34+i*9,rect.Y+(host.phase==i?11:15),5,5);
    }
   }
   Scrollbar(g);
  }
 }
}

static class SmileText {
 static readonly int[] ids={128512,128515,128516,128513,128518,128517,128514,129315,128522,128519,128578,128521,128525,129392,128536,128523,128540,129322,129303,128526,129299,129395,129321,128527,129300,129320,129325,129323,128528,128556,128580,128564,129402,128546,128557,128561,128563,128545,129324,129327,129298,129314,129326,128565,128520,128123,128128,129302,128077,128078,128075,128079,128588,128591,129309,9996,10084,128148,128156,128149,128139,127801,10024,128293,128038,128330,128049,128054,128056,129414,128039,128035,127874,127829,9749,127867,127881,127873,11088,127752};
 static readonly Bitmap[] art=new Bitmap[80];
 public static SizeF Layout(Graphics g,string text,Font font,Brush ink,RectangleF box){
  if(!System.Text.RegularExpressions.Regex.IsMatch(text,@"[\u2600-\u2bff\ud800-\udbff]")){
   if(ink!=null)g.DrawString(text,font,ink,box);
   return g.MeasureString(text,font,(int)box.Width);
  }
  float x=0,y=0,max=0,h=(float)Math.Ceiling(font.GetHeight(g))+3;
  using(var fmt=(StringFormat)StringFormat.GenericTypographic.Clone()){
   fmt.FormatFlags|=StringFormatFlags.MeasureTrailingSpaces;
   var iter=System.Globalization.StringInfo.GetTextElementEnumerator(text);
   while(iter.MoveNext()){
    string t=iter.GetTextElement();
    if(t=="\r"||t=="\uFE0F")continue;
    if(t=="\n"){x=0;y+=h;continue;}
    int id=Array.IndexOf(ids,Char.IsSurrogatePair(t,0)?Char.ConvertToUtf32(t,0):(int)t[0]);
    float w=id<0?g.MeasureString(t,font,PointF.Empty,fmt).Width:h+1;
    if(x>0&&x+w>box.Width+0.01f){x=0;y+=h;}
    if(ink!=null){
     if(id<0)g.DrawString(t,font,ink,box.X+x,box.Y+y,fmt);
     else{
      if(art[id]==null)using(var stream=typeof(Pidge).Assembly.GetManifestResourceStream("smiley"+id))
       using(var image=Image.FromStream(stream))art[id]=new Bitmap(image);
      g.DrawImage(art[id],box.X+x,box.Y+y,h,h);
     }
    }
    x+=w;max=Math.Max(max,x);
   }
  }
  return new SizeF(max,y+h);
 }
}
