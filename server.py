"""Pidge. Private circle for a small group. Run from its own state directory."""
from aiohttp import web
import time,sqlite3,secrets,hashlib,os,re,json,base64,sys
from pathlib import Path
os.umask(0o077)
root=Path(__file__).resolve().parent
db=sqlite3.connect('pidge.sqlite')
db.row_factory=sqlite3.Row
db.executescript('''
create table if not exists people(id text primary key,name text,away text,avatar text,color integer,seen integer);
create table if not exists buddies(a text,b text,primary key(a,b));
create table if not exists first_login(uid text primary key);
create table if not exists requests(hash text primary key,code text unique,name text,target text,expires integer);
create table if not exists keys(hash text primary key,uid text);
create table if not exists invites(hash text primary key,uid text,expires integer);
create table if not exists messages(seq integer primary key,room text,author text,stamp integer,body text,color integer,file text,filename text,kind text);
create table if not exists origin(seq integer primary key,device text);
create index if not exists idx on messages(room,seq);
create table if not exists blobs(id text primary key,room text,content blob);
''')
def digest(s):return hashlib.sha256(s.encode()).hexdigest()
def single(sql,*args):return db.execute(sql,args).fetchone()
def unclaimed(uid):
 return bool(uid and single("select 1 from first_login f join people p on f.uid=p.id where f.uid=? and p.seen=0 and (select count(*) from keys where uid=f.uid)=1",uid))
def claimed(uid):
 if single("select 1 from first_login where uid=?",uid):
  db.execute("delete from first_login where uid=?",(uid,))
  db.execute("delete from requests where target=?",(uid,))
def reviewer(r,owner):
 return owner if not r['target'] or unclaimed(r['target']) else r['target']
def reviews(uid,owner,now):
 result=[]
 for r in db.execute("select * from requests where expires>? order by rowid desc",(now,)):
  if reviewer(r,owner)!=uid:continue
  retry=bool(r['target'] and uid==owner and r['target']!=owner)
  result.append(dict(code=r['code'],name=r['name']+(' (first sign-in retry)' if retry else ''),device=bool(r['target']) and not retry,retry=retry))
 return result
def validname(name,uid=''):
 import unicodedata
 if not isinstance(name,str) or not name.strip() or len(name.strip())>16:raise web.HTTPBadRequest()
 name=unicodedata.normalize('NFKC',name.strip())
 if len(name)>16 or not re.fullmatch(r'[\w .!?-]+',name) or not any(c.isalnum() for c in name):raise web.HTTPBadRequest()
 if any(p['id']!=uid and name.casefold()==p['name'].casefold() for p in db.execute('select id,name from people')):raise web.HTTPConflict()
 return name
def connect(a,b):
 db.execute('insert or ignore into buddies values(?,?)',tuple(sorted((a,b))))
def makeuser(name):
 uid=secrets.token_hex(5)
 db.execute('insert into people values(?,?,?,?,?,0)',(uid,name,'','',4))
 return uid
def issue(uid='',life=86400):
 k=secrets.token_hex(32)
 db.execute('insert into invites values(?,?,?)',(digest(k),uid,int(time.time())+life))
 return k
if not single('select id from people'):
 with db:
  owner=makeuser('')
  Path('first.txt').write_text(issue(owner,604800))
def token(uid,key):db.execute('insert into keys values(?,?)',(digest(key),uid))
def auth(req):
 s=req.headers.get('Authorization','')
 if not re.fullmatch('Bearer [a-f0-9]{64}',s): raise web.HTTPUnauthorized()
 r=single('select uid from keys where hash=?',digest(s[7:]))
 if not r:raise web.HTTPUnauthorized()
 return r[0]
def text(s,n):
 if not isinstance(s,str):raise web.HTTPBadRequest()
 return ' '.join(s.split())[:n]
