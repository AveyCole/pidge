package net.pidge.circle;
import android.app.*;import android.content.*;import android.os.*;import android.view.*;import android.widget.*;import android.graphics.*;import android.graphics.drawable.*;import android.net.Uri;import android.util.Base64;
import java.io.*;import java.net.*;import java.util.*;import org.json.*;
public class Pidge extends Activity {
 TextView pill,clear;String typingCaption="";
 int phase=0;
 Runnable pulse=new Runnable(){public void run(){
 if(!live||!chat||pill==null||pill.getVisibility()!=View.VISIBLE)return;
 String dots=new String[]{"● · ·","· ● ·","· · ●"}[phase++%3];pill.setText(studio?dots+"    "+typingCaption:typingCaption+"   "+dots);h.postDelayed(this,240);
 }};
 void showTyping(boolean active){
 if(pill==null)return;
 if(!active){h.removeCallbacks(pulse);pill.setVisibility(View.GONE);}
 else if(pill.getVisibility()!=View.VISIBLE){pill.setVisibility(View.VISIBLE);pulse.run();}
 }
 boolean wasTyping;int seen=-1;
 int directSeq=-1;boolean directWriting;
 boolean directAudio(JSONObject j){
  int seq=j.optInt("dmSeq");boolean active=j.optBoolean("dmTyping");
  String cue=directSeq<0?null:seq>directSeq?"dm-received":active&&!directWriting?"dm-typing":null;
  directSeq=seq;directWriting=active;
  if(cue!=null)sound(cue);
  return cue!=null;
 }
 android.media.MediaPlayer player;
 void sound(String name){
 if(!live)return;
 if(player!=null)player.release();
 player=new android.media.MediaPlayer();
 try(android.content.res.AssetFileDescriptor f=getAssets().openFd(name+".wav")){
 player.setAudioAttributes(new android.media.AudioAttributes.Builder().setUsage(android.media.AudioAttributes.USAGE_NOTIFICATION_EVENT).build());
 player.setDataSource(f.getFileDescriptor(),f.getStartOffset(),f.getLength());player.setOnPreparedListener(p->{if(live)p.start();});player.prepareAsync();
 }catch(Exception ex){android.util.Log.w("Pidge","Audio unavailable",ex);}
 }
 final java.util.concurrent.ExecutorService photoWorkers=java.util.concurrent.Executors.newFixedThreadPool(2);
 final android.util.LruCache<String,Bitmap> pics=new android.util.LruCache<String,Bitmap>(20);
 void inlinePhoto(String id,boolean mine,TextView caption){
  ImageView img=add(list,new ImageView(this),dp(242));
  LinearLayout.LayoutParams lp=(LinearLayout.LayoutParams)img.getLayoutParams();
  lp.gravity=mine?Gravity.RIGHT:Gravity.LEFT;lp.height=dp(162);
  img.setScaleType(ImageView.ScaleType.FIT_CENTER);img.setContentDescription("Shared photo");
  img.setOnClickListener(v->caption.performClick());
  img.setOnLongClickListener(v->{wallChoices(id,mine);return true;});
  Bitmap cached=pics.get(id);if(cached!=null){img.setImageBitmap(cached);return;}
  photoWorkers.execute(()->{
   if(img.getParent()==null)return;
   try{
    HttpURLConnection c=connect("preview/"+id);
    byte[] bytes=read(c.getInputStream());Bitmap bmp=BitmapFactory.decodeByteArray(bytes,0,bytes.length);
    if(bmp==null)throw new IOException();
    pics.put(id,bmp);runOnUiThread(()->img.setImageBitmap(bmp));
   }catch(Exception e){
    try{
     byte[] raw=read(connect("file/"+id).getInputStream());
     BitmapFactory.Options opt=new BitmapFactory.Options();opt.inJustDecodeBounds=true;
     BitmapFactory.decodeByteArray(raw,0,raw.length,opt);
     opt.inJustDecodeBounds=false;opt.inSampleSize=1;
     while(Math.max(opt.outWidth,opt.outHeight)/opt.inSampleSize>1024)opt.inSampleSize*=2;
     Bitmap fallback=BitmapFactory.decodeByteArray(raw,0,raw.length,opt);
     if(fallback==null)throw new IOException();
     pics.put(id,fallback);runOnUiThread(()->img.setImageBitmap(fallback));
    }catch(Exception failed){runOnUiThread(()->{img.setVisibility(View.GONE);caption.setVisibility(View.VISIBLE);caption.setText("Photo unavailable · tap to save");});}
   }
  });
 }
 public void onDestroy(){photoWorkers.shutdownNow();if(player!=null)player.release();super.onDestroy();}
 boolean studio,plum,fern,night;
 int accent,contrast;
 Typeface fontAsset(String id){return Typeface.createFromAsset(getAssets(),id+".ttf");}
 String theme;boolean pixel,pocket;Typeface dot,wordmark,bodyFace,lobbyFace,clockFace;int bar,paper,side;
 void palette(String name){
 theme=name;plum=name.equals("Plum");fern=name.equals("Fern");night=name.equals("Nightshift");studio=plum||fern||night;glass=studio||name.equals("Glass");
 wordmark=fontAsset(night?"archivoblack":studio?"fraunces":"YesevaOne-Regular");
 clockFace=night?fontAsset("ibmplexmono"):null;
 bodyFace=fontAsset(night?"spacegrotesk":studio?"atkinsonhyperlegible":"Sarabun-Regular");
 lobbyFace=night?bodyFace:studio?wordmark:fontAsset("BreeSerif-Regular");pocket=name.equals("Pocket");pixel=pocket||name.equals("Post");
 ink=pocket?0xff432747:pixel?0xff193960:0xff273253;bar=pocket?0xffed93a4:0xff204477;side=pocket?0xfff9d3ca:0xffe4edf6;paper=pocket?0xfffff1eb:0xfffffff6;
 if(studio){
 ink=plum?0xff3a2543:fern?0xff233c31:0xfffaf4dd;
 side=plum?0xfff8eff5:fern?0xffedf3e3:0xff12181d;
 paper=plum?0xfffffcf7:fern?0xfffffef6:0xff192027;
 bar=plum?0xffeedbed:fern?0xffe5eddb:side;
 accent=plum?0xff613b79:fern?0xff256145:0xffffd044;
 contrast=night?0xff12181d:-1;
 }
 }
 void settings(boolean themes){
  Dialog d=new Dialog(this);d.requestWindowFeature(Window.FEATURE_NO_TITLE);
  LinearLayout panel=box(false);skin(panel,0xffe6f5ff,0xfff4faff);
  TextView heading=add(panel,label(themes?"Theme":"Settings"),-1);heading.setTextSize(23);heading.setGravity(17);heading.setTypeface(lobbyFace);heading.setTextColor(studio?ink:0xff19365b);
  if(themes){
   for(String t:new String[]{"Plum","Fern","Nightshift","Classic","Glass","Post","Pocket"}){
    TextView item=btn(panel,t.equals(theme)?t+"   ✓":t,-1,()->{
     d.dismiss();if(t.equals(theme))return;
     String draft=entry==null?"":entry.getText().toString(),filter=find==null?"":find.getText().toString();
     palette(t);pref.edit().putString("theme",theme).apply();draw();
     if(entry!=null)entry.setText(draft);if(find!=null)find.setText(filter);
    });
    if(t.equals("Plum")||t.equals("Fern")||t.equals("Nightshift"))item.setTypeface(fontAsset(t.equals("Nightshift")?"archivoblack":"fraunces"));
    if(t.equals(theme)){flat(item,studio?accent:0xff204477,studio&&!plum?4:18);item.setTextColor(studio?contrast:-1);}
   }
   btn(panel,"Back",-1,()->{d.dismiss();settings(false);});
  }else{
   btn(panel,"Theme   ›",-1,()->{d.dismiss();settings(true);});
   if(!key.isEmpty())btn(panel,"Notifications",-1,()->{d.dismiss();notifications();});
   btn(panel,"Recording credits",-1,()->{
    d.dismiss();try(java.util.Scanner scan=new java.util.Scanner(getAssets().open("Pigeon-Credits.txt"))){
     new AlertDialog.Builder(this).setMessage(scan.useDelimiter("\\A").next()).setPositiveButton("OK",null).show();
    }catch(IOException ignored){}
   });
   if(clear!=null&&clear.isEnabled())btn(panel,"Clear Lobby",-1,()->{d.dismiss();clear.performClick();});
   btn(panel,"Done",-1,d::dismiss);
  }
  ScrollView sc=new ScrollView(this);sc.addView(panel);d.setContentView(sc);d.show();
  d.getWindow().setBackgroundDrawable(new ColorDrawable(Color.TRANSPARENT));
  d.getWindow().setLayout(Math.min(dp(360),getResources().getDisplayMetrics().widthPixels-dp(28)),-2);
 }
 static String BASE=""; String base=BASE,key,room="plaza",last="",download="",secret="";
 SharedPreferences pref; Handler h=new Handler(); boolean glass,busy,live,chat; long typed;
 LinearLayout root,list;ScrollView scroll;TextView info,title; EditText entry,find; JSONObject state;
 int ink=0xff273253;
 int dp(int x){return Math.round(getResources().getDisplayMetrics().density*x);}
 LinearLayout box(boolean row){LinearLayout l=new LinearLayout(this);l.setOrientation(row?0:1);l.setGravity(Gravity.CENTER_VERTICAL);return l;}
 <T extends View>T add(LinearLayout l,T v,int w){LinearLayout.LayoutParams a=new LinearLayout.LayoutParams(w==0&&l.getOrientation()==0?0:w==0?-1:w,w==0&&l.getOrientation()==1?0:-2,w==0?1:0);a.setMargins(dp(3),dp(4),dp(3),dp(4));l.addView(v,a);return v;}
 void skin(View v,int a,int b){if(studio){a=b=v instanceof EditText||v instanceof ScrollView?paper:side;}GradientDrawable g=new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,new int[]{a,b});g.setCornerRadius(dp(fern||night?4:glass?18:1));g.setStroke(dp(1),glass?0x5590b2d3:0xff85858c);v.setBackground(g);if(glass)v.setClipToOutline(true);v.setPadding(dp(10),dp(9),dp(10),dp(9));}
 TextView label(String s){TextView t=new TextView(this);t.setText(s);if(glass)t.setTypeface(bodyFace);else if(pixel)t.setTypeface(Typeface.MONOSPACE);t.setTextSize(pixel?14:16);t.setTextColor(ink);return t;}
 TextView btn(LinearLayout l,String s,int w,Runnable r){TextView t=add(l,label(s),w);skin(t,glass?0xffffffff:0xffefefe9,glass?0xffb3def5:0xffcecec7);if(pixel){skin(t,side,side);t.setTextColor(ink);}t.setGravity(17);t.setMinHeight(dp(44));t.setOnClickListener(v->r.run());return t;}
 EditText field(String hint){EditText e=new EditText(this);if(glass){e.setTypeface(bodyFace);e.setTextSize(16);}else if(pixel)e.setTypeface(Typeface.MONOSPACE);e.setHint(hint);e.setTextColor(ink);e.setHintTextColor(0xff697492);e.setSingleLine();skin(e,-1,-1);return e;}
 JSONObject obj(Object... a){JSONObject j=new JSONObject();try{for(int i=0;i<a.length;i+=2)j.put((String)a[i],a[i+1]);}catch(Exception ignored){}return j;}
 public void onCreate(Bundle b){super.onCreate(b);pref=getSharedPreferences("pidge",0);base=BASE=pref.getString("endpoint","");
 if(base.isEmpty()){
 LinearLayout pane=new LinearLayout(this);pane.setOrientation(LinearLayout.VERTICAL);pane.setPadding(dp(30),dp(42),dp(30),dp(24));pane.setBackgroundColor(0xfff3e6f1);
 TextView title=new TextView(this);title.setText("Pidge  /  Connect to your server");title.setTextSize(25);title.setTextColor(0xff482f63);pane.addView(title);
 EditText host=new EditText(this);host.setSingleLine(true);host.setHint("Trusted HTTPS hostname only");pane.addView(host);
 Button go=new Button(this);go.setText("Connect");pane.addView(go);go.setOnClickListener(v->{String dns=host.getText().toString().trim();
 if(!dns.matches("[A-Za-z0-9-]+([.][A-Za-z0-9-]+)+")){host.setError("Enter just the DNS name");return;}
 pref.edit().putString("endpoint","https://"+dns+"/pidge/").apply();recreate();});setContentView(pane);return;}
 key=pref.getString("key","");lobbyFace=Typeface.createFromAsset(getAssets(),"BreeSerif-Regular.ttf");wordmark=Typeface.createFromAsset(getAssets(),"YesevaOne-Regular.ttf");bodyFace=Typeface.createFromAsset(getAssets(),"Sarabun-Regular.ttf");dot=Typeface.createFromAsset(getAssets(),"dot.ttf");palette(pref.getString("theme",pref.contains("glass")?(pref.getBoolean("glass",true)?"Glass":"Classic"):"Plum"));secret=pref.getString("pending","");draw();}
 void notifications(){
 Dialog d=new Dialog(this);d.requestWindowFeature(Window.FEATURE_NO_TITLE);
 LinearLayout panel=box(false);skin(panel,0xffe6f5ff,0xfff4faff);
 TextView heading=add(panel,label("Notifications"),-1);heading.setTextSize(22);
 add(panel,label("Optional background alerts use a persistent notification and connect directly to your server."),-1);
 CheckBox dm=new CheckBox(this),lobby=new CheckBox(this);
 for(CheckBox v:new CheckBox[]{dm,lobby}){
  add(panel,v,-1);v.setTypeface(bodyFace);v.setTextColor(studio?ink:0xff204477);v.setMinHeight(dp(48));
  v.setText(v==dm?"Direct messages":"Lobby");v.setChecked(pref.getBoolean(v==dm?"dmAlerts":"lobbyAlerts",false));
 }
 btn(panel,"Save",-1,()->{
  SharedPreferences.Editor ed=pref.edit();
  if(!Alerts.enabled(pref))ed.remove("alertCursor");
  ed.putBoolean("dmAlerts",dm.isChecked()).putBoolean("lobbyAlerts",lobby.isChecked()).apply();d.dismiss();
  if(Alerts.enabled(pref)&&!Alerts.allowed(this))requestPermissions(new String[]{Alerts.PERM},92);
  else Alerts.apply(this,pref);
 });
 btn(panel,"Cancel",-1,d::dismiss);
 ScrollView sc=new ScrollView(this);sc.addView(panel);d.setContentView(sc);d.show();
 d.getWindow().setBackgroundDrawable(new ColorDrawable(Color.TRANSPARENT));
 d.getWindow().setLayout(Math.min(dp(390),getResources().getDisplayMetrics().widthPixels-dp(26)),-2);
 }
 public void onRequestPermissionsResult(int code,String[] names,int[] results){
 super.onRequestPermissionsResult(code,names,results);
 if(code==93&&results.length>0&&results[0]==0&&chat)recordClip();
 if(code==92){
 if(!Alerts.allowed(this)){pref.edit().putBoolean("dmAlerts",false).putBoolean("lobbyAlerts",false).apply();Toast.makeText(this,"Allow notifications in Android settings to get alerts.",Toast.LENGTH_LONG).show();}
 Alerts.apply(this,pref);}
 }
 protected void onNewIntent(Intent i){super.onNewIntent(i);setIntent(i);}
 public void onResume(){super.onResume();if(base.isEmpty())return;live=true;Alerts.visible=true;
 Alerts.apply(this,pref);String to=getIntent().getStringExtra("conversation");getIntent().removeExtra("conversation");
 if(!key.isEmpty()&&to!=null&&to.matches("plaza|[a-f0-9]{10}|g[a-f0-9]{9}")&&(!chat||!room.equals(to))){
 if(chat&&entry!=null&&entry.length()>0)Toast.makeText(this,"Finish your draft before switching chats.",Toast.LENGTH_SHORT).show();
 else open(to);}
 tick.run();}
 public void onPause(){super.onPause();if(recording!=null)recording.dismiss();Alerts.visible=false;live=false;showTyping(false);h.removeCallbacks(tick);}
 Runnable tick=new Runnable(){public void run(){if(!busy&&!preparingFile){if(!key.isEmpty())api(obj("op","sync","typing",chat&&System.currentTimeMillis()-typed<3500));else if(!secret.isEmpty())api(obj("op","poll","secret",secret));}if(live)h.postDelayed(this,3000);}};
 String avatarDraft;
 ImageView preview;
 void picture(ImageView img,String raw){
 img.setImageDrawable(null);
 if(raw==null||raw.isEmpty())return;
 try{byte[] bytes=Base64.decode(raw.substring(raw.indexOf(',')+1),Base64.DEFAULT);
 BitmapFactory.Options opt=new BitmapFactory.Options();opt.inJustDecodeBounds=true;BitmapFactory.decodeByteArray(bytes,0,bytes.length,opt);
 if(opt.outWidth>1024||opt.outHeight>1024)return;
 img.setImageBitmap(BitmapFactory.decodeByteArray(bytes,0,bytes.length));}catch(Exception ignored){}
 }
 void profile(){
 if(state==null){info.setText("Waiting for your profile…");return;}
 JSONArray people=state.optJSONArray("people");JSONObject self=null;
 for(int i=0;i<people.length();i++)if(people.optJSONObject(i).optString("id").equals(state.optString("id")))self=people.optJSONObject(i);
 if(self==null)return;
 final JSONObject me=self;
 Dialog d=new Dialog(this);d.requestWindowFeature(Window.FEATURE_NO_TITLE);
 LinearLayout panel=box(false);skin(panel,pixel?side:glass?0xffd6edff:0xffdeded8,pixel?paper:glass?0xfff4fbff:0xffdeded8);
 TextView heading=add(panel,label("Profile  ·  "+me.optString("name")),-1);heading.setTypeface(glass?Typeface.create(bodyFace,Typeface.BOLD):Typeface.DEFAULT_BOLD);heading.setTextSize(19);
 avatarDraft=me.optString("avatar");preview=add(panel,new ImageView(this),-1);preview.getLayoutParams().height=dp(90);picture(preview,avatarDraft);
 LinearLayout tools=add(panel,box(true),-1);
 btn(tools,"Choose photo",0,()->startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT).setType("image/*").addCategory(Intent.CATEGORY_OPENABLE),3));
 btn(tools,"Remove",0,()->{avatarDraft="";picture(preview,"");});
 add(panel,label("Away message"),-1);
 EditText away=add(panel,field("Leave blank for online"),-1);away.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(60)});away.setText(me.optString("away"));
 LinearLayout actions=add(panel,box(true),-1);
 btn(actions,"Cancel",0,d::dismiss);
 btn(actions,"Save",0,()->{if(busy){Toast.makeText(this,"Connecting… Tap Save again shortly",Toast.LENGTH_SHORT).show();return;}api(obj("op","profile","name",me.optString("name"),"away",away.getText().toString().trim(),"avatar",avatarDraft,"color",me.optInt("color")));d.dismiss();});
 ScrollView wrap=new ScrollView(this);wrap.addView(panel);d.setContentView(wrap);d.show();d.getWindow().setLayout(Math.min(dp(420),getResources().getDisplayMetrics().widthPixels-dp(26)),-2);
 }
 void selectPhoto(Uri uri){
 try{
 BitmapFactory.Options opt=new BitmapFactory.Options();opt.inJustDecodeBounds=true;
 try(InputStream in=getContentResolver().openInputStream(uri)){BitmapFactory.decodeStream(in,null,opt);}
 if(opt.outWidth<1||opt.outHeight<1)throw new IOException();
 opt.inJustDecodeBounds=false;opt.inSampleSize=1;
 while(Math.max(opt.outWidth,opt.outHeight)/opt.inSampleSize>768)opt.inSampleSize*=2;
 Bitmap src;try(InputStream in=getContentResolver().openInputStream(uri)){src=BitmapFactory.decodeStream(in,null,opt);}
 Bitmap square=android.media.ThumbnailUtils.extractThumbnail(src,96,96);
 ByteArrayOutputStream bytes=new ByteArrayOutputStream();square.compress(Bitmap.CompressFormat.JPEG,85,bytes);
 avatarDraft="data:image/jpeg;base64,"+Base64.encodeToString(bytes.toByteArray(),Base64.NO_WRAP);picture(preview,avatarDraft);
 }catch(Exception e){Toast.makeText(this,"Choose a readable photo",Toast.LENGTH_SHORT).show();}
 }
 boolean bubbles(){return glass&&chat;}
 void flat(View v,int color,int radius){
  GradientDrawable shape=new GradientDrawable();shape.setColor(color);shape.setCornerRadius(dp(radius));
  v.setBackground(shape);v.setClipToOutline(true);
 }
 void headerAction(TextView v){
  v.setBackground(null);v.setTextColor(-1);v.setTextSize(24);v.setMinWidth(dp(40));v.setPadding(0,0,0,0);
 }
 TextView bubble(JSONObject m,String name,JSONObject person,boolean mine,String file,Map<String,Bitmap> cache){
  String id=m.optString("author");
  int[] colors={0xffffcede,0xffffd5b0,0xffffe3a2,0xffb8f1db,0xffc5e4ff,0xffe5dbff};
  int idx=m.optInt("color",4);if(idx==4||idx<0||idx>=6)idx=Math.floorMod(id.hashCode(),colors.length);
  int tint=plum?new int[]{0xfffce2d9,0xfff9dfcb,0xffffedbe,0xffe0ede3,0xffd9eaf9,0xffe9dff7}[idx]:colors[idx];
  LinearLayout row=add(list,box(true),-1);row.setGravity(Gravity.TOP);
  if(!mine){
   FrameLayout av=add(row,new FrameLayout(this),dp(42));av.getLayoutParams().height=dp(42);
   ((LinearLayout.LayoutParams)av.getLayoutParams()).topMargin=dp(plum?1:26);
   TextView initial=label(name.isEmpty()?"?":name.substring(0,name.offsetByCodePoints(0,1)).toUpperCase(Locale.US));
   if(plum){initial.setTypeface(wordmark);flush(av);}initial.setGravity(17);initial.setTextSize(19);flat(initial,tint,20);av.addView(initial,dp(38),dp(38));
   if(person!=null){
    String raw=person.optString("avatar","");
    if(!raw.isEmpty()){
     ImageView img=new ImageView(this);img.setScaleType(ImageView.ScaleType.CENTER_CROP);
     if(!cache.containsKey(id)){picture(img,raw);cache.put(id,img.getDrawable() instanceof BitmapDrawable?((BitmapDrawable)img.getDrawable()).getBitmap():null);}
     Bitmap bitmap=cache.get(id);if(bitmap!=null){img.setImageBitmap(bitmap);flat(img,tint,20);av.addView(img,dp(38),dp(38));}
    }
    if(person.optString("status").equals("online")){
     View dot=new View(this);flat(dot,0xff249868,6);av.addView(dot,new FrameLayout.LayoutParams(dp(11),dp(11),Gravity.BOTTOM|Gravity.RIGHT));
    }
   }
  }
  LinearLayout column=add(row,box(false),0);column.setGravity(mine?Gravity.RIGHT:Gravity.LEFT);
  String clock=android.text.format.DateFormat.getTimeFormat(this).format(new Date(m.optLong("stamp")*1000L));
  TextView meta=add(column,label((mine?"You":name)+"   ·   "+clock),-2);meta.setTextSize(14);meta.setTextColor(0xff586d89);
  String msg=m.optString("body");if(!file.isEmpty()&&!"photo".equals(m.optString("kind")))msg+=(msg.isEmpty()?"":"\n")+"↓ "+m.optString("filename");
  TextView bubble=add(column,label(msg),-2);if(msg.isEmpty()&&"photo".equals(m.optString("kind")))bubble.setVisibility(View.GONE);bubble.setMaxWidth(dp(286));bubble.setTextSize(17);
  flat(bubble,mine?(plum?accent:0xff2956a4):tint,18);bubble.setTextColor(mine?-1:plum?ink:0xff19365b);bubble.setPadding(dp(16),dp(11),dp(16),dp(12));
  if(plum){
   flush(column);flush(meta);flush(bubble);
   meta.setTextSize(13);meta.setTextColor(ink);meta.setPadding(0,0,0,dp(4));
   String stamp=new java.text.SimpleDateFormat("h:mm",Locale.US).format(new Date(m.optLong("stamp")*1000L));
   String author=mine?"You":name;
   android.text.SpannableString by=new android.text.SpannableString(author+"   "+stamp);
   by.setSpan(new android.text.style.ForegroundColorSpan(faded()),author.length(),by.length(),33);
   by.setSpan(new android.text.style.RelativeSizeSpan(.84f),author.length(),by.length(),33);meta.setText(by);
   bubble.setTextSize(16);bubble.setPadding(dp(13),dp(10),dp(13),dp(10));
   float a=dp(17),b=dp(4);bubble.setClipToOutline(false);
   ((GradientDrawable)bubble.getBackground()).setCornerRadii(new float[]{mine?a:b,mine?a:b,mine?b:a,mine?b:a,a,a,a,a});
  }
  return bubble;
 }
