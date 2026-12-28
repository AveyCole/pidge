"""Run only with an isolated database. No connection to the deployed server."""
import asyncio, os, secrets, tempfile
from pathlib import Path
from aiohttp.test_utils import TestClient, TestServer

async def test():
    with tempfile.TemporaryDirectory() as tmp:
        previous=os.getcwd()
        os.chdir(tmp)
        import server
        async with TestClient(TestServer(server.app)) as client:
            async def call(op, key='', expected=200, **fields):
                res=await client.post('/pidge/api',json=dict(op=op,**fields),
                                      headers={'Authorization':'Bearer '+key} if key else {})
                assert res.status==expected,(op,res.status,expected)
                if expected==200:return await res.json()
            owner=(await call('join',invite=Path('first.txt').read_text().strip(),name='Host'))['key']
            a,b,c,d,e,f=[secrets.token_hex(32) for _ in range(6)]
            async def ask(k,existing=False):
                return (await call('request',name='Friend',secret=k,existing=existing))['code']
            first,second=await ask(a),await ask(b)
            assert await ask(a)==first
            await call('approve',owner,code=first)
            assert (await call('poll',secret=b))['code']==second
            third=await ask(c,True)
            fourth=await ask(d)
            reviews=(await call('sync',owner))['pending']
            assert [r['code'] for r in reviews]==[fourth,third,second] and all(r['retry'] for r in reviews)
            await call('approve',owner,code=third)
            for stale in (a,b,d):await call('poll',secret=stale,expected=410)
            await call('sync',a,401)
            assert (await call('poll',secret=c))['approved']
            another=await ask(e,True)
            await call('approve',owner,code=another,expected=403)
            assert not (await call('sync',owner))['pending']
            who=(await call('sync',c))['id']
            await call('approve',c,code=another)
            assert (await call('sync',e))['id']==who
            await call('request',secret=f,name='Friend',expected=409)
            assert server.single('select count(*) from people')[0]==2
        server.db.close()
        os.chdir(previous)
    print('PASS duplicate account, duplicate link, explicit recovery, stale login rejection, active account isolation')

if __name__=='__main__':asyncio.run(test())