import importlib.util
_spec=importlib.util.spec_from_file_location("classic",root/"classic.py")
classic=importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(classic)
classic.init(db)
def roomof(uid,to):
 if isinstance(to,str) and classic.private(uid,to):return to
 if to=='plaza':return 'lounge'
 if uid==to or not isinstance(to,str) or not single('select id from people where id=?',to):raise web.HTTPBadRequest()
 return ':'.join(sorted([uid,to]))
typing={};limits={}
def throttle(uid,action,period):
 now=time.monotonic()
 if limits.get((uid,action),0)>now:raise web.HTTPTooManyRequests()
 limits[uid,action]=now+period
def image_type(b):
 if b.startswith(b'\xff\xd8\xff'):return 'mjpeg'
 if b.startswith(b'\x89PNG\r\n\x1a\n'):return 'png'
 if b.startswith((b'GIF87a',b'GIF89a')):return 'gif'
 if b.startswith(b'RIFF') and b[8:12]==b'WEBP':return 'webp'
 return ''

import asyncio,subprocess
preview_slots=asyncio.Semaphore(2)
preview_cache={}
def convert_preview(codec,data,small):
 w,h=(80,56) if small else (480,320)
 filt=f'scale={w}:{h}:force_original_aspect_ratio=decrease:flags=area,setsar=1'
 if small:filt+=' ,pad=80:56:(ow-iw)/2:(oh-ih)/2:color=0x302947'
 out=['-pix_fmt','rgb565le','-f','rawvideo'] if small else ['-c:v','mjpeg','-q:v','4','-f','image2pipe']
 try:
  if small=='paper':
   filt='scale=144:72:force_original_aspect_ratio=increase:flags=area,crop=144:72,setsar=1'
  if small=='portrait':
   filt='scale=72:72:force_original_aspect_ratio=increase:flags=area,crop=72:72,setsar=1'
   out=['-pix_fmt','yuyv422','-f','rawvideo']
  if small=='wii':
   filt='scale=640:480:force_original_aspect_ratio=decrease:force_divisible_by=2:flags=bicubic,setsar=1,pad=640:480:(ow-iw)/2:(oh-ih)/2:color=black'
   out=['-pix_fmt','yuyv422','-f','rawvideo']
  p=subprocess.run(['ffmpeg','-v','error','-nostdin','-protocol_whitelist','pipe','-threads','1','-max_pixels','32000000','-f','image2pipe','-c:v',codec,'-i','pipe:0','-vf',filt,'-frames:v','1','-threads','1',*out,'pipe:1'],input=data,stdout=subprocess.PIPE,stderr=subprocess.DEVNULL,timeout=6)
  if small=='paper':return p.stdout if p.returncode==0 and len(p.stdout)==20736 else b''
  if small=='portrait':return p.stdout if p.returncode==0 and len(p.stdout)==10368 else b''
  if small=='wii':return p.stdout if p.returncode==0 and len(p.stdout)==614400 else b''
  if p.returncode==0 and (len(p.stdout)==8960 if small else p.stdout.startswith(b'\xff\xd8')):return p.stdout
 except (OSError,subprocess.TimeoutExpired):pass
 return b''
portrait_cache={}
async def card_portraits(roster,people,first,known):
 if type(first)!=int or first<0 or not isinstance(known,list):return
 avatars={p['id']:p['avatar'] for p in people if p['avatar']}
 sent=set(x for x in known[:12] if isinstance(x,str))
 for index,buddy in enumerate(roster):
  raw=avatars.get(buddy['id'])
  if not raw:continue
  tag=digest(raw)[:24]
  buddy['portrait']=tag
  if not first<=index<first+3 or tag in sent:continue
  async with preview_slots:
   if tag not in portrait_cache:
    try:photo=base64.b64decode(raw.split(',',1)[1],validate=True)
    except (ValueError,IndexError):continue
    frame=await asyncio.to_thread(convert_preview,'mjpeg',photo,'portrait')
    if len(portrait_cache)>=64:portrait_cache.pop(next(iter(portrait_cache)))
    portrait_cache[tag]=base64.b64encode(frame).decode()
   if portrait_cache[tag]:
    buddy['face']=portrait_cache[tag]
    sent.add(tag)

