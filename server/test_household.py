"""Run against an isolated gateway with the internal ports free."""
import asyncio, secrets, tempfile
from pathlib import Path
from aiohttp.test_utils import TestClient, TestServer
from run import gateway, friends, Invites


async def main():
    devices = ['Desk', 'Droid', 'Wii', '3DS', 'Mac']
    tokens = [secrets.token_hex(32) for _ in devices]
    codes = list(map(friends.code, tokens))
    def auth(i):
        return {'Authorization':'Bearer ' + tokens[i]}
    async def api(i, op='sync', to='plaza', text=''):
        r = await client.post('/names/', json=dict(op=op, to=to, text=text,
                              name=devices[i]), headers=auth(i))
        assert r.status == 200, r.status
        obj = await r.json()
        assert 'error' not in obj, obj
        return obj
    with tempfile.TemporaryDirectory() as work:
        path = Path(work)
        f = path / 'codes'
        async with TestClient(TestServer(gateway(path, Invites(f)))) as client:
            assert (await client.get('/')).status == 200
            assert (await client.post('/names/', headers=auth(0))).status == 403
            f.write_text(' '.join(codes))
            for i in range(len(devices)):
                assert (await api(i,'send',text='hello'))['id'] == codes[i]
            for i in range(len(devices)):
                m = (await api(i))['messages']
                assert len(m) == len(devices) and sum(x['mine'] for x in m)==1
            await api(1,'add',codes[2])
            await api(2,'accept',codes[1])
            await api(1,'send',codes[2],'private')
            assert (await api(2,'sync',codes[1]))['messages'][0]['text']=='private'
            await api(1,'invite',codes[2])
            await api(2,'join',codes[1])
            a,b = [await client.ws_connect('/ir',headers=auth(i)) for i in (1,2)]
            assert await a.receive_str() == await b.receive_str() == 'ready'
            for src,dst in ((a,b),(b,a)):
                await src.send_bytes(bytes(range(64)))
                assert await dst.receive_bytes() == bytes(range(64))
            await a.close()
            await b.close()
            f.write_text(' '.join(codes[1:]))
            assert (await client.get('/ir',headers=auth(0))).status == 403
            assert (await client.post('/names/',headers=auth(0))).status == 403
            await api(2)
            f.write_text(codes[2]+' invalid')
            assert (await client.post('/names/',headers=auth(2))).status == 403
    print('PASS 5 identities, shared Plaza, DM, bidirectional IR relay, live invites and fail closed')


if __name__=='__main__':
    asyncio.run(main())
