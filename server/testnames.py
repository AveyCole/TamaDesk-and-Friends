import secrets,asyncio
from aiohttp.test_utils import TestClient,TestServer
import names,friends,plaza
async def main():
 async with TestServer(friends.create(':memory:')) as p,TestServer(plaza.create(str(p.make_url('/v1')))) as z,TestClient(TestServer(names.create(':memory:',str(p.make_url('/v1')),str(z.make_url('/'))))) as c:
  a,b=secrets.token_hex(32),secrets.token_hex(32)
  async def op(k,s,op='sync',to='',text='',typing=False):
   r=await c.post('/names/',json=dict(name=s,op=op,to=to,text=text,typing=typing,color=0 if to=='plaza' else 5),headers=dict(Authorization='Bearer '+k))
   assert r.status==200,r.status
   j=await r.json();assert not j.get('error');return j
  x=(await op(a,'Clover'))['id'];y=(await op(b,'Pip (Home)'))['id']
  assert (await op(a,'Clover','add',y))['friends'][0]['name']=='Pip (Home)'
  assert (await op(b,'Pip (Home)','accept',x))['friends'][0]['name']=='Clover'
  assert not (await op(a,'Mocha','sync',y,typing=True))['typing']
  assert (await op(b,'Pip','sync',x))['typing']
  assert not (await op(b,'Pip','sync','plaza'))['typing']
  async def watch(k,mark='',plaza=False):
   r=await c.post('/names/',json=dict(op='watch',cursor=mark,plaza=plaza),headers=dict(Authorization='Bearer '+k))
   assert r.status==200
   return await r.json()
  mark=(await watch(b))['cursor']
  waiting=asyncio.create_task(watch(b,mark))
  await asyncio.sleep(.03)
  await op(a,'Mocha','send',y,'hey')
  pushed=await asyncio.wait_for(waiting,2)
  assert pushed['events']==[dict(kind='send',room=x,name='Mocha')],pushed
  assert not (await watch(a,mark))['events']
  assert not (await watch(secrets.token_hex(32),mark,True))['events']
  mark=pushed['cursor']
  j=await op(b,'Pip','sync',x);assert j['friends'][0]['name']=='Mocha' and j['messages'][0]['text']=='hey' and j['messages'][0]['color']==5
  assert not j['typing']
  await op(b,'Pip','sync','plaza',typing=True)
  assert (await op(a,'Mocha','sync','plaza'))['typing']
  await op(b,'Pip','send','plaza','omg')
  j=await op(a,'Mocha','sync','plaza');assert j['messages']==[{'mine':False,'text':'Pip: omg','color':0}],j
  assert not j['typing']
  assert not (await watch(a,mark))['events']
  assert (await watch(a,mark,True))['events']==[dict(kind='send',room='plaza',name='Pip')]
  assert not (await watch(b,mark,True))['events']
  assert not (await watch(a,'expired',True))['events']
  assert (await op(b,'Pip','sync','plaza'))['messages']==[dict(mine=True,text='omg',color=0)]
  assert (await op(a,'Mocha','sync',y))['messages'][0]['color']==5
  print('PASS: private push isolation, self suppression, Plaza opt-in, no history,  typing, request, accept, change name, private and public chat')
asyncio.run(main())