async def preview(fid,small):
 key=(fid,small)
 async with preview_slots:
  if key not in preview_cache:
   row=single('select content from blobs where id=?',fid)
   if not row:return b''
   codec=image_type(row[0])
   if not codec:return b''
   data=await asyncio.to_thread(convert_preview,codec,row[0],small)
   if small=='wii':
    views=[k for k in preview_cache if k[1]=='wii']
    if len(views)>=4:preview_cache.pop(views[0])
   if len(preview_cache)>=96:preview_cache.pop(next(iter(preview_cache)))
   preview_cache[key]=data
  return preview_cache[key]
# Keep a monotonic cursor even if clearing the Lobby reuses message numbers.
db.execute('create table if not exists alerts(event integer primary key autoincrement,seq integer unique)')
wake=None
def signal_alert():
 global wake
 if wake is not None:wake.set()
 wake=None

async def alerts(req):
 global wake
 uid=auth(req)
 try:after=int(req.query.get('after','-1'))
 except ValueError:raise web.HTTPBadRequest()
 def head():
  return (single("select seq from sqlite_sequence where name='alerts'") or [0])[0]
 if after<0 or after>head():return web.json_response(dict(cursor=head(),events=[]))
 if after==head() and req.query.get("instant")!="1":
  if wake is None:wake=asyncio.Event()
  try:await asyncio.wait_for(wake.wait(),25)
  except asyncio.TimeoutError:pass
 if auth(req)!=uid:raise web.HTTPUnauthorized()
 events=[]
 for row in db.execute('''select m.room,m.author,p.name,m.kind from alerts a join messages m on m.seq=a.seq
 join people p on m.author=p.id where a.event>? and m.author!=?
 and (m.room='lounge' or m.room like ? or m.room like ? or m.room in (select id from members where uid=?)) order by a.event''',(after,uid,uid+':%','%:'+uid,uid)):
  events.append(dict(room=classic.direct(uid,row[0]),name=row[2],kind=row[3]))
 return web.json_response(dict(cursor=head(),events=events))

