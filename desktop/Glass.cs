using System;
using System.Drawing;
using System.Windows.Forms;
using System.IO;
using System.Runtime.InteropServices;
using System.Drawing.Text;
using System.Drawing.Drawing2D;
partial class Pidge {
 static readonly string[] typeNames={"Bree Serif + Lato","Lilita One + Barlow","Yeseva One + Sarabun"};
 static readonly string[] faces={"BreeSerif","Lato","LilitaOne","Barlow","YesevaOne","Sarabun","fraunces","atkinsonhyperlegible","archivoblack","spacegrotesk","ibmplexmono"};
 static int savedPair(){int i=Array.IndexOf(typeNames,read("glass-type"));return i<0?2:i;}
 int pairing=savedPair();
 Panel composer;
 // Keep the native memory backing GDI+ fonts alive through process exit.
 static IntPtr PinFont(byte[] bytes){
  var ptr=Marshal.AllocCoTaskMem(bytes.Length);
  Marshal.Copy(bytes,0,ptr,bytes.Length);return ptr;
 }
 static readonly PrivateFontCollection[] collections=new PrivateFontCollection[11];
 [DllImport("gdi32.dll")] static extern IntPtr AddFontMemResourceEx(IntPtr data,uint size,IntPtr reserved,out uint count);
 [DllImport("gdi32.dll")] static extern bool RemoveFontMemResourceEx(IntPtr handle);
 Font face(int index,float pt){
  if(collections[index]==null){
   var set=collections[index]=new PrivateFontCollection();

   using(var s=typeof(Pidge).Assembly.GetManifestResourceStream(faces[index]+".ttf")){
    var bytes=new BinaryReader(s).ReadBytes((int)s.Length);
    var ptr=PinFont(bytes);
    uint n;AddFontMemResourceEx(ptr,(uint)bytes.Length,IntPtr.Zero,out n);
    set.AddMemoryFont(ptr,bytes.Length);
   }
  }
  return new Font(collections[index].Families[0],pt);
 }
 void typeMenu(ContextMenuStrip menu){
  var list=new ToolStripMenuItem("Glass lettering");
  for(int i=0;i<3;i++){
   int j=i;var option=new ToolStripMenuItem(typeNames[i]){Checked=pairing==i};
   option.Click+=(s,e)=>{pairing=j;save("glass-type",typeNames[j]);choose("glass");};
   list.DropDownItems.Add(option);
  }
  menu.Items.Add(list);
 }
 static void rounded(Control c,int radius){
  EventHandler shape=(s,e)=>{
   if(c.Width<1||c.Height<1)return;
   using(var path=Curve(c.ClientRectangle,radius)){c.Region=new Region(path);}
  };
  c.SizeChanged+=shape;shape(null,null);
 }
 sealed class LogoButton:Button{
  public LogoButton(){FlatStyle=FlatStyle.Flat;FlatAppearance.BorderSize=0;BackColor=Color.Transparent;Cursor=Cursors.Hand;AccessibleName="Settings";TabStop=true;}
  protected override void OnPaint(PaintEventArgs e){
   e.Graphics.InterpolationMode=System.Drawing.Drawing2D.InterpolationMode.HighQualityBicubic;
   int inset=Capture?3:0;
   var g=e.Graphics;
   g.SmoothingMode=SmoothingMode.AntiAlias;
   float size=Width-inset*2-1, d=size*.56f;
   float a=inset+.5f,b=a+size-d;
   using(var path=new GraphicsPath())
   using(var tile=new Bitmap(Width*4,Height*4)){
    path.AddArc(a,a,d,d,180,90);path.AddArc(b,a,d,d,270,90);
    path.AddArc(b,b,d,d,0,90);path.AddArc(a,b,d,d,90,90);path.CloseFigure();
    using(var hi=Graphics.FromImage(tile)){
     hi.ScaleTransform(4,4);hi.Clear(Parent.BackColor);
     var saved=hi.Save();hi.TranslateTransform(-Left,-Top);
     InvokePaintBackground(Parent,new PaintEventArgs(hi,Bounds));hi.Restore(saved);
     hi.SetClip(path);
     hi.InterpolationMode=InterpolationMode.HighQualityBicubic;
     hi.DrawImage(Image,a-1,a-1,size+2,size+2);
    }
    g.InterpolationMode=InterpolationMode.HighQualityBilinear;g.PixelOffsetMode=PixelOffsetMode.Half;
    g.DrawImage(tile,new Rectangle(-1,-1,Width+2,Height+2));
    if(Focused&&ShowFocusCues)using(var pen=new Pen(SystemColors.Highlight,2))g.DrawPath(pen,path);
   }
  }
 }
 LogoButton pigeon(){
  using(var stream=typeof(Pidge).Assembly.GetManifestResourceStream("pigeon.png"))
  using(var image=Image.FromStream(stream)){
   var pic=put(new LogoButton{Image=new Bitmap(image)},14,10,42,42);
   pic.Disposed+=(s,e)=>pic.Image.Dispose();return pic;
  }
 }
 void findBuddy(){
  var box=put(new Panel{BackColor=pixel||studio?paper:Color.White},14,109,197,34);
  rounded(box,night||fern?3:16);
  search=new Input{BorderStyle=BorderStyle.None,AccessibleName="Find a buddy",BackColor=box.BackColor,ForeColor=ink};
  box.Controls.Add(search);
  search.SetBounds(14,(34-search.PreferredHeight)/2,169,search.PreferredHeight);
  var hint=new Label{Text="Find a buddy...",ForeColor=Color.FromArgb(119,137,158),TextAlign=ContentAlignment.MiddleLeft,Bounds=new Rectangle(12,0,174,34),Cursor=Cursors.IBeam};
  box.Controls.Add(hint);hint.BringToFront();
  hint.Click+=(s,e)=>search.Focus();box.Click+=(s,e)=>search.Focus();
  EventHandler update=(s,e)=>hint.Visible=!studio&&search.TextLength==0&&!search.Focused;
  search.GotFocus+=update;search.LostFocus+=update;
  search.TextChanged+=(s,e)=>{update(s,e);roster();};
 }
}
