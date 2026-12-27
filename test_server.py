import asyncio, os, tempfile, secrets
from pathlib import Path
from aiohttp.test_utils import TestClient, TestServer

async def run():
    with tempfile.TemporaryDirectory() as tmp:
        old = os.getcwd()
        os.chdir(tmp)
        import server
        try:
            async with TestClient(TestServer(server.app)) as client:
                async def post(key, op, console=False, **data):
                    r = await client.post('/pidge/'+('console' if console else 'api'), json=dict(op=op, **data), headers={'Authorization':'Bearer '+key})
                    assert r.status == 200, (op, r.status)
                    return await r.json()
                for name in ('','app.js','style.css','icon.png'):
                    assert (await client.get('/pidge/'+name)).status == 200
                assert (await client.get('/pidge/first.txt')).status == 404
                assert (await client.post('/pidge/api',json={'op':'sync'})).status == 401
                key = (await post('', 'join', invite=Path('first.txt').read_text(), name='Robin'))['key']
                two = secrets.token_hex(32)
                req = await post(two,'rename',True,name='Piper')
                assert req['signup']
                await post(key,'approve',code=req['code'])
                state = await post(two,'sync',True,to='plaza')
                assert state['name']=='Piper'
                await post(key,'send',to='plaza',text='Hello')
                assert 'Hello' in (await post(two,'sync',True,to='plaza'))['messages'][-1]['text']
                await post(key,'send',to=state['id'],text='Private')
                assert all('Private' not in m['text'] for m in (await post(two,'sync',True,to='plaza'))['messages'])
                assert 'Private' in (await post(two,'sync',True,to=state['friends'][0]['id']))['messages'][-1]['text']
                icons=''.join(server.SMILE_NAMES)
                assert len(icons)==80
                await post(two,'send',True,to='plaza',text=icons,emoji=1)
                assert (await post(key,'sync',to='plaza',ink=True))['messages'][-1]['body']==icons
                assert (await post(two,'sync',True,to='plaza',emoji=1))['messages'][-1]['text'].endswith(icons)
                assert '[Grin]' in (await post(two,'sync',True,to='plaza'))['messages'][-1]['text']
                print('PASS server setup, static files, authorization, approval, Lobby and direct messages')
        finally:
            server.db.close()
            os.chdir(old)

if __name__ == '__main__':
    asyncio.run(run())
