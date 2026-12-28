"""Pidge shared messenger features. State belongs to an account unless marked per-device."""
import re,secrets,time,json,sqlite3,hashlib
from aiohttp import web
def init(conn):
 global db
 db=conn
 db.executescript("""
 create table if not exists boardnotes(room text,n integer,uid text,body text,done integer,primary key(room,n));
 create table if not exists options(uid text,k text,v text,primary key(uid,k));
 create table if not exists circles(id text primary key,title text,creator text);
 create table if not exists members(id text,uid text,primary key(id,uid));
 create table if not exists lettering(seq integer primary key,style text);
 create table if not exists stamps(uid text,k text,img blob,primary key(uid,k));
 """)
def one(q,*args):return db.execute(q,args).fetchone()
def get(u,k,default=''):
 r=one('select v from options where uid=? and k=?',u,k)
 return r[0] if r else default
def put(u,k,v):db.execute('insert or replace into options values(?,?,?)',(u,k,v))
def member(u,r):return bool(one('select 1 from members where id=? and uid=?',r,u))
def private(u,r):return r.startswith('g') and member(u,r)
def dm(r):return ':' in r
def paired(u,v):return bool(one('select 1 from buddies where a=? and b=?',*sorted([u,v])))
def direct(u,r):return r.replace(u,'').strip(':') if dm(r) else 'plaza' if r=='lounge' else r
def emit(r,u,body,kind='send',color=4,fid='',filename='',source=''):
 seq=db.execute('insert into messages(room,author,stamp,body,color,file,filename,kind) values(?,?,?,?,?,?,?,?)',(r,u,int(time.time()),body,color,fid,filename,kind)).lastrowid
 db.execute('insert or replace into lettering values(?,?)',(seq,get(u,'style')))
 db.execute('insert or replace into origin values(?,?)',(seq,source))
 db.execute('insert or replace into alerts(seq) values(?)',(seq,))
 db.execute('delete from alerts where event <= (select max(event) from alerts)-512')
 return seq
def respond(r,u,now):
 if not dm(r):return
 target=direct(u,r)
 away=one('select away from people where id=?',target)[0]
 msg=get(target,'reply')
 if away and msg and now-int(get(target,'last:'+u,'0'))>=900:
  put(target,'last:'+u,str(now))
  emit(r,target,'Away: '+(away if msg=='on' else msg),'auto')
views={};notices={};presence={}
HELP=['/away text • /reply text • /back • /playing song • /invisible on or off',
 '/board creates #Household • In private rooms: /pin text, /pins, /done number, /reopen number, /unpin number',
 '/room title • inside it /invitebuddy name • /members • /leave',
 'In a DM: /group name or /watch on. Use /fold group, /unfold group, /sounds on',
 '/style bold italic underline serif plum • /wall mint • /wink heart • /nudge',
 '/find words • /date YYYY-MM-DD • /older • /live • /stamp word after posting a photo • /use word']
