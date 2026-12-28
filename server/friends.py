"""Private-beta friend service. The TLS reverse proxy must target loopback only."""
import asyncio,hashlib,hmac,re,secrets,sqlite3,time,os
from aiohttp import web,WSMsgType
from collections import defaultdict
def code(secret):
    return '%012d'%(int(hashlib.sha256(secret.encode()).hexdigest()[:14],16)%10**12)
def create(path,resolve=None):
    db=sqlite3.connect(path)
    db.executescript("""
    PRAGMA journal_mode=WAL;
    CREATE TABLE IF NOT EXISTS users(id TEXT PRIMARY KEY, proof TEXT, seen INT);
    CREATE TABLE IF NOT EXISTS links(a TEXT,b TEXT,initiator TEXT,active INT,PRIMARY KEY(a,b));
    CREATE TABLE IF NOT EXISTS chat(seq INTEGER PRIMARY KEY,a TEXT,b TEXT,author TEXT,body TEXT,ts INT);
    CREATE INDEX IF NOT EXISTS thread ON chat(a,b,seq);
    """)
    app=web.Application(client_max_size=4096)
    rates={};waiting={};sockets={};tickets={};started={}
    def limit(k,n):
        bucket=int(time.time()/60)
        if len(rates)>10000:rates.clear()
        t,c=rates.get(k,(bucket,0))
        rates[k]=(bucket,(c if t==bucket else 0)+1)
        if rates[k][1]>n:raise web.HTTPTooManyRequests()
    def auth(r):
        token=r.headers.get('Authorization','')
        if not re.fullmatch('Bearer [0-9a-f]{64}',token):raise web.HTTPUnauthorized()
        token=token[7:];uid=code(token)
        if resolve:
            uid=resolve(token)
            limit('all',6000);limit(code(token),100)
            now=int(time.time())
            with db: db.execute('UPDATE users SET seen=? WHERE id=? AND seen<?',(now,uid,now-10))
            return uid
        proof=hashlib.sha256(('account/'+token).encode()).hexdigest()
        limit('all',6000);limit(uid,100)
        now=int(time.time())
        row=db.execute('SELECT proof,seen FROM users WHERE id=?',(uid,)).fetchone()
        if not row:
            limit('register',30)
            db.execute('INSERT INTO users VALUES(?,?,?)',(uid,proof,now));db.commit()
        elif not hmac.compare_digest(proof,row[0]):raise web.HTTPConflict()
        elif now-row[1]>10:
            db.execute('UPDATE users SET seen=? WHERE id=?',(now,uid));db.commit()
        return uid
    def friend(pair):
        return db.execute('SELECT initiator,active FROM links WHERE a=? AND b=?',pair).fetchone()
    def clear(pair):
        waiting.pop(pair,None)
        started.pop(pair,None)
        for key in list(tickets):
            if tickets[key][0]==pair:del tickets[key]
        for ws in sockets.pop(pair,{}).values():asyncio.create_task(ws.close())
    def clean():
        for p,(_,until) in list(waiting.items()):
            if until<time.time():clear(p)
        for key,(p,until) in list(tickets.items()):
            if until<time.time():clear(p)
    async def api(r):
        me=auth(r);clean()
        try:d=await r.json()
        except (ValueError,UnicodeError):raise web.HTTPBadRequest()
        if not isinstance(d,dict):raise web.HTTPBadRequest()
        target=d.get('to','');op=d.get('op','sync');body=d.get('text','')
        if not all(isinstance(v,str) for v in (target,op,body)):raise web.HTTPBadRequest()
        if target and (not re.fullmatch('[0-9]{12}',target) or me==target):return web.json_response({'error':'Check the friend code.'})
        pair=tuple(sorted((me,target)));row=friend(pair);now=int(time.time())
        def err(msg):return web.json_response({'error':msg})
        if op!='sync' and not target:return err('Choose a friend.')
        if op=='add':
            limit('add'+me,15)
            if not db.execute('SELECT 1 FROM users WHERE id=?',(target,)).fetchone():return err('Friend has not connected to this server yet.')
            if row:return err('Already in your list.')
            db.execute('INSERT INTO links VALUES(?,?,?,0)',(*pair,me))
        elif op=='accept':
            if not row or row[0]==me:return err('No incoming request.')
            db.execute('UPDATE links SET active=1 WHERE a=? AND b=?',pair)
        elif op=='remove':
            clear(pair)
            db.execute('DELETE FROM links WHERE a=? AND b=?',pair)
            db.execute('DELETE FROM chat WHERE a=? AND b=?',pair)
        elif op!='sync':
            if not row or not row[1]:return err('Both players must accept first.')
            if op=='send':
                limit('chat'+me,35)
                body=' '.join(body.split())
                if not 1<=len(body)<=240:return err('Send 1 to 240 characters.')
                db.execute('INSERT INTO chat(a,b,author,body,ts) VALUES(?,?,?,?,?)',(*pair,me,body,now))
                db.execute('DELETE FROM chat WHERE a=? AND b=? AND seq NOT IN (SELECT seq FROM chat WHERE a=? AND b=? ORDER BY seq DESC LIMIT 60)',pair+pair)
            elif op=='invite':
                if pair in waiting or pair in sockets:return err('There is already a link request.')
                waiting[pair]=(me,now+60)
            elif op=='join':
                if waiting.get(pair,(None,))[0]!=target:return err('Invitation expired.')
                del waiting[pair]
                for uid in pair:tickets[uid]=(pair,now+30)
            elif op=='cancel':clear(pair)
            else:raise web.HTTPBadRequest()
        db.commit()
        friends=[]
        for a,b,owner,active in db.execute('SELECT * FROM links WHERE a=? OR b=?',(me,me)):
            u=a if b==me else b
            status='friends' if active else ('sent' if owner==me else 'request')
            if active:
                seen=db.execute('SELECT seen FROM users WHERE id=?',(u,)).fetchone()[0]
                if now-seen<30:status='online'
                if (a,b) in waiting:status='invited' if waiting[(a,b)][0]==me else 'invite'
            friends.append(dict(id=u,status=status))
        msgs=[dict(mine=user==me,text=text) for user,text in db.execute('SELECT author,body FROM chat WHERE a=? AND b=? ORDER BY seq',pair)]
        return web.json_response(dict(id=me,friends=friends,messages=msgs,ready=me in tickets and tickets[me][0]==pair))
    async def relay(r):
        me=auth(r);clean()
        if me not in tickets:raise web.HTTPForbidden()
        pair,_=tickets.pop(me)
        ws=web.WebSocketResponse(max_msg_size=128,heartbeat=20,compress=False)
        await ws.prepare(r)
        peers=sockets.setdefault(pair,{});peers[me]=ws
        try:
            for _ in range(300):
                if len(peers)==2:break
                if ws.closed:return ws
                await asyncio.sleep(.1)
            else:return ws
            other=peers[next(x for x in pair if x!=me)]
            await ws.send_str('ready')
            started.setdefault(pair,set()).add(me)
            while pair in started and len(started[pair])<2:
                if ws.closed or other.closed:return ws
                await asyncio.sleep(.005)
            async for msg in ws:
                if msg.type!=WSMsgType.BINARY or not 0<len(msg.data)<=64:break
                limit('ir'+me,12000)
                await other.send_bytes(msg.data)
        finally:
            if sockets.get(pair) is peers:clear(pair)
            await ws.close()
        return ws
    async def health(r):return web.json_response({'name':'TamaLink','protocol':1})
    app.router.add_get('/',health);app.router.add_post('/v1',api);app.router.add_get('/ir',relay)
    async def shutdown(app):
        for pair in list(sockets):clear(pair)
        db.close()
    app.on_shutdown.append(shutdown)
    return app
if __name__=='__main__':
    web.run_app(create('friends.sqlite'),host='127.0.0.1',port=31835,access_log=None)
