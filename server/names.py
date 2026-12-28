"""Display-name gateway. Existing private chat, room and IR stay on their original services."""
from collections import deque
import secrets
import asyncio, hashlib, os, re, sqlite3, unicodedata
from aiohttp import web, ClientSession, ClientTimeout, ClientError

def clean(value):
    value=' '.join(''.join(c for c in value if c not in '[]' and not unicodedata.category(c).startswith('C')).split())[:16].strip()
    return '' if re.search(r'(?:\d[\s-]*){12}',value) else value

def alias(uid):
    # Opaque names for players who have not picked a nickname.
    h=hashlib.sha256(('pet-name/'+uid).encode()).digest()
    return ('Sunny','Cozy','Lucky','Happy','Tiny','Merry','Mint','Peach','Soft','Blue','Pink','Honey','Star','Lemon','Berry','Sweet')[h[0]%16]+' '+''.join(('mo','mi','ki','ta','pi','na','chi','po','ku','lo','ru','fu','me','ya','ko','su')[n%16] for n in h[1:4]).capitalize()

def create(path,private='http://127.0.0.1:31835/v1',room='http://127.0.0.1:31837/',guest_keys=None,resolve=None):
    db=sqlite3.connect(path)
    db.execute('CREATE TABLE IF NOT EXISTS names(uid TEXT PRIMARY KEY, label TEXT NOT NULL)')
    typing_until={}
    # Ephemeral, authenticated event stream. Never buffer message bodies.
    events=deque(maxlen=1024)
    wake=asyncio.Condition()
    cursor=secrets.token_hex(12)
    events.append((cursor,0,None,None,None))
    async def watch(uid,after,plaza):
        def collect():
            found=False
            for mark,stamp,recipient,author,kind in events:
                if found and stamp>asyncio.get_running_loop().time()-120 and author!=uid and (
                        recipient==uid or (plaza and recipient=='plaza')):
                    yield dict(kind=kind,room='plaza' if recipient=='plaza' else author,name=lookup(author))
                if mark==after:found=True
        async with wake:
            if after and after==cursor:
                try:await asyncio.wait_for(wake.wait_for(lambda: cursor!=after),20)
                except asyncio.TimeoutError:pass
            return web.json_response(dict(cursor=cursor,events=list(collect())),headers={'Cache-Control':'no-store'})
    def lookup(uid):
        row=db.execute('SELECT label FROM names WHERE uid=?',(uid,)).fetchone()
        return row[0] if row else alias(uid)
    app=web.Application(client_max_size=4096)
    async def session(app):
        async with ClientSession(timeout=ClientTimeout(total=9)) as http:
            app['http']=http
            try: yield
            finally: db.close()
    app.cleanup_ctx.append(session)
    async def publish(uid,target,kind):
        nonlocal cursor
        async with wake:
            cursor=secrets.token_hex(12)
            events.append((cursor,asyncio.get_running_loop().time(),target,uid,kind))
            wake.notify_all()
    async def guest_post(token,label,text,color):
        try:
            async with app['http'].post(room,json=dict(op='send',to='plaza',text=f'[{label}][{color}] '+text),headers={'Authorization':token},allow_redirects=False) as r:
                if r.status!=200:return r.status
                result=await r.json()
        except (ClientError,asyncio.TimeoutError):return 503
        if 'error' in result:return 429
        uid=result['id']
        if label!=lookup(uid):
            with db:db.execute('INSERT OR REPLACE INTO names VALUES(?,?)',(uid,label))
        await publish(uid,'plaza','send')
        return 200
    if guest_keys:
        import guest
        guest.install(app,guest_post,*guest_keys)
    async def handle(req):
        token=req.headers.get('Authorization','')
        if not re.fullmatch('Bearer [a-f0-9]{64}',token):raise web.HTTPUnauthorized()
        if req.content_type!='application/json':raise web.HTTPUnsupportedMediaType()
        try: data=await req.json()
        except (ValueError,UnicodeError):raise web.HTTPBadRequest()
        if not isinstance(data,dict) or not all(isinstance(data.get(k,''),str) for k in ('to','text','op','name')):raise web.HTTPBadRequest()
        if data.get('op')=='watch':
            # Authenticate through the account service, including its collision and rate checks.
            after=data.get('cursor','')
            if not isinstance(after,str) or len(after)>32:raise web.HTTPBadRequest()
            try:
                async with app['http'].post(private,json={'op':'sync'},headers={'Authorization':token},allow_redirects=False) as r:
                    if r.status!=200:return web.Response(status=r.status)
                    account=await r.json()
            except (ClientError,asyncio.TimeoutError):raise web.HTTPServiceUnavailable()
            return await watch(account['id'],after,data.get('plaza') is True)
        composing=data.pop('typing',False) is True
        color=data.pop('color',None)
        if color is not None and (type(color)!=int or not 0<=color<6):raise web.HTTPBadRequest()
        public=data.get('to')=='plaza'
        uid='%012d'%(int(hashlib.sha256(token[7:].encode()).hexdigest()[:14],16)%10**12)
        original=uid
        if resolve:uid=resolve(token[7:])
        label=clean(data.pop('name','')) or alias(uid)
        if uid!=original:label=lookup(uid)
        if data.get('op')=='send':
            body=data.get('text','').strip()
            if not body: return web.json_response({'error':'Write a message first.'})
            data['text']='['+label+']'+(f'[{color}]' if color is not None else '')+' '+body
        try:
            async with app['http'].post(room if public else private,json=data,headers={'Authorization':token},allow_redirects=False) as r:
                if r.status!=200:return web.Response(status=r.status)
                result=await r.json()
        except (ClientError,asyncio.TimeoutError):raise web.HTTPServiceUnavailable()
        if 'error' in result:return web.json_response(result)
        if result.get('id')!=uid:raise web.HTTPBadGateway()
        if label!=lookup(uid):
            with db: db.execute('INSERT OR REPLACE INTO names VALUES(?,?)',(uid,label))
        target=data.get('to','')
        now=asyncio.get_running_loop().time()
        kind=data.get('op')
        if kind in ('send','add','invite') and target:
            await publish(uid,target,kind)
        for key,expiry in list(typing_until.items()):
            if expiry<=now: del typing_until[key]
        if public or any(f['id']==target and f['status'] in ('friends','online','invite','invited') for f in result['friends']):
            key=(uid,target)
            if composing and data.get('op')=='sync':
                typing_until[key]=now+5
            elif data.get('op') in ('send','sync'):
                typing_until.pop(key,None)
            result['typing']=(any(who!=uid and dest=='plaza' for who,dest in typing_until)
                              if public else (target,uid) in typing_until)
        result['name']=label
        result['linked']=uid!=original
        for friend in result['friends']:
            fid=friend['id']
            friend['name']='Tama Plaza' if fid=='plaza' else lookup(fid)
        for msg in result['messages']:
            text=msg['text']
            if public:
                tag,_,text=text.partition('  ')
                tint=re.match(r'^\[([^\]]{1,16})\]\[([0-5])\] ',text)
                if tint:
                    msg['color']=int(tint[2])
                    text='['+tint[1]+'] '+text[tint.end():]
                match=re.match(r'^\[([^\]]{1,16})\] (.*)$',text,re.S)
                who=(clean(match[1]) if match else '') or alias(tag)
                text=(match[2] if match else text)
                if not msg['mine']:text=who+': '+text
            else:
                tint=re.match(r'^\[[^\]]{1,16}\]\[([0-5])\] ',text)
                if tint:
                    msg['color']=int(tint[1])
                    text=text[tint.end():]
                else:text=re.sub(r'^\[[^\]]{1,16}\] ','',text,count=1)
            msg['text']=text
        return web.json_response(result,headers={'Cache-Control':'no-store'})
    for route in ('/','/names','/names/'):app.router.add_post(route,handle)
    return app

if __name__=='__main__':
    os.umask(0o077)
    keys=None
    if os.path.isfile('guest.keys'):
        import sys
        sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
        with open('guest.keys') as f:keys=f.read().split()
        if len(keys)!=2 or not all(re.fullmatch('[a-f0-9]{64}',k) for k in keys):keys=None
    web.run_app(create('names.sqlite',guest_keys=keys),host='127.0.0.1',port=31838,access_log=None)