def command(u,r,source,body,now):
 key=(source,r)
 if body[:1] not in ('/','!') or body.startswith('//'):return None
 cmd,_,arg=body[1:].partition(' ');cmd=cmd.lower();arg=arg.strip()
 if cmd=='board':
  board=one('select id from circles where creator=? and id=?',u,get(u,'household'))
  if not board:
   if one('select count(*) from circles where creator=?',u)[0]>=24:return 'Room limit reached.'
   gid='g'+secrets.token_hex(5)[:9]
   db.execute('insert into circles values(?,?,?)',(gid,'Household',u))
   db.execute('insert into members values(?,?)',(gid,u))
   put(u,'household',gid)
  return 'Open #Household in Buddies. Invite with /invitebuddy name. Only members see notes. Use /pin text and /pins.'
 if cmd in ('pin','pins','done','reopen','unpin'):
  if not private(u,r):return 'Open a private room first. Use /board to create a household board.'
  if cmd=='pins':
   rows=db.execute('select n,body,done from boardnotes where room=? order by done,n',(r,)).fetchall()
   return [('[x]' if done else '[ ]')+str(n)+' '+body for n,body,done in rows] or 'Empty board. Use /pin followed by a note.'
  if cmd=='pin':
   if not arg or len(arg)>140:return 'Enter a note of 1 to 140 characters.'
   if one('select count(*) from boardnotes where room=?',r)[0]>=24:return 'Board full. Remove a note with /unpin number.'
   n=one('select coalesce(max(n),0)+1 from boardnotes where room=?',r)[0]
   n=max(n,int(get(r,'nextPin','1')));put(r,'nextPin',str(n+1))
   db.execute('insert into boardnotes values(?,?,?,?,0)',(r,n,u,arg))
   line='Pinned #'+str(n)+'  '+arg
  else:
   if not re.fullmatch('[0-9]{1,8}',arg):return 'Enter a note number from /pins.'
   n=int(arg)
   row=one('select uid,body from boardnotes where room=? and n=?',r,n)
   if not row:return 'No such note on this board.'
   if cmd=='unpin':
    if u!=row[0] and one('select creator from circles where id=?',r)[0]!=u:return 'Only the author or room owner can remove a note.'
    db.execute('delete from boardnotes where room=? and n=?',(r,n))
   else:db.execute('update boardnotes set done=? where room=? and n=?',(int(cmd=='done'),r,n))
   line={'done':'Done','reopen':'Reopened','unpin':'Unpinned'}[cmd]+' #'+str(n)+'  '+row[1]
  emit(r,u,line,source=source)
  views.pop((source,r),None)
  return []
 if cmd=='nudge':return None
 if cmd not in 'help away reply back playing invisible group watch sounds fold unfold room invitebuddy members leave style wall find date older live wink stamp use'.split():
  if body.startswith('!'):return None
  return 'Unknown command. Try /help or start with // to send a literal slash.'
 if cmd=='help':return HELP
 if cmd=='away':
  if not arg:return 'Try /away Out for lunch'
  db.execute('update people set away=? where id=?',(arg[:60],u));return 'Away message saved.'
 if cmd=='back':
  db.execute("update people set away='' where id=?",(u,));put(u,'invisible','off');return 'Online again.'
 if cmd in ('reply','playing'):
  put(u,cmd,'' if arg.lower()=='off' else arg[:80]);return ('Auto reply' if cmd=='reply' else 'Now playing')+' updated.'
 if cmd in ('invisible','watch','sounds'):
  if arg.lower() not in ('on','off'):return 'Use on or off.'
  if cmd=='watch' and not dm(r):return 'Open a direct chat first.'
  put(u,cmd+(':'+direct(u,r) if cmd=='watch' else ''),arg.lower());return cmd.title()+' '+arg.lower()
 if cmd=='group':
  if not dm(r) or not paired(u,direct(u,r)):return 'Open a buddy conversation first.'
  put(u,'group:'+direct(u,r),'' if arg.lower()=='off' else arg[:20]);return 'Buddy group updated.'
 if cmd in ('fold','unfold'):
  if not arg:return 'Include a group name.'
  put(u,'fold:'+arg[:20].casefold(),str(int(cmd=='fold')));return arg[:20]+(' collapsed.' if cmd=='fold' else ' expanded.')
 if cmd=='room':
  if not arg or len(arg)>16 or not re.fullmatch(r'[\w .!?-]+',arg):return 'Choose a room name up to 16 letters.'
  if one('select count(*) from circles where creator=?',u)[0]>=24:return 'Room limit reached.'
  gid='g'+secrets.token_hex(5)[:9]
  db.execute('insert into circles values(?,?,?)',(gid,arg,u));db.execute('insert into members values(?,?)',(gid,u))
  return 'Open #'+arg+' from Buddies, then /invitebuddy name. New members can read past messages.'
 if cmd in ('invitebuddy','members','leave'):
  if not private(u,r):return 'Open your private room first.'
  if cmd=='members':return 'Members: '+', '.join(x[0] for x in db.execute('select name from people join members on members.uid=people.id where members.id=?',(r,)))
  if one('select creator from circles where id=?',r)[0]!=u:
   if cmd=='leave':return 'leave-room'
   return 'Only the room creator can add members.'
  if cmd=='leave':return 'The creator must remain in this room.'
  v=next((p[0] for p in db.execute('select id,name from people') if p[1].casefold()==arg.casefold()),None)
  if not v or not paired(u,v):return 'Use an existing buddy’s exact name.'
  db.execute('insert or ignore into members values(?,?)',(r,v));return 'Added '+arg+'.'
 if cmd=='style':
  words=arg.lower().split()
  if words==['off']:words=[]
  if not set(words)<=set('bold italic underline serif mono plum navy forest'.split()):return 'Try /style bold serif plum or /style off.'
  put(u,'style',' '.join(dict.fromkeys(words)));return 'Message style updated.'
 if cmd=='wall':
  if arg.lower() not in ('mint','peach','sky','lilac','off'):return 'Choose mint, peach, sky, lilac or off.'
  put(u,'wall:'+r,arg.lower());return 'Background updated for you.'
 if cmd=='live':views.pop(key,None);return 'Live chat.'
 if cmd in ('find','date','older'):
  if cmd=='date':
   try:time.strptime(arg,'%Y-%m-%d')
   except ValueError:return 'Use /date YYYY-MM-DD (UTC).'
  if cmd=='find' and not arg:return 'Include a search term.'
  mode,value,page=views.get(key,('all','',0))
  views[key]=(mode,value,min(10000,page+1)) if cmd=='older' else (cmd,arg[:100],0)
  return 'History view. /older for earlier matches or /live to return.'
 if cmd=='wink':
  if arg.lower() not in ['heart','wave','star','']:return 'Try /wink heart, wave or star.'
  return ('wink',arg.lower() or 'heart')
 if cmd in ('stamp','use'):
  name=arg.lower()
  if not re.fullmatch('[a-z0-9_]{1,16}',name):return 'Choose a short shortcut, e.g. /stamp yay'
  if cmd=='stamp':
   img=one("select content from blobs join messages on messages.file=blobs.id where messages.room=? and messages.author=? and messages.kind='photo' order by messages.seq desc limit 1",r,u)
   if not img or len(img[0])>262144:return 'Post a small image (up to 256 KB) here first.'
   if one('select count(*) from stamps where uid=? and k!=?',u,name)[0]>=24:return '24 shortcuts maximum.'
   db.execute('insert or replace into stamps values(?,?,?)',(u,name,img[0]));return 'Saved. Send with /use '+name
  img=one('select img from stamps where uid=? and k=?',u,name)
  if not img:return 'No saved image for that shortcut.'
  return ('stamp',name,img[0])