void wallChoices(String id,boolean mine){
  Dialog d=new Dialog(this);d.requestWindowFeature(Window.FEATURE_NO_TITLE);
  LinearLayout panel=box(false);skin(panel,0xffdeefff,0xfff5faff);
  TextView head=add(panel,label("Chat background"),-1);head.setGravity(17);head.setTypeface(lobbyFace);
  java.util.LinkedHashMap<String,String> options=new java.util.LinkedHashMap<>();
  boolean owner=state!=null&&state.optBoolean("owner"),offered=state!=null&&state.optBoolean("offered");
  if(!id.isEmpty()){
   options.put("Use this photo for me","paper "+id);
   if(owner&&mine)options.put("Offer this photo to this chat","sharewall "+id);
  }else add(panel,label("Hold a chat photo to choose it."),-1);
  if(offered)options.put("Use shared photo","followwall");
  if(owner&&offered)options.put("Stop sharing","unsharewall");
  for(String name:new String[]{"Mint","Peach","Sky","Lilac","Off"})options.put(name,"wall "+name.toLowerCase(java.util.Locale.ROOT));
  for(String name:options.keySet())btn(panel,name,-1,()->{d.dismiss();runTool(room,options.get(name));});
  btn(panel,"Cancel",-1,d::dismiss);ScrollView sc=new ScrollView(this);sc.addView(panel);d.setContentView(sc);d.show();
 }
 String loadingPaper="";
 void showPaper(String id){
  if(id.isEmpty())return;
  Bitmap pic=pics.get(id);
  if(pic!=null){
   android.graphics.drawable.BitmapDrawable bg=new android.graphics.drawable.BitmapDrawable(getResources(),pic){
    public void draw(Canvas canvas){
     Rect r=getBounds();float scale=Math.max(r.width()/(float)pic.getWidth(),r.height()/(float)pic.getHeight());
     float w=pic.getWidth()*scale,h=pic.getHeight()*scale;
     canvas.save();canvas.clipRect(r);canvas.drawBitmap(pic,null,new RectF(r.centerX()-w/2,r.centerY()-h/2,r.centerX()+w/2,r.centerY()+h/2),getPaint());canvas.restore();
    }
   };
   scroll.setBackground(bg);return;
  }
  if(loadingPaper.equals(id))return;
  loadingPaper=id;photoWorkers.execute(()->{
   try{byte[] bytes=read(connect("preview/"+id).getInputStream());Bitmap bmp=BitmapFactory.decodeByteArray(bytes,0,bytes.length);if(bmp!=null)pics.put(id,bmp);}catch(Exception ignored){}
   runOnUiThread(()->{if(id.equals(loadingPaper))loadingPaper="";if(chat&&state!=null&&id.equals(state.optString("paper"))&&pics.get(id)!=null)showPaper(id);});
  });
 }
 class Sketch extends View {
  Bitmap sheet=Bitmap.createBitmap(768,384,Bitmap.Config.ARGB_8888);
  Canvas page=new Canvas(sheet);
  final Paint pen=new Paint(Paint.ANTI_ALIAS_FLAG);
  final ArrayDeque<Bitmap> undo=new ArrayDeque<>(),redo=new ArrayDeque<>();
  final boolean dark=night;int pointer=-1,brush=5;float x,y;boolean rubber;
  Sketch(){super(Pidge.this);pen.setStrokeCap(Paint.Cap.ROUND);pen.setColor(night?0xfffaf4dd:0xff242039);setContentDescription("Drawing paper");}
  void stash(ArrayDeque<Bitmap> stack){
   if(stack.size()==10)stack.removeFirst().recycle();
   stack.addLast(sheet.copy(Bitmap.Config.ARGB_8888,false));
  }
  void remember(){while(!redo.isEmpty())redo.pop().recycle();stash(undo);}
  void step(boolean forward){
   ArrayDeque<Bitmap> from=forward?redo:undo;
   if(this==sendingPad||pointer>=0||from.isEmpty())return;
   stash(forward?undo:redo);Bitmap old=from.removeLast();sheet.eraseColor(0);fitInk(page,old);old.recycle();invalidate();
  }
  void clear(){if(this!=sendingPad&&pointer<0){remember();sheet.eraseColor(0);invalidate();}}
  void fitInk(Canvas c,Bitmap b){
   float k=Math.min(c.getWidth()/(float)b.getWidth(),c.getHeight()/(float)b.getHeight());
   float x=(c.getWidth()-b.getWidth()*k)/2,y=(c.getHeight()-b.getHeight()*k)/2;
   c.drawBitmap(b,null,new RectF(x,y,c.getWidth()-x,c.getHeight()-y),new Paint(Paint.FILTER_BITMAP_FLAG));
  }
  void fitSheet(){
   if(getWidth()<2||getHeight()<2)return;
   float ratio=getWidth()/(float)getHeight();
   int w=Math.max(1,Math.min(1536,Math.min(Math.round(720*ratio),Math.max(768,Math.round(384*ratio))))),h=Math.max(1,Math.round(w/ratio));
   if(sheet.getWidth()==w&&sheet.getHeight()==h)return;
   Bitmap old=sheet;sheet=Bitmap.createBitmap(w,h,Bitmap.Config.ARGB_8888);page=new Canvas(sheet);
   fitInk(page,old);
  }
  void renderNote(Canvas c){
   c.drawColor(side);Paint line=new Paint();line.setColor(night?0xff34424b:fern?0xffcadacb:plum?0xffe4d7e4:0xffcadbe9);
   int spacing=Math.max(22,Math.round(dp(22)*sheet.getHeight()/(float)getHeight()));
   line.setStrokeWidth(Math.max(1f,spacing/28f));
   for(int j=spacing;j<sheet.getHeight();j+=spacing)c.drawLine(0,j,sheet.getWidth(),j,line);
   c.drawBitmap(sheet,0,0,null);
  }
  protected void onDraw(Canvas c){
   if(pointer<0)fitSheet();
   c.save();c.scale(getWidth()/(float)sheet.getWidth(),getHeight()/(float)sheet.getHeight());renderNote(c);c.restore();
  }
  void move(float u,float v){u*=sheet.getWidth()/(float)getWidth();v*=sheet.getHeight()/(float)getHeight();page.drawLine(x,y,u,v,pen);x=u;y=v;}
  void finish(){pointer=-1;getParent().requestDisallowInterceptTouchEvent(false);}
  public boolean onTouchEvent(MotionEvent e){
   if(this==sendingPad)return true;int action=e.getActionMasked();
   if(action==MotionEvent.ACTION_DOWN){
    fitSheet();pointer=e.getPointerId(0);getParent().requestDisallowInterceptTouchEvent(true);remember();
    boolean erase=rubber||e.getToolType(0)==MotionEvent.TOOL_TYPE_ERASER||(e.getButtonState()&MotionEvent.BUTTON_SECONDARY)!=0;
    pen.setStrokeWidth((erase?Math.max(26,brush*3):brush)*dp(1)*sheet.getWidth()/(2f*getWidth()));
    pen.setXfermode(erase?new PorterDuffXfermode(PorterDuff.Mode.CLEAR):null);
    x=e.getX()*sheet.getWidth()/getWidth();y=e.getY()*sheet.getHeight()/getHeight();page.drawPoint(x,y,pen);invalidate();return true;
   }
   if(action==MotionEvent.ACTION_CANCEL){finish();return true;}
   int index=e.findPointerIndex(pointer);if(index<0)return true;
   boolean end=action==MotionEvent.ACTION_UP||(action==MotionEvent.ACTION_POINTER_UP&&e.getActionIndex()==index);
   if(action==MotionEvent.ACTION_MOVE||end){
    for(int i=0;i<e.getHistorySize();i++)move(e.getHistoricalX(index,i),e.getHistoricalY(index,i));
    move(e.getX(index),e.getY(index));invalidate();if(end)finish();
   }
   return true;
  }
 }
 LinearLayout textFoot,inkFoot;
 Sketch draftInk;
 String inkRoom;
 JSONObject outgoingInk;
 Sketch sendingPad;
 void textMode(boolean focus){
  if(inkFoot==null)return;
  ViewGroup parent=(ViewGroup)inkFoot.getParent();
  if(parent!=null)parent.removeView(inkFoot);
  inkFoot=null;textFoot.setVisibility(View.VISIBLE);
  if(focus){
   entry.requestFocus();
   entry.post(()->{if(entry!=null&&entry.isShown())((android.view.inputmethod.InputMethodManager)getSystemService(INPUT_METHOD_SERVICE)).showSoftInput(entry,android.view.inputmethod.InputMethodManager.SHOW_IMPLICIT);});
  }
 }
 void settleInk(JSONObject q,boolean delivered){
  if(q!=outgoingInk)return;
  Sketch old=sendingPad;outgoingInk=null;sendingPad=null;
  if(delivered){old.sheet.eraseColor(0);old.undo.clear();old.redo.clear();old.invalidate();}
  if(delivered&&old==draftInk&&inkFoot!=null)scroll.post(()->scroll.fullScroll(View.FOCUS_DOWN));
 }
 void sketch(){
  if(!chat||textFoot==null)return;
  if(inkFoot!=null){textMode(true);return;}
  final String dest=room;
  if(!dest.equals(inkRoom)||draftInk==null||draftInk.dark!=night){draftInk=new Sketch();inkRoom=dest;}
  final Sketch pad=draftInk;
  if(pad.getParent()!=null)((ViewGroup)pad.getParent()).removeView(pad);
  pad.pointer=-1;
  boolean follow=!scroll.canScrollVertically(1);
  typed=0;entry.clearFocus();
  ((android.view.inputmethod.InputMethodManager)getSystemService(INPUT_METHOD_SERVICE)).hideSoftInputFromWindow(entry.getWindowToken(),0);
  LinearLayout parent=(LinearLayout)textFoot.getParent();
  LinearLayout p=inkFoot=box(false);p.setPadding(dp(5),dp(3),dp(5),dp(4));
  textFoot.setVisibility(View.GONE);
  parent.addView(p,parent.indexOfChild(textFoot)+1,new LinearLayout.LayoutParams(-1,-2));
  LinearLayout top=box(true);p.addView(top,-1,dp(95));
  LinearLayout colors=box(false);top.addView(colors,dp(64),-1);
  flat(pad,side,plum?16:glass?9:4);
  top.addView(pad,new LinearLayout.LayoutParams(0,-1,1));
  Runnable resize=()->{
   if(p!=inkFoot)return;
   int ht=Math.min(dp(245),Math.max(dp(85),(parent.getHeight()-parent.getPaddingTop()-parent.getPaddingBottom()-dp(145))/2));
   if(top.getLayoutParams().height!=ht||p.getLayoutParams().height!=ht+dp(55)){
    p.setLayoutParams(new LinearLayout.LayoutParams(-1,ht+dp(55)));top.setLayoutParams(new LinearLayout.LayoutParams(-1,ht));if(follow)scroll.post(()->scroll.fullScroll(View.FOCUS_DOWN));}
  };
  View.OnLayoutChangeListener adapt=(v,l,t,r,b,ol,ot,or,ob)->resize.run();
  parent.addOnLayoutChangeListener(adapt);
  p.addOnAttachStateChangeListener(new View.OnAttachStateChangeListener(){
   public void onViewAttachedToWindow(View v){}
   public void onViewDetachedFromWindow(View v){parent.removeOnLayoutChangeListener(adapt);}
  });
  p.post(resize);
  int[] palette=night?new int[]{0xfffaf4dd,0xffff88b6,0xffffae6a,0xff67debb,0xff81baff,0xffc6a5ff}:new int[]{0xff242039,0xffbd3272,0xffc35c19,0xff247661,0xff356dcc,0xff7853bb};
  String[] names={"Ink","Berry","Orange","Forest","Blue","Purple"};
  LinearLayout row=box(true);p.addView(row,-1,dp(48));
  btn(row,"Text",0,()->textMode(true));
  TextView erase=btn(row,"Erase",0,()->{});
  TextView size=btn(row,pad.brush==2?"Thin":pad.brush==5?"Fine":"Bold",0,()->{});
  size.setOnClickListener(v->{pad.brush=pad.brush==5?12:pad.brush==12?2:5;size.setText(pad.brush==2?"Thin":pad.brush==5?"Fine":"Bold");});
  View[] swatches=new View[6];
  Runnable mark=()->{
   erase.setTextColor(pad.rubber?(studio?contrast:-1):ink);flat(erase,pad.rubber?(studio?accent:0xff19365b):side,10);
   for(int i=0;i<6;i++){
    boolean selected=!pad.rubber&&pad.pen.getColor()==palette[i];
    swatches[i].setSelected(selected);GradientDrawable dot=new GradientDrawable();dot.setShape(GradientDrawable.OVAL);
    dot.setColor(palette[i]);if(selected)dot.setStroke(dp(2),night?Color.BLACK:Color.WHITE);
    swatches[i].setBackground(dot);
    View halo=(View)swatches[i].getParent();
    flat(halo,selected?palette[i]:Color.TRANSPARENT,20);
   }
  };
  erase.setOnClickListener(v->{if(pad.pointer<0){pad.rubber=!pad.rubber;mark.run();}});
  for(int i=0;i<6;i++){
   final int n=i;FrameLayout tile=new FrameLayout(this);
   if(i%2==0)colors.addView(box(true),new LinearLayout.LayoutParams(-1,0,1));
   ((LinearLayout)colors.getChildAt(i/2)).addView(tile,new LinearLayout.LayoutParams(0,-1,1));
   FrameLayout halo=new FrameLayout(this);tile.addView(halo,new FrameLayout.LayoutParams(dp(24),dp(24),Gravity.CENTER));
   View dot=swatches[i]=new View(this);halo.addView(dot,new FrameLayout.LayoutParams(dp(20),dp(20),Gravity.CENTER));
   tile.setContentDescription(names[i]);tile.setOnClickListener(v->{if(pad.pointer>=0)return;pad.rubber=false;pad.pen.setColor(palette[n]);mark.run();});
  }
  btn(row,"Undo",0,()->pad.step(false));btn(row,"Redo",0,()->pad.step(true));btn(row,"Clear",0,pad::clear);
  btn(row,"Send",0,()->{
   if(outgoingInk!=null){noticeFile("Sending your drawing…");return;}
   if(pad.pointer>=0)return;
   pad.fitSheet();Bitmap note=Bitmap.createBitmap(pad.sheet.getWidth(),pad.sheet.getHeight(),Bitmap.Config.ARGB_8888);
   if(note.sameAs(pad.sheet)){note.recycle();noticeFile("Draw something first");return;}
   pad.renderNote(new Canvas(note));ByteArrayOutputStream bytes=new ByteArrayOutputStream();note.compress(Bitmap.CompressFormat.PNG,100,bytes);note.recycle();
   sendingPad=pad;outgoingInk=obj("op","send","filename","Drawing.png","file",Base64.encodeToString(bytes.toByteArray(),Base64.NO_WRAP));sendWhenReady(outgoingInk,dest);
  });
  for(int i=0;i<row.getChildCount();i++){TextView b=(TextView)row.getChildAt(i);b.setPadding(0,0,0,0);b.setTextSize(13);b.setSingleLine();b.setMinWidth(0);b.setMinHeight(0);b.getLayoutParams().height=dp(42);b.setTextColor(i==6?(studio?contrast:-1):ink);flat(b,i==6?(studio?accent:0xff19365b):side,10);((LinearLayout.LayoutParams)b.getLayoutParams()).setMargins(dp(1),dp(4),dp(1),0);}
  mark.run();row.getChildAt(6).setContentDescription("Send drawing");
 }
 class ToolPage {
  Dialog dialog=new Dialog(Pidge.this); LinearLayout panel=box(false);String dest=room;
  ToolPage(String title,boolean sub){
   dialog.requestWindowFeature(Window.FEATURE_NO_TITLE);
   flat(panel,paper,18);panel.setPadding(dp(12),dp(10),dp(12),dp(12));
   LinearLayout head=add(panel,box(true),-1);
   if(sub)btn(head,"‹",dp(44),()->go(Pidge.this::tools));
   TextView label=add(head,label(title),0);label.setTextSize(19);label.setTypeface(lobbyFace);label.setTextColor(ink);label.setGravity(17);
   btn(head,"×",dp(44),dialog::dismiss).setContentDescription("Close");
  }
  void go(Runnable next){dialog.dismiss();if(chat&&dest.equals(room))next.run();}
  void action(String label,Runnable next){
   TextView b=btn(panel,label,-1,()->go(next));flat(b,side,12);b.setTextColor(ink);b.setGravity(Gravity.CENTER_VERTICAL|Gravity.START);b.setPadding(dp(13),dp(7),dp(10),dp(7));
  }
  void send(String label,String op){action(label,()->runTool(dest,op));}
  void ask(String label,String prompt,String op,int max){action(label,()->{
   ToolPage form=new ToolPage(label,true);
   EditText input=add(form.panel,field(prompt),-1);input.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(max)});
   input.setSingleLine();input.setTextSize(16);
   TextView submit=btn(form.panel,label,-1,()->{
    String value=input.getText().toString().trim();
    if(value.isEmpty()){input.setError(prompt);return;}
    if((op.equals("stamp")||op.equals("use"))&&!value.matches("[a-zA-Z0-9_]{1,16}")){input.setError("Use letters, numbers or underscores");return;}
    if(op.equals("room")&&!value.matches("[\\p{L}\\p{N}_ .!?-]+")){input.setError("Use a short name without symbols");return;}
    form.go(()->runTool(dest,op+" "+value));
   });
   input.setOnEditorActionListener((v,i,e)->{submit.performClick();return true;});
   form.show();input.requestFocus();form.dialog.getWindow().setSoftInputMode(4);
  });}
  void show(){
   ScrollView sc=new ScrollView(Pidge.this);sc.addView(panel);dialog.setContentView(sc);dialog.show();
   Window win=dialog.getWindow();win.setBackgroundDrawable(new ColorDrawable(Color.TRANSPARENT));
   win.setLayout(Math.min(dp(390),getResources().getDisplayMetrics().widthPixels-dp(20)),-2);
  }
 }
 void runTool(String dest,String action){
  if(!chat||!dest.equals(room)||isDestroyed())return;
  if(busy){h.postDelayed(()->runTool(dest,action),180);return;}
  api(obj("op",action.equals("nudge")?"nudge":"send","text","/"+action,"tool",true));
 }
 void toolResults(JSONObject q,JSONObject j){
  JSONArray rows=j.optJSONArray("messages");if(rows==null)return;
  boolean pins=q.optBoolean("tool")&&q.optString("text").equals("/pins")&&chat;
  ToolPage list=pins?new ToolPage("Pinned notes",true):null;
  int total=0;
  for(int n=rows.length()-1;n>=0;n--){
   JSONObject m=rows.optJSONObject(n);if(m==null||!"notice".equals(m.optString("kind")))continue;
   String line=m.optString("body");
   if(line.matches("^\\[[ x]\\][0-9]+ .*")){
    if(pins){
     String id=line.substring(3,line.indexOf(' ',3)),note=line.substring(line.indexOf(' ',3)+1);boolean done=line.startsWith("[x]");
     list.action((done?"✓  ":"○  ")+note,()->{
      ToolPage actions=new ToolPage("Note",true);add(actions.panel,label(note),-1);
      actions.send(done?"Reopen":"Mark done",(done?"reopen ":"done ")+id);
      actions.action("Remove note…",()->{ToolPage confirm=new ToolPage("Remove note?",true);add(confirm.panel,label(note),-1);confirm.send("Remove","unpin "+id);confirm.show();});
      actions.action("All notes",()->runTool(room,"pins"));actions.show();
     });total++;
    }
    rows.remove(n);continue;
   }
   if(line.startsWith("Empty board.")){rows.remove(n);continue;}
   if(line.contains("/")){
    if(line.startsWith("Open #"))line=line.split("[.,] ")[0]+". Use Rooms to invite a buddy.";
    else if(line.startsWith("History"))line="Viewing chat history. Open Search & history to return to live chat.";
    else if(line.startsWith("Saved."))line="Saved. Open Pictures & reactions to send it.";
    else if(line.startsWith("Board full"))line="Board full. Remove a pinned note first.";
    else if(line.startsWith("Open a private"))line="Open a private room or create a household board.";
    try{m.put("body",line);}catch(Exception ignored){}
   }
  }
  if(pins){if(total==0)add(list.panel,label("No pinned notes yet."),-1);list.ask("Pin a note","What should people remember?","pin",140);list.show();}
 }
 void tools(){
  ToolPage main=new ToolPage("Messenger tools",false);
  JSONArray people=state==null?new JSONArray():state.optJSONArray("people");
  ArrayList<String> buddies=new ArrayList<>();Set<String> groups=new TreeSet<>();
  boolean inside=false,dm=false;
  for(int i=0;people!=null&&i<people.length();i++){
   JSONObject person=people.optJSONObject(i);if(person==null||person.optString("id").equals(state.optString("id")))continue;
   boolean isRoom="room".equals(person.optString("status"));
   if(person.optString("id").equals(room)){inside=isRoom;dm=!isRoom&&person.optBoolean("buddy");}
   if(!isRoom&&person.optBoolean("buddy")){
    buddies.add(person.optString("name"));String group=person.optString("group");if(!group.isEmpty())groups.add(group);
   }
  }
  final boolean isRoom=inside,isBuddy=dm;
  main.action("Draw a message",this::sketch);
  main.action("Attach a photo or file",()->startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT).setType("*/*"),1));
  main.action("Record a voice clip",this::recordClip);
  main.action("Pictures & reactions",()->{
   ToolPage p=new ToolPage("Pictures & reactions",true);
   p.send("Send a heart","wink heart");p.send("Wave","wink wave");p.send("Send a star","wink star");p.send("Nudge","nudge");
   p.ask("Save my last photo","Shortcut name","stamp",16);p.ask("Send saved photo","Shortcut name","use",16);p.show();
  });
  main.action("Rooms & household board",()->{
   ToolPage p=new ToolPage("Rooms & board",true);
   p.send("Create or find Household","board");p.ask("Create a private room","Room name","room",16);
   if(isRoom){
    p.send("View or edit pinned notes","pins");p.ask("Pin a note","Note for this room","pin",140);
    p.send("Show members","members");
    p.action("Invite a buddy",()->{ToolPage pick=new ToolPage("Invite a buddy",true);
     add(pick.panel,label(buddies.isEmpty()?"Add a buddy first.":"Invited buddies can read earlier messages in this room."),-1);
     for(String name:buddies)pick.action(name,()->{ToolPage ok=new ToolPage("Share room history?",true);ok.send("Invite "+name,"invitebuddy "+name);ok.show();});pick.show();
    });
   }else add(p.panel,label("Open a room in Buddies to pin notes or invite someone."),-1);
   p.show();
  });
  main.action("Search & history",()->{
   ToolPage p=new ToolPage("Search & history",true);p.ask("Search messages","Words or filename","find",100);
   p.action("Choose date (UTC)",()->{Calendar now=Calendar.getInstance();new DatePickerDialog(this,(v,y,m,d)->runTool(p.dest,String.format(Locale.US,"date %04d-%02d-%02d",y,m+1,d)),now.get(Calendar.YEAR),now.get(Calendar.MONTH),now.get(Calendar.DAY_OF_MONTH)).show();});
   p.send("Older messages","older");p.send("Back to live chat","live");p.show();
  });
  main.action("Status & auto reply",()->{
   ToolPage p=new ToolPage("Status & replies",true);
   p.send("Back online","back");p.ask("Set away message","Away message","away",60);p.send("Appear offline","invisible on");p.send("Show my presence","invisible off");
   p.ask("Set auto reply","Reply when away","reply",80);p.send("Turn off auto reply","reply off");
   p.ask("Now playing","Artist and song","playing",80);p.send("Clear now playing","playing off");p.show();
  });
  main.action("Message style",()->{
   ToolPage p=new ToolPage("Message style",true);ArrayList<String> chosen=new ArrayList<>();
   for(String option:new String[]{"Bold","Italic","Underline","Serif","Mono","Plum","Navy","Forest"}){
    CheckBox c=add(p.panel,new CheckBox(this),-1);c.setText(option);c.setTextColor(ink);
    c.setOnCheckedChangeListener((v,on)->{if(on)chosen.add(option);else chosen.remove(option);});
   }
   p.action("Apply style",()->runTool(p.dest,"style "+(chosen.isEmpty()?"off":android.text.TextUtils.join(" ",chosen))));p.send("Reset style","style off");p.show();
  });
  main.action("Chat background",()->wallChoices("",false));
  main.action("Buddy groups & alerts",()->{
   ToolPage p=new ToolPage("Buddies",true);p.send("Enable buddy sounds","sounds on");p.send("Mute buddy sounds","sounds off");
   if(isBuddy){p.ask("Group this buddy","Group name","group",20);p.send("Remove from group","group off");p.send("Watch this buddy","watch on");p.send("Stop watching","watch off");}
   else add(p.panel,label("Open a buddy chat to assign a group or watch their status."),-1);
   for(String group:groups){p.send("Collapse "+group,"fold "+group);p.send("Expand "+group,"unfold "+group);}p.show();
  });
  main.show();
 }
 android.media.MediaRecorder mic;File voice;Dialog recording;
 void recordClip(){
  if(checkSelfPermission("android.permission.RECORD_AUDIO")!=0){requestPermissions(new String[]{"android.permission.RECORD_AUDIO"},93);return;}
  try{
   voice=File.createTempFile("voice",".m4a",getCacheDir());
   mic=new android.media.MediaRecorder();mic.setAudioSource(android.media.MediaRecorder.AudioSource.MIC);
   mic.setOutputFormat(android.media.MediaRecorder.OutputFormat.MPEG_4);mic.setAudioEncoder(android.media.MediaRecorder.AudioEncoder.AAC);
   mic.setAudioSamplingRate(44100);mic.setAudioEncodingBitRate(64000);mic.setOutputFile(voice.getPath());mic.prepare();mic.start();
   recording=new Dialog(this);recording.requestWindowFeature(Window.FEATURE_NO_TITLE);
   LinearLayout l=box(false);skin(l,0xffdbeaff,-1);
   TextView status=add(l,label("Recording  •  30 seconds max"),-1);
   android.media.MediaRecorder current=mic;
   Runnable stop=()->{if(mic!=current)return;
    try{current.stop();status.setText("Ready to send");}catch(Exception e){status.setText("Clip too short");voice.delete();}
    current.release();mic=null;};
   btn(l,"Stop recording",-1,stop);h.postDelayed(stop,30000);
   btn(l,"Send clip",-1,()->{
    if(busy){status.setText("Connecting… Tap Send again");return;}
    stop.run();
    if(voice.length()>0)try{api(obj("op","send","filename","Voice.m4a","file",Base64.encodeToString(read(new FileInputStream(voice)),Base64.NO_WRAP)));}catch(Exception e){status.setText("Recording failed");return;}
    recording.dismiss();
   });
   btn(l,"Cancel",-1,()->recording.dismiss());
   recording.setOnDismissListener(d->{h.removeCallbacks(stop);stop.run();voice.delete();recording=null;});
   recording.setContentView(l);recording.show();
  }catch(Exception e){if(mic!=null)mic.release();mic=null;if(voice!=null)voice.delete();Toast.makeText(this,"Microphone unavailable",Toast.LENGTH_SHORT).show();}
 }
 void listenClip(String id){
  photoWorkers.execute(()->{try{
   byte[] bytes=read(connect("file/"+id).getInputStream());
   File clip=File.createTempFile("listen",".audio",getCacheDir());
   try(FileOutputStream out=new FileOutputStream(clip)){out.write(bytes);}
   h.post(()->{try{if(!live)return;if(player!=null)player.release();player=new android.media.MediaPlayer();
    player.setDataSource(clip.getPath());player.setOnPreparedListener(p->{if(live)p.start();});player.prepareAsync();
   }catch(Exception e){Toast.makeText(this,"Cannot play clip",Toast.LENGTH_SHORT).show();}finally{clip.delete();}});
  }catch(Exception e){h.post(()->Toast.makeText(this,"Clip unavailable",Toast.LENGTH_SHORT).show());}});
 }
 int effectSeq=-1;String effectRoom="";
 void retro(JSONObject j,JSONArray messages){
  String wall=j.optString("wall");
  int bg=wall.equals("sky")?0xffe2f0ff:wall.equals("mint")?0xffe1faef:wall.equals("peach")?0xffffebda:wall.equals("lilac")?0xffeee4ff:0;
  if(chat&&bg!=0&&!night)flat(scroll,bg,18);
  else if(chat&&bubbles())scroll.setBackground(null);
  else if(chat)skin(scroll,pixel?paper:-1,pixel?paper:-1);
  if(chat)showPaper(j.optString("paper"));
  JSONArray changes=j.optJSONArray("changes");
  if(changes!=null&&changes.length()>0&&live){
   JSONObject p=changes.optJSONObject(0);boolean on=p.optBoolean("online");
   sound(on?"received":"typing");Toast.makeText(this,p.optString("name")+(on?" signed on":" signed off"),Toast.LENGTH_SHORT).show();
  }
  if(!chat||j.optBoolean("history")){effectRoom="";return;}
  for(int i=messages.length()-1;i>=0;i--){
   JSONObject m=messages.optJSONObject(i);int seq=m.optInt("seq");if(seq<=0)continue;
   if(effectRoom.equals(room)&&seq>effectSeq&&live){
    if(m.optString("kind").equals("nudge"))android.animation.ObjectAnimator.ofFloat(scroll,"translationX",0,-14,14,-12,12,0).setDuration(360).start();
    if(m.optString("kind").equals("wink")){
     String body=m.optString("body");TextView v=label(body.equals("<3")?"❤️":body.equals("Wave!")?"👋":"⭐");
     v.setTextSize(78);v.setGravity(17);FrameLayout frame=findViewById(android.R.id.content);
     frame.addView(v,new FrameLayout.LayoutParams(-2,-2,17));v.setScaleX(.1f);v.setScaleY(.1f);
     v.animate().scaleX(1).scaleY(1).rotation(360).setDuration(550).start();
     h.postDelayed(()->v.animate().alpha(0).setDuration(300).withEndAction(()->frame.removeView(v)).start(),1200);
    }
   }
   effectSeq=seq;effectRoom=room;return;
  }
  effectRoom=room;effectSeq=0;
 }
 void lettering(TextView t,JSONObject m,boolean mine){
  String s=m.optString("style");if(s.isEmpty())return;
  Typeface type=s.contains("mono")?Typeface.MONOSPACE:s.contains("serif")?Typeface.SERIF:t.getTypeface();
  t.setTypeface(type,(s.contains("bold")?1:0)|(s.contains("italic")?2:0));
  if(s.contains("underline"))t.setPaintFlags(t.getPaintFlags()|Paint.UNDERLINE_TEXT_FLAG);
  if(night||plum&&mine)return;if(s.contains("plum"))t.setTextColor(mine&&glass?0xffffdbf6:0xff70245b);
  if(s.contains("forest"))t.setTextColor(mine&&glass?0xffc1ffdf:0xff125746);
  if(s.contains("navy"))t.setTextColor(mine&&glass?0xffe0efff:0xff183d73);
 }

 void settingsLogo(LinearLayout top){
  ImageView pigeon=add(top,new ImageView(this),dp(48));pigeon.getLayoutParams().height=dp(48);
  pigeon.setPadding(dp(4),dp(4),dp(4),dp(4));Bitmap source=BitmapFactory.decodeResource(getResources(),getApplicationInfo().icon);
  int edge=dp(40);
  Bitmap badge=Bitmap.createBitmap(edge,edge,Bitmap.Config.ARGB_8888);
  BitmapShader photo=new BitmapShader(source,Shader.TileMode.CLAMP,Shader.TileMode.CLAMP);
  Matrix scale=new Matrix();scale.setScale(edge*1.05f/source.getWidth(),edge*1.05f/source.getHeight());
  scale.postTranslate(-edge*.025f,-edge*.025f);photo.setLocalMatrix(scale);
  Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG|Paint.FILTER_BITMAP_FLAG);paint.setShader(photo);
  new Canvas(badge).drawRoundRect(0,0,edge,edge,edge*.28f,edge*.28f,paint);
  pigeon.setImageBitmap(badge);
  pigeon.setContentDescription("Settings");pigeon.setTooltipText("Settings");pigeon.setFocusable(true);
  pigeon.setBackground(new RippleDrawable(android.content.res.ColorStateList.valueOf(0x88ffffff),null,new android.graphics.drawable.InsetDrawable(new BitmapDrawable(getResources(),badge),dp(4))));
  pigeon.setOnClickListener(v->settings(false));
 }
 <T extends View>T flush(T v){((LinearLayout.LayoutParams)v.getLayoutParams()).setMargins(0,0,0,0);return v;}
 int faded(){return night?0xffbbc4ce:fern?0xff617562:0xff79677f;}
 View icon(LinearLayout parent,String name,int width,Runnable action){
  View v=new View(this){
   protected void onDraw(Canvas c){
    super.onDraw(c);c.translate(getWidth()/2f,getHeight()/2f);
    float unit=getResources().getDisplayMetrics().density;c.scale(unit,unit);
    Paint p=new Paint(1);p.setStyle(Paint.Style.STROKE);p.setStrokeCap(Paint.Cap.ROUND);p.setStrokeJoin(Paint.Join.ROUND);p.setStrokeWidth(1.65f);
    p.setColor(name.equals("Send")?contrast:ink);
    switch(name){
    case "Back": c.drawLines(new float[]{3,-7,-4,0,-4,0,3,7},p);break;
    case "Buddies":c.drawCircle(-3,-4,3,p);c.drawArc(-10,1,4,12,180,180,false,p);c.drawArc(0,-7,7,-1,-70,140,false,p);c.drawArc(0,1,10,12,-75,75,false,p);break;
    case "Send":c.drawLines(new float[]{-8,0,8,0,8,0,2,-6,8,0,2,6},p);break;
    case "Draw": c.drawLines(new float[]{-9,9,-7,3,-7,3,5,-9,5,-9,9,-5,9,-5,-3,7,-3,7,-9,9,2,-6,6,-2},p);break;
    case "Attach":c.rotate(43);c.drawArc(-5,-10,5,0,180,180,false,p);c.drawLine(-5,-5,-5,6,p);c.drawLine(5,-5,5,5,p);c.drawArc(-5,2,3,10,0,180,false,p);c.drawLine(3,6,3,-4,p);c.drawArc(-2,-6,3,-1,180,180,false,p);c.drawLine(-2,-4,-2,5,p);break;
    case "Smileys":c.drawCircle(0,0,8,p);c.drawArc(-4,-3,4,4,15,150,false,p);c.drawPoint(-3,-2,p);c.drawPoint(3,-2,p);break;
    case "Nudge":Path path=new Path();path.moveTo(2,-8);path.lineTo(-6,1);path.lineTo(-1,1);path.lineTo(-2,8);path.lineTo(6,-2);path.lineTo(1,-2);path.close();c.drawPath(path,p);break;
    default:p.setStyle(Paint.Style.FILL);for(int i=-1;i<2;i++)c.drawCircle(i*7,0,2,p);
    }
   }
  };
  flush(add(parent,v,dp(width)));v.getLayoutParams().height=dp(46);v.setContentDescription(name);v.setTooltipText(name);v.setOnClickListener(x->action.run());v.setFocusable(true);
  v.setBackground(new RippleDrawable(android.content.res.ColorStateList.valueOf(0x33888888),null,new ColorDrawable(-1)));return v;
 }
 void divider(LinearLayout target){
  View v=flush(add(target,new View(this),-1));v.getLayoutParams().height=dp(1);v.setBackgroundColor(night?0xff414953:fern?0xffc4d3bf:0xffe8dce5);
 }
 LinearLayout g2list;String g2stamp="";
 protected void attachBaseContext(Context c){
  android.content.res.Configuration cfg=new android.content.res.Configuration(c.getResources().getConfiguration());
  cfg.densityDpi=384;super.attachBaseContext(c.createConfigurationContext(cfg));
 }
 public boolean dispatchKeyEvent(KeyEvent e){
  if(e.getAction()==KeyEvent.ACTION_DOWN && chat && entry!=null){
   int k=e.getKeyCode();
   if(k==KeyEvent.KEYCODE_BUTTON_L1||k==KeyEvent.KEYCODE_BUTTON_R1){scroll.smoothScrollBy(0,(k==KeyEvent.KEYCODE_BUTTON_L1?-1:1)*scroll.getHeight()*3/4);return true;}
   if(e.getRepeatCount()==0){
    if(k==KeyEvent.KEYCODE_BUTTON_X){entry.requestFocus();((android.view.inputmethod.InputMethodManager)getSystemService(INPUT_METHOD_SERVICE)).showSoftInput(entry,0);return true;}
    if(k==KeyEvent.KEYCODE_BUTTON_Y){settings(false);return true;}
    if(k==KeyEvent.KEYCODE_BUTTON_START){String s=entry.getText().toString();if(!s.trim().isEmpty())api(obj("op","send","text",s));return true;}
    if(k==KeyEvent.KEYCODE_BUTTON_B){onBackPressed();return true;}
   }
  }
  return super.dispatchKeyEvent(e);
 }
 void g2row(String id,String name){
  TextView t=btn(g2list,name,-1,()->{if(room.equals(id))return;if(entry.length()>0){Toast.makeText(this,"Finish your draft first.",0).show();return;}open(id);});
  t.setSingleLine(true);t.setEllipsize(android.text.TextUtils.TruncateAt.END);t.setFocusable(true);t.setTextSize(16);
  Runnable color=()->{boolean selected=t.hasFocus()||room.equals(id);flat(t,selected?accent:paper,12);t.setTextColor(selected?contrast:ink);};
  t.setOnFocusChangeListener((v,f)->color.run());color.run();
 }
 static final String[] smileTokens="😀 😃 😄 😁 😆 😅 😂 🤣 😊 😇 🙂 😉 😍 🥰 😘 😋 😜 🤪 🤗 😎 🤓 🥳 🤩 😏 🤔 🤨 🤭 🤫 😐 😬 🙄 😴 🥺 😢 😭 😱 😳 😡 🤬 🤯 🤒 🤢 🤮 😵 😈 👻 💀 🤖 👍 👎 👋 👏 🙌 🙏 🤝 ✌️ ❤️ 💔 💜 💕 💋 🌹 ✨ 🔥 🐦 🕊️ 🐱 🐶 🐸 🦆 🐧 🐣 🎂 🍕 ☕ 🍻 🎉 🎁 ⭐ 🌈".split(" ");
 final Bitmap[] smileArt=new Bitmap[80];
 Bitmap smileImage(int index){
  if(smileArt[index]==null){
   String s=smileTokens[index];String name=Integer.toHexString(s.codePointAt(0))+".png";
   try(InputStream in=getAssets().open(name)){smileArt[index]=BitmapFactory.decodeStream(in);}catch(IOException ex){return null;}
  }
  return smileArt[index];
 }
 void inlineSmileys(TextView view){
  android.text.SpannableString text=new android.text.SpannableString(view.getText());
  boolean changed=false;
  for(int pos=0;pos<text.length();){
   int cp=Character.codePointAt(text,pos),end=pos+Character.charCount(cp);
   if(end<text.length()&&text.charAt(end)=='\ufe0f')end++;
   if(cp>=0x2000)for(int n=0;n<smileTokens.length;n++){
    if(smileTokens[n].codePointAt(0)!=cp)continue;
    Bitmap bmp=smileImage(n);if(bmp==null)break;
    android.graphics.drawable.BitmapDrawable art=new android.graphics.drawable.BitmapDrawable(getResources(),bmp);
    int size=Math.round(view.getTextSize()*1.26f);art.setBounds(0,0,size,size);
    text.setSpan(new android.text.style.ImageSpan(art,android.text.style.ImageSpan.ALIGN_BOTTOM),pos,end,33);
    changed=true;break;
   }
   pos=end;
  }
  if(changed)view.setText(text);
 }
 void smileGrid(){
  final EditText editor=entry;
  final Dialog d=new Dialog(this);d.requestWindowFeature(Window.FEATURE_NO_TITLE);
  int w=getWindow().getDecorView().getWidth(),h=getWindow().getDecorView().getHeight();
  int tile=Math.min(dp(48),(w-dp(36))/10);
  LinearLayout panel=box(false);panel.setPadding(dp(8),dp(8),dp(8),dp(8));panel.setBackgroundColor(studio?paper:0xfff7f3ff);
  TextView head=label("Smileys");head.setTextColor(studio?ink:0xff38265a);head.setGravity(17);head.setTypeface(lobbyFace);panel.addView(head,-1,dp(34));
  ScrollView scrollGrid=new ScrollView(this);
  GridLayout grid=new GridLayout(this);grid.setColumnCount(10);
  for(int i=0;i<smileTokens.length;i++){
   final String token=smileTokens[i];ImageButton cell=new ImageButton(this);
   cell.setImageBitmap(smileImage(i));cell.setContentDescription(token);cell.setScaleType(ImageView.ScaleType.FIT_CENTER);
   int pad=tile/8;cell.setPadding(pad,pad,pad,pad);
   android.util.TypedValue attr=new android.util.TypedValue();getTheme().resolveAttribute(android.R.attr.selectableItemBackground,attr,true);cell.setBackgroundResource(attr.resourceId);
   cell.setOnClickListener(v->{int a=Math.max(0,editor.getSelectionStart()),b=Math.max(0,editor.getSelectionEnd());editor.getText().replace(Math.min(a,b),Math.max(a,b),token);d.dismiss();editor.requestFocus();});
   grid.addView(cell,new ViewGroup.LayoutParams(tile,tile));
  }
  scrollGrid.addView(grid);panel.addView(scrollGrid,tile*10,Math.min(tile*8,Math.max(tile*2,h-dp(160))));
  d.setContentView(panel);d.getWindow().setBackgroundDrawableResource(android.R.color.transparent);d.show();
 }
 void studioChat(){
  root.setBackgroundColor(paper);
  root.setOnApplyWindowInsetsListener((v,i)->{v.setPadding(i.getSystemWindowInsetLeft(),i.getSystemWindowInsetTop(),i.getSystemWindowInsetRight(),i.getSystemWindowInsetBottom());return i;});
  root.requestApplyInsets();
  LinearLayout screen=root;
  screen.setOrientation(LinearLayout.HORIZONTAL);
  LinearLayout rail=flush(add(screen,box(false),dp(207)));
  rail.getLayoutParams().height=-1;rail.setBackgroundColor(side);rail.setPadding(dp(9),dp(4),dp(9),dp(6));
  LinearLayout brand=flush(add(rail,box(true),-1));brand.setGravity(17);settingsLogo(brand);
  TextView logo=add(brand,label("Pidge"),0);logo.setTextSize(22);logo.setTypeface(wordmark);logo.setTextColor(ink);logo.setOnClickListener(v->settings(false));
  icon(brand,"Buddies",40,()->{if(entry.length()==0)onBackPressed();});
  ScrollView sc=flush(add(rail,new ScrollView(this),0));g2list=box(false);sc.addView(g2list);g2stamp="";
  TextView help=add(rail,label("L / R   Scroll     X   Write\nStart   Send     Y   Settings"),-1);help.setTextSize(12);help.setTextColor(ink);
  root=flush(add(screen,box(false),0));root.getLayoutParams().height=-1;root.setBackgroundColor(paper);
  LinearLayout roomBar=flush(add(root,box(true),-1));roomBar.setBackgroundColor(fern?side:paper);
  flush(add(roomBar,new Space(this),dp(48)));
  LinearLayout titles=flush(add(roomBar,box(false),0));titles.setPadding(0,dp(5),0,dp(6));
  title=flush(add(titles,label(room.equals("plaza")?"Lobby":""),-1));title.setGravity(17);title.setTypeface(lobbyFace);title.setTextSize(21);title.setSingleLine();title.setEllipsize(android.text.TextUtils.TruncateAt.END);
  info=flush(add(titles,label(""),-1));info.setGravity(17);info.setTextSize(12);info.setSingleLine();info.setTextColor(faded());if(night)info.setTypeface(clockFace);
  icon(roomBar,"Messenger tools",48,this::tools);divider(root);
  clear=null;
  if(room.equals("plaza")){
   clear=label("Clear Lobby");clear.setEnabled(false);
   clear.setOnClickListener(v->new AlertDialog.Builder(this).setTitle("Clear Lobby?").setMessage("Permanently delete all public messages and files for everyone? Private chats will stay intact.").setNegativeButton("Cancel",null).setPositiveButton("Clear Lobby",(d,w)->{if(chat&&room.equals("plaza"))api(obj("op","clear","to","plaza","confirm",true));}).show());
  }
  scroll=flush(add(root,new ScrollView(this),0));scroll.setFillViewport(true);scroll.setVerticalScrollBarEnabled(true);
  list=box(false);list.setGravity(Gravity.BOTTOM);list.setPadding(dp(13),dp(10),dp(13),dp(6));scroll.addView(list);
  pill=label("");pill.setTextSize(13);pill.setTextColor(fern?accent:faded());pill.setVisibility(View.GONE);
  LinearLayout foot=flush(add(root,box(true),-1));textFoot=foot;foot.setPadding(dp(10),dp(4),dp(10),dp(10));
  LinearLayout field=flush(add(foot,box(true),0));flat(field,side,plum?16:5);
  ((GradientDrawable)field.getBackground()).setStroke(dp(1),night?0xff414953:fern?0xffa0b69a:0xffe1d3df);
  icon(field,"Attach",36,()->startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT).setType("*/*"),1));
  icon(field,"Draw",36,this::sketch);
  entry=flush(add(field,field("Write a message…"),0));entry.setBackground(null);entry.setPadding(0,0,0,0);entry.setTextSize(15);entry.setHintTextColor(faded());entry.setImeOptions(android.view.inputmethod.EditorInfo.IME_ACTION_SEND);watch(entry,false);
  icon(field,"Smileys",35,this::smileGrid);
  icon(field,"Nudge",36,()->api(obj("op","nudge")));
  flush(add(foot,new Space(this),dp(7)));
  View send=icon(foot,"Send",48,()->{String s=entry.getText().toString();if(!s.trim().isEmpty())api(obj("op","send","text",s));});flat(send,accent,plum?16:5);
  entry.setOnEditorActionListener((v,i,e)->{if(e==null||e.getAction()==KeyEvent.ACTION_DOWN)send.performClick();return true;});
  if(state!=null)render(state);
 }
 void dayRule(String day){
  LinearLayout row=add(list,box(true),-1);row.setGravity(17);
  for(int i=0;i<2;i++){
   if(i==1){TextView t=add(row,label(day),-2);t.setPadding(dp(8),0,dp(8),0);t.setTextSize(12);t.setTextColor(faded());if(night)t.setTypeface(clockFace);}
   View line=add(row,new View(this),night?0:dp(53));line.getLayoutParams().height=dp(1);line.setBackgroundColor(night?0xff46525c:0xffe2dce1);
  }
 }
 void draw(){inkFoot=null;textFoot=null;g2list=null;
 showTyping(false);pill=null;entry=null;find=null;last="";root=box(false);root.setPadding(dp(8),dp(8),dp(8),dp(8));root.setBackground(new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM,glass?new int[]{0xff8ecaf0,0xffeaf9ff,0xffabcde6}:new int[]{0xffcecec7,0xffcecec7}));
 if(pixel||studio)root.setBackgroundColor(side);root.setOnApplyWindowInsetsListener((v,i)->{v.setPadding(dp(8),dp(8)+i.getSystemWindowInsetTop(),dp(8),dp(8)+i.getSystemWindowInsetBottom());return i;});setContentView(root);
 if(studio&&chat&&!key.isEmpty()){studioChat();return;}
 LinearLayout top=add(root,box(true),-1);skin(top,glass?0xff204477:0xff000080,glass?0xff204477:0xff153d94);
 if(pixel)skin(top,bar,bar);
 if(bubbles()){root.setBackgroundColor(studio?bar:0xff19365b);top.setBackground(null);top.setPadding(0,0,0,0);}
 if(chat){
  TextView back=btn(top,"‹",dp(48),()->{chat=false;draw();});back.setContentDescription("Back");headerAction(back);
  back.setMinHeight(dp(48));if(pocket||studio)back.setTextColor(ink);
 }else{
  settingsLogo(top);
 }
 LinearLayout titles=add(top,box(false),0);
 title=add(titles,label(chat?"Lobby":"Pidge"),-1);title.setTextColor(night?accent:studio||pocket?ink:-1);
 title.setGravity(Gravity.CENTER);title.setSingleLine();title.setEllipsize(android.text.TextUtils.TruncateAt.END);
 boolean lobby=chat&&room.equals("plaza");
 title.setTypeface(lobby?lobbyFace:pixel?dot:glass?wordmark:Typeface.DEFAULT_BOLD);
 title.setTextSize(lobby?26:pixel?18:chat?22:26);
 if(chat&&room.equals("plaza")){
 clear=btn(top,"⋯",-2,()->new AlertDialog.Builder(this).setTitle("Clear Lobby?").setMessage("Permanently delete all public messages and files for everyone? Private chats will stay intact.").setNegativeButton("Cancel",null).setPositiveButton("Clear Lobby",(d,w)->{if(chat&&room.equals("plaza"))api(obj("op","clear","to","plaza","confirm",true));}).show());
 clear.setContentDescription("Clear Lobby");clear.setVisibility(View.GONE);
 }else clear=null;
 if(chat)settingsLogo(top);
 else{add(top,new Space(this),dp(48));title.setOnClickListener(v->settings(false));}
 if(clear!=null)clear.setEnabled(false);
 info=add(bubbles()?titles:root,label(""),-1);info.setGravity(Gravity.CENTER);
 if(bubbles()){info.setTextSize(14);info.setTextColor(studio?ink:0xffb8f1db);info.setSingleLine();}
 if(key.isEmpty()){
 ImageView logo=new ImageView(this);logo.setImageResource(getApplicationInfo().icon);add(root,logo,-1).getLayoutParams().height=dp(96);
 if(!secret.isEmpty()){
  info.setText("Waiting for approval");
  String code=pref.getString("approvalCode","");
  TextView digits=add(root,label(code.isEmpty()?"Checking request…":code),-1);
  digits.setTextSize(28);digits.setGravity(Gravity.CENTER);digits.setTypeface(wordmark);
  TextView hint=add(root,label("Match this code with the person approving you. Pidge checks automatically and opens when approved."),-1);
  hint.setGravity(Gravity.CENTER);
  btn(root,"Check now",-1,()->{if(!busy){info.setText("Checking…");api(obj("op","poll","secret",secret));}});
  btn(root,"Start over",-1,()->new AlertDialog.Builder(this).setMessage("Stop checking this code? Only approve a code still on your screen.").setNegativeButton("Keep waiting",null).setPositiveButton("Start over",(d,w)->{if(key.isEmpty()){clearRequest();draw();}}).show());
  return;
 }
 entry=add(root,field("Screen name"),-1);btn(root,"Create an account",-1,()->request(false));btn(root,"Link an existing account",-1,()->request(true));info.setText(secret.isEmpty()?"Choose a name, up to 16 characters.":"Checking for approval…");return;}
 if(!chat){find=add(root,field("Find a buddy..."),-1);watch(find,true);LinearLayout actions=add(root,box(true),-1);btn(actions,"Profile",0,this::profile);btn(actions,"Lobby",0,()->open("plaza"));}
 LinearLayout surface=root;
 if(bubbles()){surface=add(root,box(false),0);flat(surface,studio?paper:0xfff6faff,studio&&!plum?3:23);surface.setPadding(dp(4),dp(8),dp(4),dp(6));}
 scroll=add(surface,new ScrollView(this),0);skin(scroll,-1,glass?0xfff6f8ff:-1);if(pixel)skin(scroll,paper,paper);scroll.setVerticalScrollBarEnabled(true);scroll.setScrollbarFadingEnabled(false);list=box(false);scroll.addView(list);if(bubbles()){scroll.setBackground(null);scroll.setPadding(0,0,0,0);}
 if(chat){pill=label("");skin(pill,pocket?bar:0xffc4e9fa,pocket?bar:0xffc4e9fa);
 ((GradientDrawable)pill.getBackground()).setCornerRadius(dp(18));if(studio){flat(pill,side,plum?16:4);pill.setTextColor(ink);}pill.setTypeface(glass?bodyFace:Typeface.MONOSPACE,Typeface.BOLD);pill.setVisibility(View.GONE);
 LinearLayout bar=add(surface,box(true),-1);textFoot=bar;TextView attach=btn(bar,"+",-2,this::tools);icon(bar,"Draw",36,this::sketch);btn(bar,"☺",dp(43),this::smileGrid);entry=add(bar,field("Message"),0);watch(entry,false);TextView sendButton=btn(bar,"Send",-2,()->{String s=entry.getText().toString();if(!s.trim().isEmpty())api(obj("op","send","text",s));});if(bubbles()){
 skin(bar,-1,-1);((GradientDrawable)bar.getBackground()).setCornerRadius(dp(28));bar.setPadding(dp(4),0,dp(4),0);
 attach.setBackground(null);attach.setTextSize(22);attach.setContentDescription("Messenger tools");entry.setHint("Write a message");entry.setBackground(null);entry.setPadding(0,0,0,0);
 if(studio){flat(bar,side,plum?16:4);attach.setTextColor(ink);entry.setHintTextColor(night?0xffabb5be:0xff706075);}flat(sendButton,studio?accent:0xff19365b,studio?plum?16:4:23);sendButton.setMinWidth(dp(74));sendButton.setTextColor(studio?contrast:-1);}entry.setOnEditorActionListener((v,i,e)->{if(inkFoot==null)sendButton.performClick();return true;});}
 if(state!=null)render(state);
 }
 void watch(EditText e,boolean filter){e.addTextChangedListener(new android.text.TextWatcher(){public void afterTextChanged(android.text.Editable x){if(filter&&state!=null){last="";render(state);}else typed=x.length()>0?System.currentTimeMillis():0;}public void beforeTextChanged(CharSequence s,int a,int b,int c){}public void onTextChanged(CharSequence s,int a,int b,int c){}});}
 void open(String id){typed=0;seen=-1;wasTyping=false;room=id;chat=true;state=null;draw();api(obj("op","sync"));}
 public void onBackPressed(){if(inkFoot!=null){textMode(false);return;}if(chat){chat=false;draw();}else super.onBackPressed();}
 void clearRequest(){
  secret="";pref.edit().remove("pending").remove("approvalCode").apply();
 }
 void request(boolean existing){
  if(busy||!secret.isEmpty())return;
  String name=entry.getText().toString().trim();
  if(name.isEmpty()||name.length()>16){info.setText("Choose a name, up to 16 characters.");return;}
  byte[] b=new byte[32];new java.security.SecureRandom().nextBytes(b);
  StringBuilder t=new StringBuilder();for(byte x:b)t.append(String.format("%02x",x));
  secret=t.toString();pref.edit().putString("pending",secret).remove("approvalCode").apply();
  draw();api(obj("op","request","name",name,"secret",secret,"existing",existing));
 }
 boolean staleApproval(JSONObject q){return q.has("secret")&&(!key.isEmpty()||!secret.equals(q.optString("secret")));}
 void api(JSONObject q){
 if(busy){if(q.has("file")){String dest=room;h.postDelayed(()->sendWhenReady(q,dest),150);return;}if(!q.optString("op").equals("sync"))info.setText("Still connecting. Try again in a moment.");return;}
 busy=true;String target=room;try{if(!q.has("to"))q.put("to",target);}catch(Exception ignored){}
 new Thread(()->{int response=0;try{
 HttpURLConnection c=connect("api");c.setDoOutput(true);c.setRequestProperty("Content-Type","application/json");byte[] bodyBytes=q.toString().getBytes("UTF-8");c.setFixedLengthStreamingMode(bodyBytes.length);try(OutputStream o=c.getOutputStream()){o.write(bodyBytes);}
 int status=response=c.getResponseCode();if(status!=200)throw new IOException(status==409?"Name taken. Try linking instead.":status==410?"Request expired. Try again.":status==404?"Name not found.":status==429?"Please wait a moment.":"Check your input ("+status+")");
 JSONObject j=new JSONObject(new String(read(c.getInputStream()),"UTF-8"));
 runOnUiThread(()->{busy=false;if(isDestroyed())return;settleInk(q,true);if(q.has("file"))noticeFile("Attachment sent");if(staleApproval(q))return;
 if(q.has("secret")&&j.optBoolean("approved")){
  key=q.optString("secret");secret="";
  pref.edit().putString("key",key).remove("pending").remove("approvalCode").apply();
  draw();api(obj("op","sync"));
 }else if(q.has("secret")){
  String code=j.optString("code");
  if(!code.isEmpty()&&!code.equals(pref.getString("approvalCode",""))){
   pref.edit().putString("approvalCode",code).apply();draw();
  }
  info.setText("Waiting for approval");
 }
 else if(target.equals(room)){toolResults(q,j);if(chat&&!q.optBoolean("tool")&&q.has("text")&&entry.getText().toString().equals(q.optString("text")))entry.setText("");state=j;render(j);if(q.optString("op").equals("profile"))Toast.makeText(this,"Profile saved",Toast.LENGTH_SHORT).show();if(q.optString("op").equals("buddy"))state=null;}});
 }catch(Exception e){final int status=response;runOnUiThread(()->{busy=false;if(isDestroyed()||staleApproval(q))return;
 if(q.has("secret")){
  if(status==400||status==404||status==409||status==410){clearRequest();draw();info.setText(e.getMessage());}
  else info.setText("Couldn’t connect. Retrying…");
  return;
 }
 settleInk(q,false);if(q.has("file"))noticeFile("Upload not confirmed. Check the chat before retrying. "+e.getMessage());showTyping(false);info.setText(e.getMessage());});}}).start();}
 HttpURLConnection connect(String path)throws Exception{HttpURLConnection c=(HttpURLConnection)new URL(base+path).openConnection();c.setInstanceFollowRedirects(false);c.setConnectTimeout(10000);c.setReadTimeout(20000);if(!key.isEmpty())c.setRequestProperty("Authorization","Bearer "+key);return c;}
 byte[] read(InputStream in)throws Exception{try(InputStream s=in){ByteArrayOutputStream b=new ByteArrayOutputStream();byte[] a=new byte[16384];for(int n;(n=s.read(a))!=-1;){if(b.size()+n>8388608)throw new IOException("8 MB maximum");b.write(a,0,n);}return b.toByteArray();}}
 void render(JSONObject j){
 JSONArray people=j.optJSONArray("people"),pending=j.optJSONArray("pending"),messages=j.optJSONArray("messages");String me=j.optString("id");
 if(chat&&g2list!=null&&people!=null){
  StringBuilder sig=new StringBuilder(room);
  for(int u=0;u<people.length();u++){JSONObject x=people.optJSONObject(u);if(x.optBoolean("buddy"))sig.append(x.optString("id")+x.optString("name")+x.optString("status"));}
  if(!g2stamp.equals(sig.toString())){g2stamp=sig.toString();g2list.removeAllViews();g2row("plaza","Lobby");
   for(int u=0;u<people.length();u++){JSONObject x=people.optJSONObject(u);if(x.optBoolean("buddy")&&!me.equals(x.optString("id")))g2row(x.optString("id"),(x.optString("status").equals("online")?"●  ":"○  ")+x.optString("name"));}
  }
 }
 HashMap<String,JSONObject> persons=new HashMap<>();int online=0;HashMap<String,String> names=new HashMap<>();StringBuilder stamp=new StringBuilder();
 for(int i=0;i<people.length();i++){JSONObject p=people.optJSONObject(i);persons.put(p.optString("id"),p);if(p.optString("status").equals("online"))online++;names.put(p.optString("id"),p.optString("name"));stamp.append(p.optString("group")+p.optBoolean("folded"));stamp.append(p.optString("avatar").hashCode());stamp.append(p.optString("name")+p.optString("status")+p.optBoolean("buddy")+p.optString("away"));}
 title.setText(chat?names.getOrDefault(room,"Lobby"):"Pidge");if(chat&&pixel&&!title.getText().toString().matches("[A-Za-z0-9 .!?_-]+"))title.setTypeface(Typeface.MONOSPACE);info.setText(chat?"Type /nudge to send a buzz":"Signed in as "+names.get(me));
 if(bubbles())info.setText(room.equals("plaza")?online+" online":persons.containsKey(room)?persons.get(room).optString("status"):"");
 retro(j,messages);boolean directPlayed=directAudio(j);
 if(chat){
 int newest=0;for(int i=0;i<messages.length();i++){JSONObject m=messages.optJSONObject(i);if(!me.equals(m.optString("author")))newest=Math.max(newest,m.optInt("seq"));}
 JSONArray writers=j.optJSONArray("typing");boolean typing=writers.length()>0;
 typingCaption=!typing?"":writers.length()==1?writers.optString(0)+" is typing":writers.length()==2?writers.optString(0)+" and "+writers.optString(1)+" are typing":writers.optString(0)+" and "+(writers.length()-1)+" others are typing";
 if(!directPlayed&&room.equals("plaza")&&seen>=0){if(newest>seen)sound("received");else if(typing&&!wasTyping)sound("typing");}
 wasTyping=typing;seen=newest;}
 if(clear!=null){boolean allowed=j.optBoolean("owner")&&messages.length()>0;clear.setEnabled(allowed);clear.setVisibility(View.GONE);} String signature=stamp.toString()+pending+messages+(chat?typingCaption:"");if(signature.equals(last)){if(chat)showTyping(wasTyping);return;}last=signature;
 boolean follow=list.getHeight()<=scroll.getHeight()+scroll.getScrollY()+dp(60);list.removeAllViews();
 if(!chat){
 for(int i=0;i<pending.length();i++){JSONObject p=pending.optJSONObject(i);String code=p.optString("code");btn(list,"Review  ·  "+p.optString("name")+"  "+code,-1,()->new AlertDialog.Builder(this).setMessage((p.optBoolean("device")?"Allow access to your account?":"Add this member?")+" Verify "+code+" first.").setPositiveButton("Approve",(d,w)->api(obj("op","approve","code",code))).setNegativeButton("Deny",(d,w)->api(obj("op","deny","code",code))).show());}
 for(int pass=0;pass<2;pass++){add(list,label(pass==0?"Buddies":"Directory"),-1).setTypeface(glass?Typeface.create(bodyFace,Typeface.BOLD):Typeface.DEFAULT_BOLD);
 for(int i=0;i<people.length();i++){JSONObject p=people.optJSONObject(i);String id=p.optString("id"),name=names.get(id);if(!p.optString("group").isEmpty())name=p.optString("group")+" / "+name;if((p.optBoolean("folded")&&find.length()==0)||id.equals(me)||p.optBoolean("buddy")!=(pass==0)||!name.toLowerCase().contains(find.getText().toString().toLowerCase()))continue;
 LinearLayout row=add(list,box(true),-1);if(!p.optString("avatar").isEmpty()){ImageView photo=add(row,new ImageView(this),dp(40));photo.getLayoutParams().height=dp(40);picture(photo,p.optString("avatar"));}
 btn(row,name+"  ·  "+p.optString("status")+(p.optString("away").isEmpty()?"":"\n"+p.optString("away")),0,()->open(id));if(pass==1)btn(row,"Add",-2,()->api(obj("op","buddy","to",id)));}}
 }else{
 Map<String,Bitmap> portraits=new HashMap<>();String lastDay="";
 for(int i=0;i<messages.length();i++){JSONObject m=messages.optJSONObject(i);String id=m.optString("author"),file=m.optString("file","");boolean mine=me.equals(id);
 TextView t;
 if(studio){long ms=m.optLong("stamp")*1000L;String day=android.text.format.DateUtils.isToday(ms)?"Today":android.text.format.DateFormat.getMediumDateFormat(this).format(new Date(ms));if(!day.equals(lastDay))dayRule(day);lastDay=day;}
 if(fern||night){
  String who=mine?"You":names.getOrDefault(id,"Buddy"),when=new java.text.SimpleDateFormat("HH:mm",Locale.US).format(new Date(m.optLong("stamp")*1000L));
  String body=m.optString("body")+(file.isEmpty()||"photo".equals(m.optString("kind"))?"":"\n↓ "+m.optString("filename"));
  int[] hues=night?new int[]{0xffff938f,0xff7ed6bc,0xff9ac7ff,0xffdbbafc}:new int[]{0xff8c2f4c,0xff147653,0xff60468b,0xff96502b};
  int hue=mine?(night?accent:0xff1353a1):hues[Math.floorMod(id.hashCode(),4)];
  LinearLayout row=add(list,box(true),-1);row.setGravity(Gravity.TOP);
  if(night){
   TextView stampLabel=flush(add(row,label(when),dp(48)));stampLabel.setTypeface(clockFace);stampLabel.setTextSize(12);stampLabel.setTextColor(faded());stampLabel.setPadding(0,dp(4),0,0);
   TextView author=flush(add(row,label(who),dp(72)));author.setTextColor(hue);author.setTypeface(bodyFace,Typeface.BOLD);author.setTextSize(14);author.setPadding(0,dp(2),dp(6),0);
   t=flush(add(row,label(body),0));t.setTextSize(15);t.setLineSpacing(dp(2),1);row.setPadding(0,dp(5),0,dp(5));
  }else{
  t=add(row,label(""),0);t.setTextSize(16);t.setPadding(dp(3),dp(6),dp(3),dp(6));
  android.text.SpannableString line=new android.text.SpannableString(who+(night?"\n":": ")+body);
  line.setSpan(new android.text.style.ForegroundColorSpan(hue),0,who.length(),33);
  line.setSpan(new android.text.style.StyleSpan(Typeface.BOLD),0,who.length(),33);t.setText(line);
  TextView timeLabel=add(row,label(when),-2);if(night)timeLabel.setTypeface(clockFace);timeLabel.setTextSize(12);timeLabel.setPadding(dp(4),dp(8),0,0);timeLabel.setAlpha(.78f);}
 }else if(bubbles()){
  long ms=m.optLong("stamp")*1000L;String day=android.text.format.DateUtils.isToday(ms)?"Today":android.text.format.DateFormat.getMediumDateFormat(this).format(new Date(ms));
  if(!day.equals(lastDay)){TextView dayLabel=add(list,label(day),-1);dayLabel.setGravity(17);dayLabel.setTextSize(14);dayLabel.setTextColor(0xff586d89);lastDay=day;}
  t=bubble(m,names.getOrDefault(id,"Buddy"),persons.get(id),mine,file,portraits);
 }else{
 t=add(list,label(names.get(id)+"   "+m.optString("body")+(file.isEmpty()||"photo".equals(m.optString("kind"))?"":"\n↓ "+m.optString("filename"))),-2);((LinearLayout.LayoutParams)t.getLayoutParams()).gravity=mine?Gravity.RIGHT:Gravity.LEFT;t.setMaxWidth(dp(280));int col=mine?0xffc9e7ff:0xffeee7fa;skin(t,glass?col:-1,glass?col:-1);
 if(pixel){
 t.setBackground(null);t.setMaxWidth(Integer.MAX_VALUE);t.setPadding(dp(3),dp(3),dp(3),dp(5));
 t.getLayoutParams().width=-1;
 String who=names.get(id),when=new java.text.SimpleDateFormat("HH:mm",Locale.US).format(new Date(m.optLong("stamp")*1000L));
 android.text.SpannableString text=new android.text.SpannableString(who+"  "+when+"\n"+m.optString("body")+(file.isEmpty()||"photo".equals(m.optString("kind"))?"":"\n↓ "+m.optString("filename")));
 text.setSpan(new android.text.style.ForegroundColorSpan(mine?0xffb93d55:ink),0,who.length(),33);
 text.setSpan(new android.text.style.StyleSpan(Typeface.BOLD),0,who.length(),33);t.setText(text);
 if(pocket){View rule=add(list,new View(this),-1);rule.getLayoutParams().height=dp(1);rule.setBackgroundColor(side);}
 }
 }
 lettering(t,m,mine);inlineSmileys(t);
 if(!file.isEmpty()&&"photo".equals(m.optString("kind")))inlinePhoto(file,mine,t);
 if(!file.isEmpty()&&m.optString("filename").matches("(?i).*\\.(wav|m4a|mp3)"))btn(list,"▶  Play clip",-2,()->listenClip(file));
 if(!file.isEmpty())t.setOnClickListener(v->{download=file;startActivityForResult(new Intent(Intent.ACTION_CREATE_DOCUMENT).setType("application/octet-stream").putExtra(Intent.EXTRA_TITLE,m.optString("filename")),2);});}
 showTyping(false);
 if(wasTyping){add(list,pill,-2);if(plum)((LinearLayout.LayoutParams)pill.getLayoutParams()).leftMargin=dp(45);showTyping(true);}
 if(follow)scroll.post(()->scroll.fullScroll(View.FOCUS_DOWN));}}
 boolean preparingFile;
 void noticeFile(String msg){Toast.makeText(this,msg,Toast.LENGTH_LONG).show();}
 void sendWhenReady(JSONObject q,String dest){
  if(isDestroyed()||isFinishing())return;
  if(!chat||!dest.equals(room)){settleInk(q,false);noticeFile("Chat changed. Attachment not sent.");return;}
  if(busy){h.postDelayed(()->sendWhenReady(q,dest),150);return;}
  api(q);
 }
 JSONObject attachment(Uri uri)throws Exception{
  ContentResolver cr=getContentResolver();String name="attachment";
  try(android.database.Cursor cursor=cr.query(uri,new String[]{"_display_name"},null,null,null)){
   if(cursor!=null&&cursor.moveToFirst()&&!cursor.isNull(0))name=cursor.getString(0);
  }catch(RuntimeException ignored){}
  if(name.trim().isEmpty())name="attachment";
  String mime=cr.getType(uri);
  byte[] bytes=null;
  boolean convert="image/heic".equals(mime)||"image/heif".equals(mime)||"image/avif".equals(mime);
  if(!convert)try{bytes=read(cr.openInputStream(uri));}catch(IOException e){
   if(!"8 MB maximum".equals(e.getMessage())||mime==null||!mime.startsWith("image/")||mime.equals("image/gif"))throw e;
  }
  if(bytes==null){
   Bitmap image;
   if(Build.VERSION.SDK_INT>=28){
    image=ImageDecoder.decodeBitmap(ImageDecoder.createSource(cr,uri),(decoder,header,source)->{
     decoder.setAllocator(ImageDecoder.ALLOCATOR_SOFTWARE);
     int w=header.getSize().getWidth(),height=header.getSize().getHeight();
     double ratio=Math.min(1,2048.0/Math.max(w,height));
     decoder.setTargetSize(Math.max(1,(int)(w*ratio)),Math.max(1,(int)(height*ratio)));
    });
   }else{
    BitmapFactory.Options opt=new BitmapFactory.Options();opt.inJustDecodeBounds=true;
    try(InputStream input=cr.openInputStream(uri)){BitmapFactory.decodeStream(input,null,opt);}
    opt.inJustDecodeBounds=false;opt.inSampleSize=1;
    while(Math.max(opt.outWidth,opt.outHeight)/opt.inSampleSize>2048)opt.inSampleSize*=2;
    try(InputStream input=cr.openInputStream(uri)){image=BitmapFactory.decodeStream(input,null,opt);}
   }
   if(image==null)throw new IOException("Cannot decode this photo");
   ByteArrayOutputStream jpg=new ByteArrayOutputStream();
   try{if(!image.compress(Bitmap.CompressFormat.JPEG,88,jpg))throw new IOException("Cannot convert this photo");}finally{image.recycle();}
   bytes=jpg.toByteArray();name="Photo.jpg";
  }
  if(bytes.length==0||bytes.length>8388608)throw new IOException("Choose a nonempty file up to 8 MB");
  return obj("op","send","filename",name,"file",Base64.encodeToString(bytes,Base64.NO_WRAP));
 }
 protected void onActivityResult(int r,int result,Intent data){super.onActivityResult(r,result,data);if(result!=RESULT_OK||data==null)return;Uri uri=data.getData();if(uri==null){noticeFile("No file selected");return;}if(r==3){selectPhoto(uri);return;}String target=room;
 if(r==1){preparingFile=true;noticeFile("Preparing attachment…");}
 new Thread(()->{try{if(r==1){
  JSONObject payload=attachment(uri);
  runOnUiThread(()->{preparingFile=false;sendWhenReady(payload,target);});}
 else{byte[] b=read(connect("file/"+download).getInputStream());try(OutputStream out=getContentResolver().openOutputStream(uri)){out.write(b);}}}catch(Exception e){runOnUiThread(()->{if(r==1)preparingFile=false;noticeFile("File error: "+e.getMessage());});}}).start();}
}
