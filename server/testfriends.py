from friends import create,code
from aiohttp.test_utils import TestServer,TestClient
import asyncio,os,secrets,tempfile
async def main():
 with tempfile.TemporaryDirectory() as d:
  db=os.path.join(d,'a.db')
  keys=[secrets.token_hex(32) for _ in range(3)]
  ids=list(map(code,keys))
  def auth(i):return {'Authorization':'Bearer '+keys[i]}
  async def api(i,j=None,op='sync',text=''):
   async with c.post('/v1',json=dict(op=op,to=ids[j] if j!=None else '',text=text),headers=auth(i)) as r:
    assert r.status==200,r.status
    return await r.json()
  async with TestClient(TestServer(create(db))) as c:
   for i in range(3):assert (await api(i))['id']==ids[i]
   assert (await c.post('/v1')).status==401
   await api(0,1,'add')
   assert 'error' in await api(0,1,'accept')
   assert 'error' in await api(1,0,'send','before')
   await api(1,0,'accept')
   await api(0,1,'send','Hello')
   assert (await api(2,1))['messages']==[]
  async with TestClient(TestServer(create(db))) as c:
   assert (await api(1,0))['messages'][0]['text']=='Hello'
   await api(0,1,'invite');assert (await api(1,0,'join'))['ready']
   a,b=[await c.ws_connect('/ir',headers=auth(i)) for i in (0,1)]
   assert await a.receive_str()=='ready' and await b.receive_str()=='ready'
   for src,dst in ((a,b),(b,a)):
    await src.send_bytes(bytes(range(64)));assert await dst.receive_bytes()==bytes(range(64))
   await a.close();await b.close()
   await api(0,1,'remove')
   assert 'error' in await api(1,0,'send','after')
   print('PASS identity, approval, isolation, persistence, IR both ways and removal')
asyncio.run(main())