def feed(u,r,source,people,now):
 opts=dict(db.execute('select k,v from options where uid=?',(u,)))
 changes=[]
 prev=presence.get(source,{})
 states={}
 for p in people:
  v=p['id'];hide=get(v,'invisible')=='on'
  if hide and v!=u:p.update(status='offline',seen=0,away='')
  tune=get(v,'playing')
  if tune and not hide and v!=u:p['away']=(p['away']+'  |  ' if p['away'] else '')+'Playing: '+tune
  group=opts.get('group:'+v,'');p.update(group=group,folded=bool(group and opts.get('fold:'+group.casefold())=='1'))
  states[v]=p['status']!='offline'
  watch=opts.get('watch:'+v)=='on'
  if v!=u and v in prev and states[v]!=prev[v] and (watch or (p['buddy'] and opts.get('sounds')=='on')):
   changes.append(dict(name=p['name'],online=states[v],watch=watch))
 presence[source]=states
 for g,title in db.execute('select circles.id,title from circles join members using(id) where uid=?',(u,)):
  people.append(dict(id=g,name='#'+title,status='room',away='',buddy=True,avatar='',color=4,group='Rooms',folded=False))
 people.sort(key=lambda p:(not p['buddy'],p['group'].casefold()))
 mode,value,page=views.get((source,r),('all','',0))
 sql='select m.*,coalesce(l.style,"") as style from messages m left join lettering l using(seq) where room=?'
 params=[r]
 if mode=='find':sql+=" and (instr(lower(body),lower(?)) or instr(lower(filename),lower(?)))";params.extend([value,value])
 if mode=='date':sql+=" and date(stamp,'unixepoch')=?";params.append(value)
 msgs=[dict(m) for m in db.execute(sql+' order by m.seq desc limit 60 offset ?',params+[page*60])][::-1]
 return msgs,changes,opts.get('wall:'+r,''), (source,r) in views