SMILE_NAMES={'\U0001f600': 'Grin', '\U0001f603': 'Happy', '\U0001f604': 'Big smile', '\U0001f601': 'Beaming', '\U0001f606': 'Laughing', '\U0001f605': 'Phew', '\U0001f602': 'Tears of joy', '\U0001f923': 'Rolling with laughter', '\U0001f60a': 'Blushing', '\U0001f607': 'Angel', '\U0001f642': 'Smile', '\U0001f609': 'Wink', '\U0001f60d': 'Heart eyes', '\U0001f970': 'In love', '\U0001f618': 'Kiss', '\U0001f60b': 'Delicious', '\U0001f61c': 'Tongue out', '\U0001f92a': 'Goofy', '\U0001f917': 'Hug', '\U0001f60e': 'Cool', '\U0001f913': 'Nerd', '\U0001f973': 'Party', '\U0001f929': 'Starstruck', '\U0001f60f': 'Smirk', '\U0001f914': 'Thinking', '\U0001f928': 'Really?', '\U0001f92d': 'Giggle', '\U0001f92b': 'Shhh', '\U0001f610': 'Neutral', '\U0001f62c': 'Awkward', '\U0001f644': 'Eye roll', '\U0001f634': 'Sleepy', '\U0001f97a': 'Please', '\U0001f622': 'Sad', '\U0001f62d': 'Sobbing', '\U0001f631': 'Scream', '\U0001f633': 'Surprised', '\U0001f621': 'Angry', '\U0001f92c': 'Swearing', '\U0001f92f': 'Mind blown', '\U0001f912': 'Fever', '\U0001f922': 'Queasy', '\U0001f92e': 'Sick', '\U0001f635': 'Dizzy', '\U0001f608': 'Devil', '\U0001f47b': 'Ghost', '\U0001f480': 'Skull', '\U0001f916': 'Robot', '\U0001f44d': 'Thumbs up', '\U0001f44e': 'Thumbs down', '\U0001f44b': 'Wave', '\U0001f44f': 'Applause', '\U0001f64c': 'Celebrate', '\U0001f64f': 'Thanks', '\U0001f91d': 'Handshake', '\u270c': 'Peace', '\u2764': 'Heart', '\U0001f494': 'Broken heart', '\U0001f49c': 'Purple heart', '\U0001f495': 'Two hearts', '\U0001f48b': 'Kiss mark', '\U0001f339': 'Rose', '\u2728': 'Sparkles', '\U0001f525': 'Fire', '\U0001f426': 'Bird', '\U0001f54a': 'Dove', '\U0001f431': 'Cat', '\U0001f436': 'Dog', '\U0001f438': 'Frog', '\U0001f986': 'Duck', '\U0001f427': 'Penguin', '\U0001f423': 'Chick', '\U0001f382': 'Cake', '\U0001f355': 'Pizza', '\u2615': 'Coffee', '\U0001f37b': 'Cheers', '\U0001f389': 'Confetti', '\U0001f381': 'Gift', '\u2b50': 'Star', '\U0001f308': 'Rainbow'}
def console_text(s,emoji):
 if emoji==1:return s[:220]
 return ''.join('['+SMILE_NAMES[t]+']' if t in SMILE_NAMES else t for t in s.replace(chr(65039),'')).encode('ascii','replace').decode()[:220]

