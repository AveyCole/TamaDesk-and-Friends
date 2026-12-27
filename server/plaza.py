"""Tama Plaza. Loopback only. The public endpoint is /plaza/ via Funnel."""
from aiohttp import web,ClientSession,ClientTimeout,ClientError
from collections import deque,defaultdict
import asyncio,hashlib,time,re,unicodedata
def create(auth='http://127.0.0.1:31835/v1'):
 app=web.Application(client_max_size=4096)
 posts=deque(maxlen=60)
 clocks=defaultdict(deque)
 def allowed(key,cap,now):
  q=clocks[key]
  while q and q[0]<=now-60:q.popleft()
  if len(q)>=cap:return False
  q.append(now);return True
 async def expire(app):
  while True:
   await asyncio.sleep(15)
   now=time.monotonic()
   while posts and posts[0][0]<=now-86400:posts.popleft()
   for k in list(clocks):
    if not clocks[k] or clocks[k][-1]<now-60:del clocks[k]
 async def session(app):
  async with ClientSession(timeout=ClientTimeout(total=5)) as c:
   app['http']=c;task=asyncio.create_task(expire(app))
   try:yield
   finally:task.cancel();await asyncio.gather(task,return_exceptions=True)
 app.cleanup_ctx.append(session)
 async def room(req):
  token=req.headers.get('Authorization','')
  if not re.fullmatch('Bearer [a-f0-9]{64}',token):raise web.HTTPUnauthorized()
  if req.content_type!='application/json':raise web.HTTPUnsupportedMediaType()
  try:data=await req.json()
  except (ValueError,UnicodeError):raise web.HTTPBadRequest()
  if not isinstance(data,dict) or data.get('to')!='plaza' or data.get('op') not in ('sync','send'):raise web.HTTPBadRequest()
  now=time.monotonic()
  if not allowed('all',2400,now):raise web.HTTPTooManyRequests()
  try:
   async with app['http'].post(auth,headers={'Authorization':token},json={'op':'sync'},allow_redirects=False) as r:
    if r.status!=200:raise web.HTTPUnauthorized()
    uid=(await r.json())['id']
  except (asyncio.TimeoutError,ClientError):raise web.HTTPServiceUnavailable()
  tag=hashlib.sha256(('plaza/'+token).encode()).hexdigest()[:8].upper()
  now=time.monotonic()
  while posts and posts[0][0]<=now-86400:posts.popleft()
  if data['op']=='send':
   body=data.get('text')
   if not isinstance(body,str):raise web.HTTPBadRequest()
   body=' '.join(''.join(c for c in body if unicodedata.category(c) not in ('Cf','Cs','Cc')).split())
   if not 1<=len(body)<=240:return web.json_response({'error':'Use 1 to 240 characters.'})
   if not allowed(tag,12,now):return web.json_response({'error':'Please wait before posting again.'})
   posts.append((now,tag,body))
  return web.json_response(dict(id=uid,ready=False,friends=[dict(id='plaza',status='public')],
   messages=[dict(mine=t==tag,text='#'+t+'  '+s) for _,t,s in posts]),headers={'Cache-Control':'no-store'})
 for path in ['/','/plaza','/plaza/']:app.router.add_post(path,room)
 return app
if __name__=='__main__':web.run_app(create(),host='127.0.0.1',port=31837,access_log=None)