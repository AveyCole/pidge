using System;
using System.Linq;
using System.Drawing;
using System.Windows.Forms;
using System.Collections.Generic;
partial class Pidge {
 bool plum,fern,night,studio;
 Form buddyWindow;
 Button buddyToggle;
 readonly List<Button> roomTabs=new List<Button>();
 readonly List<string> recent=new List<string>();
 int bodyIndex{get{return night?9:7;}}
 int logoIndex{get{return night?8:6;}}
 void studioColors(){
  plum=style=="plum";fern=style=="fern";night=style=="nightshift";studio=plum||night||fern;
  blue=Hex(night?0xffd044:plum?0x613b79:fern?0x256145:0x1c437e);
  if(!studio)return;
  paper=Hex(plum?0xfffcf7:fern?0xfffef6:0x192027);
  side=Hex(plum?0xf8eff5:fern?0xedf3e3:0x12181d);
  ink=Hex(plum?0x3a2543:fern?0x233c31:0xfaf4dd);
  bar=plum?Hex(0xeedbed):side;
 }
 void resetStudio(){
  slots.Clear();roomTabs.Clear();buddyToggle=null;
  if(buddyWindow!=null){var old=buddyWindow;buddyWindow=null;old.Dispose();}
 }
 void displayBuddies(){
  if(buddyWindow==null||buddyWindow.IsDisposed)return;
  if(!buddyWindow.Visible){
   var area=Screen.FromControl(this).WorkingArea;
   buddyWindow.Location=new Point(Left>=area.Left+240?Left-239:Math.Min(area.Right-230,Right+8),Math.Max(area.Top,Math.Min(Top,area.Bottom-buddyWindow.Height)));
   buddyWindow.Show(this);
  }
  buddyWindow.WindowState=FormWindowState.Normal;buddyWindow.Activate();
 }
 void styleStudio(){
  if(!studio)return;
  if(key=="")return;
  heading.BackColor=bar;heading.ForeColor=night?ink:blue;
  pals.BackColor=paper;online.ForeColor=ink;
  if(fern){
   buddyWindow=new Form{Text="Pidge   /   Buddies",BackColor=side,ForeColor=ink,Font=Font,Icon=Icon,StartPosition=FormStartPosition.Manual,ClientSize=new Size(225,474),MinimumSize=new Size(241,395),ShowInTaskbar=false,MaximizeBox=false};
   buddyWindow.FormClosing+=(o,e)=>{if(e.CloseReason==CloseReason.UserClosing){e.Cancel=true;((Form)o).Hide();}};
   foreach(var v in Controls.Cast<Control>().Where(c=>c.Left<215&&c.Top>=60&&c!=info).ToArray()){
    buddyWindow.Controls.Add(v);v.Top-=53;
    if(v==pals)v.Anchor=AnchorStyles.Top|AnchorStyles.Bottom|AnchorStyles.Left|AnchorStyles.Right;
    if(v.Text=="Add selected buddy")v.Anchor=AnchorStyles.Bottom|AnchorStyles.Left;
   }
   buddyToggle=button("Buddies",185,14,110,displayBuddies);
   if(IsHandleCreated)BeginInvoke((Action)(()=>{if(fern&&Visible)displayBuddies();}));
  }
  if(night){
   for(int i=0;i<3;i++){
    var tab=button("",196+i*132,14,126,()=>{});
    tab.Click+=(s,e)=>change((string)((Button)s).Tag);
    roomTabs.Add(tab);
   }
   syncTabs();
  }
  layoutStudio();
 }
 void syncTabs(){
  if(!night||roomTabs.Count==0)return;
  if(room!="plaza"){recent.Remove(room);recent.Insert(0,room);}
  if(data!=null)recent.RemoveAll(id=>!data.people.Any(x=>x.id==id));
  for(int i=0;i<roomTabs.Count;i++){
   var c=roomTabs[i];var id=i==0?"plaza":recent.Count>=i?recent[i-1]:null;
   var p=id==null||data==null?null:data.people.FirstOrDefault(x=>x.id==id);
   c.Visible=id=="plaza"||p!=null;c.Tag=id;c.Text=id=="plaza"?"Lobby":p==null?"":p.name;c.Invalidate();
  }
 }
 void studioLayout(Control c,ref Rectangle r,int dx,int dy){
  if(fern){
   if(c==log||c==composer){r.X=14;r.Width+=208;}
   if(c==heading){r.X=301;r.Width=260+dx;}
   if(c==online){r.X=566+dx;r.Width=136;}
  }
  if(night){
   if(c==log||c==composer){r.X=14;if(c==log){r.Y=101;r.Height-=35;}}
   else if(c==heading){r.X=14;r.Y=61;r.Width=618+dx;}
   else if(c==online){r.X=590+dx;r.Width=115;}
   else if(c is Button&&roomTabs.Contains((Button)c))r.X=196+roomTabs.IndexOf((Button)c)*132;
   else if(c==pals||c==search.Parent||c==profileButton||c.Text=="Lobby"||c.Text=="Add selected buddy")r.X+=630+dx;
   else if(c.Text=="Attach"||c.Text=="Send"||c.Text=="Nudge")r.X-=208;
  }
 }
}
