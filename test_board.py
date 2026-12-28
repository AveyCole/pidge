import os,sys,tempfile,asyncio,secrets
from aiohttp.test_utils import TestClient,TestServer
sys.path.insert(0,os.getcwd())
async def run():
 with tempfile.TemporaryDirectory() as tmp:
  old=os.getcwd();os.chdir(tmp)
  import server as s
  try:
   async with TestClient(TestServer(s.app)) as c:
    async def post(key,op='send',to='plaza',text='',status=200,**kw):
     s.limits.clear()
     r=await c.post('/pidge/api',json=dict(op=op,to=to,text=text,**kw),headers={'Authorization':'Bearer '+key})
     assert r.status==status,(r.status,await r.text())
     if status==200:return await r.json()
    a=(await post('',op='join',name='Ari',invite=open('first.txt').read()))['key']
    b,x=[secrets.token_hex(32) for i in range(2)]
    uid=(await post(a,op='sync'))['id']
    bob=s.makeuser('Bob');s.token(bob,b);s.token(s.makeuser('Eve'),x);s.connect(uid,bob);s.db.commit()
    for i in range(2):
     j=await post(a,text='/board');rooms=[p['id'] for p in j['people'] if p['status']=='room'];assert len(rooms)==1;g=rooms[0]
    await post(x,to=g,text='/pins',status=400)
    await post(a,to=g,text='/invitebuddy Bob')
    await post(a,to=g,text='/pin Groceries')
    await post(b,to=g,text='/done 1')
    j=await post(a,to=g,text='/pins')
    assert '[x]1 Groceries' in [m['body'] for m in j['messages']],str(j['messages'])[:500]
    await post(b,to=g,text='/unpin 1')
    await post(b,to=g,text='/reopen 1')
    assert '[ ]1 Groceries' in [m['body'] for m in (await post(a,to=g,text='/pins'))['messages']]
    assert 'Groceries' not in str((await post(x,op='sync'))['messages'])
    await post(a,to=g,text='/unpin 1')
    assert not s.single('select 1 from boardnotes')
    print("PASS private board access, idempotent setup, invites, completion, reopen, unpin permissions")
  finally:s.db.close();os.chdir(old)
asyncio.run(run())