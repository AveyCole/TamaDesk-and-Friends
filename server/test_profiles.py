import asyncio, base64, tempfile, secrets, struct
from pathlib import Path
from aiohttp.test_utils import TestClient, TestServer
from run import gateway
from friends import code
from profiles import validate


async def test(directory):
    keys = [secrets.token_hex(32) for _ in range(6)]
    codes = list(map(code, keys))
    allow = set(codes)

    async def send(i, path='/profile', **body):
        res = await c.post(path, headers={'Authorization':'Bearer '+keys[i]},json=body)
        assert res.status == 200, res.status
        return await res.json()

    async def chat(i, to='', op='sync', text=''):
        return await send(i,'/names/',name='Pet'+str(i),op=op,to=to,text=text)

    async with TestClient(TestServer(gateway(directory, allow))) as c:
        await chat(5)
        await chat(0,codes[5],'add')
        await chat(5,codes[0],'accept')
        for i in range(1,5):
            pin=(await send(0,action='offer'))['pin']
            assert (await send(i,action='join',pin=pin))['profile']==codes[0]
            assert 'error' in await send(5,action='join',pin=pin)
            r=await chat(i)
            assert r['name']=='Pet0' and r['linked'] and r['id']==codes[0]
            assert r['friends'][0]['id']==codes[5]
        await chat(2,codes[5],'send','hello')
        assert (await chat(4,codes[5]))['messages'][0]['mine']
        await chat(3,'plaza','send','test')
        assert (await chat(1,'plaza'))['messages'][0]['mine']
        assert 'error' in await send(2,action='offer')
        for slot, data in [(9,b'3VS1'+bytes(3084)),(10,struct.pack('<I',0x50430000)+bytes(1194)),
                           (0,struct.pack('<III',0x54313853,1,2776)+bytes(168864))]:
            assert validate(slot,data)
            req=dict(slot=slot,rev=0,profile=codes[0])
            results=await asyncio.gather(*(send(i,action='push',data=base64.b64encode(data).decode(),**req) for i in (1,2)))
            assert sum('error' in x for x in results)==1
            req['rev']=1
            assert 'error' in await send(5,action='pull',**req)
            assert 'error' in await send(3,action='push',data='AAAA',**req)
            for i in range(5):
                assert base64.b64decode((await send(i,action='pull',**req))['data'])==data
            assert (await send(0,action='push',data=base64.b64encode(data).decode(),**req))['rev']==2
            req['rev']=2
            assert (await send(1,action='previous',**req))['rev']==1
        assert (await send(3,action='unlink'))['profile']==codes[3]
        assert (await send(3,action='inspect',slot=9))['rev']==0
        pin=(await send(0,action='offer'))['pin']
    async with TestClient(TestServer(gateway(directory, allow))) as c:
        assert 'error' in await send(3,action='join',pin=pin)
        assert (await send(2,action='inspect',slot=9))['rev']==2
        await send(0,action='unlink')
        assert (await send(2,action='inspect',slot=9))['rev']==0
        assert (await send(0,action='inspect',slot=9))['rev']==2
    print('PASS link, contacts, name, DM, Plaza, concurrent uploads, old version, isolation, restarts, revoke')

if __name__=='__main__':
    with tempfile.TemporaryDirectory() as directory:
        asyncio.run(test(Path(directory)))