async def api(req):
 if req.content_type!='application/json':raise web.HTTPBadRequest()
 try:d=await req.json()
 except ValueError:raise web.HTTPBadRequest()
 if not isinstance(d,dict):raise web.HTTPBadRequest()
 now=int(time.time());op=d.get('op');console=req.path.endswith('/console')
 owner=single('select id from people order by rowid limit 1')[0]
 if console and re.fullmatch('Bearer [0-9a-f]{64}',req.headers.get('Authorization','')):
  device=digest(req.headers['Authorization'][7:])
  if not single('select uid from keys where hash=?',device):
   with db:
    db.execute('delete from requests where expires<=?',(now,))
    row=single('select code from requests where hash=?',device)
    if row:return web.json_response(dict(signup=True,code=row[0]))
    if op!='rename':return web.json_response(dict(signup=True))
    name=text(d.get('name',''),16)
    target=next((p['id'] for p in db.execute('select id,name from people') if p['name'] and p['name'].casefold()==name.casefold()),'')
    if not target:name=validname(name)
    if single('select count(*) from requests')[0]>=40:raise web.HTTPTooManyRequests()
    code=secrets.token_hex(4).upper()
    db.execute('insert into requests values(?,?,?,?,?)',(device,code,name,target,now+600))
    return web.json_response(dict(signup=True,code=code))
 if op in ('request','poll'):
  k=digest(text(d.get('secret'),64))
  if not re.fullmatch('[0-9a-f]{64}',d.get('secret','')):raise web.HTTPBadRequest()
  with db:
   db.execute('delete from requests where expires<=?',(now,))
   accepted=single('select uid from keys where hash=?',k)
   if accepted:
    claimed(accepted[0])
    return web.json_response(dict(approved=True),headers={'Cache-Control':'no-store'})
   pending=single('select code from requests where hash=?',k)
   if pending:return web.json_response(dict(code=pending[0]))
   if op=='poll':raise web.HTTPGone()
   target=''
   if d.get('existing') is True:
    name=text(d.get('name'),16)
    target=next((p['id'] for p in db.execute('select id,name from people') if p['name'] and p['name'].casefold()==name.casefold()),'')
    if not target:raise web.HTTPNotFound()
   else:
    try:name=validname(d.get('name'))
    except web.HTTPConflict:
     name=text(d.get('name'),16)
     target=next((p['id'] for p in db.execute('select id,name from people') if p['name'].casefold()==name.casefold()),'')
     if not unclaimed(target):raise
   if single('select count(*) from requests')[0]>=40:raise web.HTTPTooManyRequests()
   code=secrets.token_hex(4).upper()
   db.execute('insert into requests values(?,?,?,?,?)',(k,code,name,target,now+600))
   return web.json_response(dict(code=code))
 if op=='join':
  k=digest(text(d.get('invite'),64))
  with db:
   r=single('select uid from invites where hash=? and expires>?',k,now)
   if not r:raise web.HTTPForbidden()
   db.execute('delete from invites where hash=?',(k,))
   uid=r[0]
   if not uid:
    uid=makeuser(validname(d.get('name')))
    connect(uid,single('select id from people order by rowid limit 1')[0])
   elif not single('select name from people where id=?',uid)[0]:
    db.execute('update people set name=? where id=?',(validname(d.get('name'),uid),uid))
   secret=secrets.token_hex(32);token(uid,secret)
  return web.json_response(dict(key=secret))
 uid=auth(req);to=d.get('to','') or 'plaza';room=roomof(uid,to)
 me=single('select * from people where id=?',uid)
 if console and not me['name'] and op!='rename':return web.json_response(dict(signup=True))
 with db:
  claimed(uid)
  if op=='clear':
   if uid!=owner:raise web.HTTPForbidden()
   if d.get('to')!='plaza' or d.get('confirm') is not True:raise web.HTTPBadRequest()
   db.execute("delete from lettering where seq in (select seq from messages where room='lounge')")
   db.execute("delete from alerts where seq in (select seq from messages where room='lounge')")
   db.execute("delete from origin where seq in (select seq from messages where room='lounge')")
   db.execute("delete from options where k in ('offer:lounge','wall:lounge') and (k='offer:lounge' or v like 'image:%')")
   db.execute("delete from blobs where room='lounge'")
   db.execute("delete from messages where room='lounge'")
  if op in ('approve','deny'):
   code=text(d.get('code'),8)
   r=single('select * from requests where code=? and expires>?',code,now)
   if not r or reviewer(r,owner)!=uid:raise web.HTTPForbidden()
   if op=='approve':
    target=r['target']
    if not target:
     target=makeuser(validname(r['name']))
     connect(owner,target)
     db.execute('insert into first_login values(?)',(target,))
     # A second submission may already be waiting when the first is approved.
     for other in list(db.execute("select hash,name from requests where target=''")):
      if other['name'].casefold()==r['name'].casefold():
       db.execute('update requests set target=? where hash=?',(target,other['hash']))
    elif uid==owner and target!=owner and unclaimed(target):
     # Replacement is explicit. The old unused login must stop working.
     db.execute('delete from keys where uid=?',(target,))
     db.execute('delete from requests where target=?',(target,))
    db.execute('insert into keys values(?,?)',(r['hash'],target))
   db.execute('delete from requests where code=?',(code,))
  if op=='buddy':
   if not classic.dm(room):raise web.HTTPBadRequest()
   connect(uid,to)
  if op in ('invite','device'):
   if op=='invite' and uid!=single('select id from people order by rowid limit 1')[0]:raise web.HTTPForbidden()
   throttle(uid,'invite',2)
   return web.json_response(dict(invite=issue('' if op=='invite' else uid,86400 if op=='invite' else 600)))
  if op=='consoleKey':
   throttle(uid,'key',3)
   raw=secrets.token_bytes(64);token(uid,raw[:32].hex())
   return web.Response(body=raw,content_type='application/octet-stream')
  if op=='profile':
   name=validname(d.get('name'),uid);away=text(d.get('away',''),60)
   pic=d.get('avatar',me['avatar'])
   if not isinstance(pic,str) or len(pic)>32000 or (pic and not re.fullmatch('data:image/jpeg;base64,[a-zA-Z0-9+/=]+',pic)):raise web.HTTPBadRequest()
   color=d.get('color',4)
   if type(color)!=int or not 0<=color<6:raise web.HTTPBadRequest()
   db.execute('update people set name=?,away=?,avatar=?,color=? where id=?',(name,away,pic,color,uid))
  if console and op=='rename' and d.get('name'):
   db.execute('update people set name=? where id=?',(validname(d['name'],uid),uid))
  if now-me['seen']>=5:db.execute('update people set seen=? where id=?',(now,uid))
  source=digest('origin:'+req.headers['Authorization'])
  for key in list(typing):
   if typing[key]<=now or key[2]==source:del typing[key]
  if d.get('typing') is True and op=='sync' and classic.get(uid,'invisible')!='on':
   typing[uid,room,source]=now+6
  body=text(d.get('text',''),800) if op=='send' else ''
  fid=filename=''
  cmd=None
  if op=='send' and not d.get('file'):
   action,_,arg=body[1:].partition(' ')
   if body[:1] in ('/','!') and action in ('paper','sharewall','unsharewall','followwall'):
    if action in ('sharewall','unsharewall') and uid!=owner:cmd='Only the Pidge owner can share backgrounds.'
    elif action=='unsharewall':
     classic.put(owner,'offer:'+room,'');cmd='Shared background removed.'
    elif action=='followwall':
     if classic.get(owner,'offer:'+room):
      classic.put(uid,'wall:'+room,'follow');cmd='Using the shared background.'
     else:cmd='No shared background in this conversation.'
    else:
     pick=single("select file,author from messages where room=? and kind='photo' and file=?",room,arg)
     if not pick:cmd='Choose a photo from this conversation.'
     elif action=='sharewall' and pick[1]!=uid:cmd='Share only pictures you posted.'
     elif action=='sharewall':
      classic.put(owner,'offer:'+room,arg);cmd='Background available to this conversation.'
     else:
      classic.put(uid,'wall:'+room,'image:'+arg);cmd='Personal background set.'
   else:cmd=classic.command(uid,room,source,body,now)
  if isinstance(cmd,(str,list)):
   if cmd=='leave-room':
    db.execute('delete from members where id=? and uid=?',(room,uid))
    if not console:return web.json_response(dict(error='Room left. Select Lobby or another buddy.'),status=409)
    room='lounge';to='plaza';cmd='Room left.'
   classic.notices[source,room]=(now+22,cmd if isinstance(cmd,list) else [cmd])
   op='sync'
  if op in ('send','nudge'):
   classic.notices.pop((source,room),None);classic.views.pop((source,room),None)
   if cmd and cmd[0]=='wink':op='wink';body={'heart':'<3','wave':'Wave!','star':'* Star *'}[cmd[1]]
   if cmd and cmd[0]=='stamp':
    d['file']=base64.b64encode(cmd[2]).decode();d['filename']=cmd[1]+('.png' if cmd[2].startswith(b'\x89PNG') else '.jpg');body=':'+cmd[1]+':'
   if body.startswith('//'):body=body[1:]
   color=d.get('color',me['color'])
   if type(color)!=int or not 0<=color<6:raise web.HTTPBadRequest()
   if op=='nudge':body='Nudge!';throttle(uid,'nudge',12)
   if body.lower() in ('/nudge','!nudge'):op='nudge';body='Nudge!';throttle(uid,'nudge',12)
   if d.get('file'):
    filename=text(d.get('filename',''),90)
    if not filename or not isinstance(d['file'],str):raise web.HTTPBadRequest()
    try:blob=base64.b64decode(d['file'],validate=True)
    except ValueError:raise web.HTTPBadRequest()
    if not 0<len(blob)<=8388608 or single('select coalesce(sum(length(content)),0) from blobs')[0]+len(blob)>1073741824:raise web.HTTPInsufficientStorage()
    fid=secrets.token_hex(16)
    db.execute('insert into blobs values(?,?,?)',(fid,room,blob))
    op='photo' if image_type(blob) else 'file'
   if not body and not fid:raise web.HTTPBadRequest()
   throttle(uid,'send',0.4)
   classic.emit(room,uid,body,op,color,fid,filename,source)
   classic.respond(room,uid,now)
   signal_alert()
   push_dispatch(room,uid)
   typing.pop((uid,room,source),None)
 people=[dict(p) for p in db.execute('select * from people order by rowid')]
 pals={b if a==uid else a for a,b in db.execute('select a,b from buddies where a=? or b=?',(uid,uid))}
 for p in people:p['buddy']=p['id'] in pals
 names={p['id']:p['name'] for p in people}
 for p in people:p['status']='offline' if now-p['seen']>30 else 'away' if p['away'] else 'online'
 msgs,changes,wall,history=classic.feed(uid,room,source,people,now)
 offer=classic.get(owner,'offer:'+room)
 paper=offer if wall=='follow' else wall[6:] if wall.startswith('image:') else ''
 if paper and not single('select id from blobs where room=? and id=?',room,paper):paper=''
 expires,notes=classic.notices.get((source,room),(0,[]))
 if expires<now:notes=[]
 if history and not notes:notes=['History • /older or /live']
 for i,line in enumerate(notes):
  msgs.append(dict(seq=-int(digest(line)[:7],16)-1,stamp=expires-22 if expires else now,author=uid,body=line,file='',filename='',kind='notice',color=2,style=''))
 for m in msgs:
  if m['file']:
   sig=single('select substr(content,1,12) from blobs where id=? and room=?',m['file'],room)
   codec=image_type(sig[0]) if sig else ''
   if codec:
    m['kind']='photo'
    m['mime']='image/'+('jpeg' if codec=='mjpeg' else codec)
 active=list(dict.fromkeys(names[k] for (k,r,device) in typing if r==room and device!=source and classic.get(k,'invisible')!='on'))
 latest={m['room'].replace(uid,'').strip(':') if m['room']!='lounge' else 'plaza':m['n'] for m in db.execute("select room,max(seq) n from messages where (room='lounge' or room like ? or room like ?) and author!=? group by room",(uid+':%','%:'+uid,uid))}
 # Global DM cues are visible only to the intended recipient.
 for group,n in db.execute('select room,max(seq) from messages join members on room=members.id where members.uid=? and author!=? group by room',(uid,uid)):latest[group]=n
 dmSeq=max((v for k,v in latest.items() if k!='plaza'),default=0)
 dmTyping=any(k!=uid and uid in r.split(':') and device!=source and classic.get(k,'invisible')!='on' for k,r,device in typing)
 if console:
  roster=[dict(id=p['id'],name=p['name'],status=p['status'] if p['buddy'] else 'add',group=p['group'],away=p['away']) for p in people if p['id']!=uid and (not p['folded'] or p['id']==to)]
  source=digest('origin:'+req.headers['Authorization'])
  if op=='sync' and not d.get('to') and 'cardPage' in d:
   await card_portraits(roster,people,d['cardPage'],d.get('known',[]))
  notes=[]
  for m in msgs:
   origin=single('select device from origin where seq=?',m['seq'])
   mine=m['author']==uid and origin is not None and origin[0]==source
   s=((names[m['author']] or 'You')+': ')+m['body']+(' ['+m['filename']+']' if m['file'] and m['kind']!='photo' else '')
   if m['kind']=='notice':s=m['body'];mine=True
   note=dict(filename=m['filename'][:30] if m['kind']=='photo' else '',own=m['author']==uid,kind=m['kind'],seq=m['seq'],mine=mine,text=console_text(s,d.get('emoji')),color=m['color'])
   if m['kind']=='photo' and m['file']:
    note['image']=m['file']
    if d.get('thumb')==m['file']:
     note['pixels']=base64.b64encode(await preview(m['file'],True)).decode()
   notes.append(note)
  pixels=''
  if paper and d.get('paper')!=paper and d.get('to') and d.get('paper') is not None:
   pixels=base64.b64encode(await preview(paper,'paper')).decode()
  return web.json_response(dict(left=to!=d.get("to") and bool(d.get("to")),paper=paper,pixels=pixels,offered=bool(offer),changes=changes,wall=wall,history=history,id=uid,owner=uid==owner,name=names[uid],friends=roster,messages=notes if d.get('to') else [],typing=bool(active),typists=active,ready=False,dmSeq=dmSeq,dmTyping=dmTyping))
 if d.get('ink') is True:
  people=[{k:p[k] for k in ('id','name','buddy','folded','status','away','color')} for p in people]
 pending=reviews(uid,owner,now)
 return web.json_response(dict(paper=paper,offered=bool(offer),changes=changes,wall=wall,history=history,id=uid,pending=pending,owner=uid==owner,people=people,messages=msgs,typing=active,latest=latest,dmSeq=dmSeq,dmTyping=dmTyping))
