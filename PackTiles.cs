using System;
using System.Drawing;
using System.IO;
class Pack {
 static void Main(){
 using(var w=new StreamWriter("tiles.inc")){
 w.WriteLine("/* desktop/smileys/CREDITS.txt */ static const unsigned short smTiles[80][400]={");
 foreach(string n in File.ReadAllLines("desktop/smileys/order.txt")){
 using(var img=Image.FromFile("desktop/smileys/"+n))
 using(var b=new Bitmap(img,20,20)){
 w.Write("{");
 for(int y=0;y<20;y++)for(int x=0;x<20;x++){
 Color c=b.GetPixel(x,y); w.Write((c.A<98?0:Math.Max(1,((c.R>>3)<<11)|((c.G>>2)<<5)|(c.B>>3)))+",");}
 w.WriteLine("},");}}
 w.WriteLine("};");}}
}
