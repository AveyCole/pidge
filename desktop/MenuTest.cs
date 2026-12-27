using System;
using System.Drawing;
using System.Windows.Forms;
partial class Pidge {
 public static void CheckMenus(){
  ServerName="test.invalid";
  dir=System.IO.Path.Combine(System.IO.Path.GetTempPath(),Guid.NewGuid().ToString());
  using(var p=new Pidge()){
   p.timer.Stop();p.key="fixture";p.draw();p.ShowInTaskbar=false;
   p.StartPosition=FormStartPosition.Manual;p.Location=new Point(-6000,-6000);Exception failure=null;
   p.Shown+=(sender,args)=>p.BeginInvoke((Action)(()=>{
   p.timer.Stop();
   try{
   foreach(var theme in new[]{"plum","fern","nightshift","classic","glass","post","pocket"}){
    p.choose(theme);p.timer.Stop();
    foreach(var reason in new[]{ToolStripDropDownCloseReason.AppClicked,ToolStripDropDownCloseReason.Keyboard,ToolStripDropDownCloseReason.ItemClicked}){
     p.entry.Text="draft";p.entry.Select(5,0);
     var m=p.pop(p.entry,":)","♥","😂");
     if(reason==ToolStripDropDownCloseReason.ItemClicked)m.Items[2].PerformClick();
     if(m.Visible)m.Close(reason);
     if(m.IsDisposed)throw new Exception("Menu disposed inside the close event");
     Application.DoEvents();
     if(!m.IsDisposed||p.entry.Text!=(reason==ToolStripDropDownCloseReason.ItemClicked?"draft😂":"draft"))throw new Exception("Cleanup or insertion failed");
    }
    foreach(var label in new[]{"Select all","Requests"}){
     var m=p.pop(p.entry,label);
     if(label=="Select all")m.Items[0].PerformClick();
     if(m.Visible)m.Close(ToolStripDropDownCloseReason.AppClicked);
     Application.DoEvents();
     if(!m.IsDisposed)throw new Exception("Leaked menu");
    }
    for(int i=0;i<80;i++){
     p.entry.Text="hello!?";p.entry.Select(5,1);
     p.ShowSmileys();
     if(i==0&&theme=="plum"&&Environment.GetEnvironmentVariable("PIDGE_GRID_CAPTURE")!=null)
      using(var img=new Bitmap(p.smileys.Width,p.smileys.Height)){
       p.smileys.DrawToBitmap(img,new Rectangle(Point.Empty,img.Size));
       img.Save(Environment.GetEnvironmentVariable("PIDGE_GRID_CAPTURE"));
      }
     p.smileys.Pick(i);Application.DoEvents();
     if(!p.entry.Text.StartsWith("hello")||!p.entry.Text.EndsWith("?")||p.entry.Text.Contains("!")||p.smileys.Visible)throw new Exception("grid "+i);
    }
    p.ShowSmileys();p.smileys.Close(ToolStripDropDownCloseReason.AppClicked);Application.DoEvents();
    Console.WriteLine("PASS "+theme);
   }
   }catch(Exception e){failure=e;}finally{p.Close();}
   }));
   Application.Run(p);
   if(failure!=null)throw failure;
  }
 }
}
class MenuRunner {
 [STAThread]public static int Main(){
  Application.SetUnhandledExceptionMode(UnhandledExceptionMode.ThrowException);
  Application.EnableVisualStyles();
  try{Pidge.CheckMenus();GC.Collect();GC.WaitForPendingFinalizers();return 0;}catch(Exception ex){Console.WriteLine(ex.ToString());return 1;}
 }
}