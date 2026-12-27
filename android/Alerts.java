package net.pidge.circle;
import android.app.*;
import android.content.*;
import android.os.*;
import java.io.*;
import java.net.*;
import java.util.*;
import org.json.*;

public class Alerts extends Service {
 static volatile boolean visible;
 static final String PERM="android.permission.POST_NOTIFICATIONS";
 static boolean allowed(Context c){return Build.VERSION.SDK_INT<33||c.checkSelfPermission(PERM)==0;}
 static boolean enabled(SharedPreferences p){return !p.getString("key","").isEmpty()&&(p.getBoolean("dmAlerts",false)||p.getBoolean("lobbyAlerts",false));}
 static void apply(Context c,SharedPreferences p){
  Intent i=new Intent(c,Alerts.class);
  if(enabled(p)&&allowed(c))c.startForegroundService(i);
  else c.stopService(i);
 }
 NotificationManager nm;SharedPreferences p;
 volatile boolean stopped;
 volatile HttpURLConnection active;
 Thread worker;
 public IBinder onBind(Intent i){return null;}
 PendingIntent tap(String room){
  Intent open=new Intent(this,Pidge.class).setAction("net.pidge.circle."+room);
  if(!room.isEmpty())open.putExtra("conversation",room);
  return PendingIntent.getActivity(this,0,open,PendingIntent.FLAG_UPDATE_CURRENT|PendingIntent.FLAG_IMMUTABLE);
 }
 void coo(String id,String title,String sample,int priority){
  NotificationChannel ch=new NotificationChannel(id,title,priority);
  ch.setSound(android.net.Uri.parse("android.resource://"+getPackageName()+"/raw/"+sample),
   new android.media.AudioAttributes.Builder().setUsage(android.media.AudioAttributes.USAGE_NOTIFICATION)
    .setContentType(android.media.AudioAttributes.CONTENT_TYPE_SONIFICATION).build());
  nm.createNotificationChannel(ch);
 }
 public void onCreate(){
  super.onCreate();p=getSharedPreferences("pidge",0);nm=getSystemService(NotificationManager.class);
  nm.createNotificationChannel(new NotificationChannel("watch","Connection",NotificationManager.IMPORTANCE_LOW));
  coo("dm","Direct messages","direct_coo",NotificationManager.IMPORTANCE_HIGH);
  coo("lobby","Lobby","lobby_coo",NotificationManager.IMPORTANCE_DEFAULT);
 }
 public int onStartCommand(Intent intent,int flags,int id){
  if(!enabled(p)||!allowed(this)){stopSelf();return START_NOT_STICKY;}
  startForeground(41,new Notification.Builder(this,"watch").setSmallIcon(android.R.drawable.stat_notify_chat)
   .setContentTitle("Pidge").setContentText("Background connection").setOnlyAlertOnce(true).setContentIntent(tap("")).setOngoing(true).build());
  if(worker==null){worker=new Thread(this::listen,"Pidge alerts");worker.start();}
  return START_STICKY;
 }
 void listen(){
  long delay=1500;
  while(!stopped&&enabled(p)&&allowed(this)){
   HttpURLConnection c=null;
   try{
    long cursor=p.getLong("alertCursor",-1);
    active=c=(HttpURLConnection)new URL(p.getString("endpoint","")+"alerts?after="+cursor).openConnection();
    c.setInstanceFollowRedirects(false);c.setConnectTimeout(10000);c.setReadTimeout(40000);
    c.setRequestProperty("Authorization","Bearer "+p.getString("key",""));
    if(c.getResponseCode()==401){stopSelf();return;}
    if(c.getResponseCode()!=200)throw new IOException();
    StringBuilder b=new StringBuilder();
    try(BufferedReader r=new BufferedReader(new InputStreamReader(c.getInputStream(),"UTF-8"))){
     String line;while((line=r.readLine())!=null)b.append(line);
    }
    JSONObject result=new JSONObject(b.toString());JSONArray events=result.getJSONArray("events");
    Map<String,JSONObject> latest=new HashMap<>();
    for(int i=0;i<events.length();i++){JSONObject e=events.getJSONObject(i);latest.put(e.getString("room"),e);}
    for(String room:latest.keySet()){
     boolean lobby=room.equals("plaza");
     if(stopped||visible||!p.getBoolean(lobby?"lobbyAlerts":"dmAlerts",false))continue;
     String name=latest.get(room).getString("name");
     nm.notify(room,42,new Notification.Builder(this,lobby?"lobby":"dm")
      .setSmallIcon(android.R.drawable.stat_notify_chat).setContentTitle(lobby?"Pidge | Lobby":name)
      .setContentText(lobby?name+" sent a message":"New direct message")
      .setVisibility(Notification.VISIBILITY_PRIVATE).setCategory(Notification.CATEGORY_MESSAGE)
      .setContentIntent(tap(room)).setAutoCancel(true).build());
    }
    if(!stopped)p.edit().putLong("alertCursor",result.getLong("cursor")).apply();
    delay=1500;
   }catch(Exception e){
    if(stopped)return;
    try{Thread.sleep(delay);}catch(InterruptedException stop){return;}
    delay=Math.min(delay*2,60000);
   }finally{active=null;if(c!=null)c.disconnect();}
  }
  stopSelf();
 }
 public void onDestroy(){
  stopped=true;if(worker!=null)worker.interrupt();
  HttpURLConnection c=active;if(c!=null)new Thread(c::disconnect).start();
  super.onDestroy();
 }
}