async def file(req):
 uid=auth(req)
 r=single('select room,content from blobs where id=?',req.match_info['fid'])
 if not r or (r[0]!='lounge' and uid not in r[0].split(':') and not classic.private(uid,r[0])):raise web.HTTPNotFound()
 if '/wii-photo/' in req.path:
  data=await preview(req.match_info['fid'],'wii')
  if not data:raise web.HTTPNotFound()
  return web.Response(body=data,content_type='application/octet-stream')
 if '/preview/' in req.path:
  data=await preview(req.match_info['fid'],False)
  if not data:raise web.HTTPNotFound()
  return web.Response(body=data,content_type='image/jpeg')
 return web.Response(body=r[1],content_type='application/octet-stream',headers={'Content-Disposition':'attachment'})
async def page(req):
 f=req.match_info['name'] or 'index.html'
 if f in ('paper','paper.html'):return web.FileResponse(root/'paper.html')
 if f in ('paper.js','paper.css'):return web.FileResponse(root/f)
 if f=='home-eye.png':return web.FileResponse(root/'native/pigeon.png')
 if f in ('received.wav','typing.wav','dm-typing.wav','dm-received.wav','Pigeon-Credits.txt'):return web.FileResponse(root/'android/assets'/f)
 if f not in ['home.html','home.js','home.css','index.html','app.js','style.css','manifest.webmanifest','icon.png','small.png','sw.js']:raise web.HTTPNotFound()
 return web.FileResponse(root/f)
@web.middleware
async def secure(req,handler):
 res=await handler(req)
 res.headers.update({'Cache-Control':'no-store','X-Content-Type-Options':'nosniff','Referrer-Policy':'no-referrer','Content-Security-Policy':"default-src 'self'; img-src 'self' data: blob:; style-src 'self' 'unsafe-inline'; object-src 'none'; base-uri 'none'; frame-ancestors 'none'; form-action 'none'"})
 return res
app=web.Application(client_max_size=12*1024**2,middlewares=[secure])
def push_dispatch(room,uid): pass
for prefix in ('','/pidge'):
 app.router.add_post(prefix+'/api',api);app.router.add_post(prefix+'/console',api)
 app.router.add_get(prefix+'/alerts',alerts)
 app.router.add_get(prefix+'/file/{fid}',file)
 app.router.add_get(prefix+'/preview/{fid}',file)
 app.router.add_get(prefix+'/wii-photo/{fid}',file)
 app.router.add_get(prefix+'/{name:[^/]*}',page)
if __name__=='__main__':
 print('Open http://127.0.0.1:31841/pidge/ on this host. See README.md for first.txt.')
 web.run_app(app,host='127.0.0.1',port=31841,access_log=None)



