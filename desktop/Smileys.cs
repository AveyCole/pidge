using System;
using System.Drawing;
using System.IO;
using System.Windows.Forms;
partial class Pidge {
 SmileyPopup smileys;
 void ShowSmileys(){
  if(entry==null||entry.IsDisposed||key=="")return;
  if(smileys==null){
   smileys=new SmileyPopup(this);
   Disposed+=(s,e)=>smileys.Dispose();
  }
  smileys.Open(entry);
 }
 sealed class SmileyPopup:ToolStripDropDown {
  sealed class Tile:PictureBox {
   protected override void OnPaint(PaintEventArgs e){
    e.Graphics.InterpolationMode=System.Drawing.Drawing2D.InterpolationMode.HighQualityBicubic;
    if(Image!=null)e.Graphics.DrawImage(Image,4,4,Width-8,Height-8);
   }
  }
  readonly Pidge owner;
  readonly Panel grid=new Panel();
  readonly Label hint=new Label();
  readonly PictureBox[] cells=new PictureBox[80];
  readonly string[] icons="😀 😃 😄 😁 😆 😅 😂 🤣 😊 😇 🙂 😉 😍 🥰 😘 😋 😜 🤪 🤗 😎 🤓 🥳 🤩 😏 🤔 🤨 🤭 🤫 😐 😬 🙄 😴 🥺 😢 😭 😱 😳 😡 🤬 🤯 🤒 🤢 🤮 😵 😈 👻 💀 🤖 👍 👎 👋 👏 🙌 🙏 🤝 ✌️ ❤️ 💔 💜 💕 💋 🌹 ✨ 🔥 🐦 🕊️ 🐱 🐶 🐸 🦆 🐧 🐣 🎂 🍕 ☕ 🍻 🎉 🎁 ⭐ 🌈".Split(' ');
  readonly string[] names="Grin|Happy|Big smile|Beaming|Laughing|Phew|Tears of joy|Rolling with laughter|Blushing|Angel|Smile|Wink|Heart eyes|In love|Kiss|Delicious|Tongue out|Goofy|Hug|Cool|Nerd|Party|Starstruck|Smirk|Thinking|Really?|Giggle|Shhh|Neutral|Awkward|Eye roll|Sleepy|Please|Sad|Sobbing|Scream|Surprised|Angry|Swearing|Mind blown|Fever|Queasy|Sick|Dizzy|Devil|Ghost|Skull|Robot|Thumbs up|Thumbs down|Wave|Applause|Celebrate|Thanks|Handshake|Peace|Heart|Broken heart|Purple heart|Two hearts|Kiss mark|Rose|Sparkles|Fire|Bird|Dove|Cat|Dog|Frog|Duck|Penguin|Chick|Cake|Pizza|Coffee|Cheers|Confetti|Gift|Star|Rainbow".Split('|');
  int cursor;
  TextBox target;
  const int columns=10,step=36;
  public SmileyPopup(Pidge p){
   owner=p;AutoSize=false;Padding=Padding.Empty;Margin=Padding.Empty;
   grid.Size=new Size(columns*step+16,8*step+46);
   grid.AccessibleName="Smileys";grid.TabStop=true;
   hint.Bounds=new Rectangle(12,8*step+10,grid.Width-24,29);
   hint.TextAlign=ContentAlignment.MiddleLeft;grid.Controls.Add(hint);
   for(int i=0;i<cells.Length;i++){
    int n=i;var b=new Tile{Bounds=new Rectangle(8+i%columns*step,8+i/columns*step,step-1,step-1),
     Cursor=Cursors.Hand,
     AccessibleRole=AccessibleRole.PushButton,AccessibleName=names[i]};
    using(var stream=typeof(Pidge).Assembly.GetManifestResourceStream("smiley"+i))
    using(var img=Image.FromStream(stream))b.Image=new Bitmap(img);
    b.MouseEnter+=(s,e)=>Highlight(n);
    b.MouseClick+=(s,e)=>{if(e.Button==MouseButtons.Left)Pick(n);};
    grid.Controls.Add(b);cells[i]=b;
   }
   var host=new ToolStripControlHost(grid){AutoSize=false,Size=grid.Size,Padding=Padding.Empty,Margin=Padding.Empty};
   Items.Add(host);Size=grid.Size;
  }
  protected override void Dispose(bool disposing){
   if(disposing)foreach(var b in cells)if(b!=null&&b.Image!=null){var img=b.Image;b.Image=null;img.Dispose();}
   base.Dispose(disposing);
  }
  void Highlight(int i){
   cells[cursor].BackColor=grid.BackColor;cursor=i;
   cells[i].BackColor=owner.night?Color.FromArgb(84,74,98):Color.FromArgb(211,228,255);
   hint.Text=names[i]+"     ·     "+(i+1)+" / 80          Twemoji  ·  CC BY 4.0";
  }
  public void Open(TextBox t){
   target=t;grid.BackColor=owner.studio?owner.paper:Color.WhiteSmoke;
   hint.ForeColor=owner.studio?owner.ink:Color.MidnightBlue;
   foreach(var b in cells)b.BackColor=grid.BackColor;
   Highlight(0);
   Show(t,new Point(t.ClientSize.Width,0),ToolStripDropDownDirection.AboveLeft);
  }
  public void Pick(int index){
   var t=target;if(!Visible||t==null||t.IsDisposed)return;
   var token=icons[index];
   if(t.TextLength-t.SelectionLength+token.Length>t.MaxLength){hint.Text="Message is full";return;}
   Close(ToolStripDropDownCloseReason.ItemClicked);
   if(t.IsDisposed||t!=owner.entry)return;
   t.SelectedText=token;t.Focus();t.ScrollToCaret();
  }
  protected override bool ProcessCmdKey(ref Message msg,Keys key){
   switch(key){
    case Keys.Left:Highlight((cursor+79)%80);return true;
    case Keys.Right:Highlight((cursor+1)%80);return true;
    case Keys.Up:Highlight((cursor+70)%80);return true;
    case Keys.Down:Highlight((cursor+10)%80);return true;
    case Keys.Enter:case Keys.Space:Pick(cursor);return true;
    case Keys.Escape:Close(ToolStripDropDownCloseReason.Keyboard);return true;
   }
   return base.ProcessCmdKey(ref msg,key);
  }
 }
}