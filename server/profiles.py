"""Opt-in device links and manually versioned save slots. No stored bearer secrets."""
import base64
import hashlib
import hmac
import re
import secrets
import sqlite3
import struct
import time
from aiohttp import web
from friends import code


def validate(slot, data):
    if slot == 9:
        return (len(data) == 3088 and data[:4] == b'3VS1' and data[1789] < 7
                and data[2933] < 4 and max(data[2958:2960]) <= 64
                and data[2956] <= 8 and data[2953] < 8)
    if 10 <= slot < 20:
        return len(data) == 1198 and data[:4] == struct.pack('<I', 0x50430000+slot-10)
    if slot in (*range(9), *range(20, 26)):
        if len(data) < 168876 or struct.unpack_from('<III', data) != (0x54313853, 1, 2776):
            return False
        pages = data[166828:168876]
        return max(pages) <= 1 and len(data) == 168876 + sum(pages)*4096
    return False


def response(**data):
    return web.json_response(data, headers={'Cache-Control': 'no-store'})


def error(message):
    return response(error=message)


class Profiles:
    def __init__(self, directory, allow):
        self.db = sqlite3.connect(directory / 'friends.sqlite')
        self.db.executescript("""
          CREATE TABLE IF NOT EXISTS devices(device TEXT PRIMARY KEY, owner TEXT NOT NULL);
          CREATE TABLE IF NOT EXISTS saves(owner TEXT, slot INTEGER, rev INTEGER,
            stamp INTEGER, source TEXT, data BLOB, PRIMARY KEY(owner,slot,rev));
        """)
        self.allow = allow
        self.offers = {}
        self.limits = {}

    async def close(self, app):
        self.db.close()

    def allowed(self, uid):
        return self.allow is None or uid in self.allow

    def owner(self, device):
        row = self.db.execute('SELECT owner FROM devices WHERE device=?', (device,)).fetchone()
        return row[0] if row else device

    def resolve(self, token):
        device = code(token)
        if not self.allowed(device):
            raise web.HTTPForbidden()
        proof = hashlib.sha256(('account/'+token).encode()).hexdigest()
        with self.db:
            self.db.execute('INSERT OR IGNORE INTO users VALUES(?,?,?)', (device, proof, 0))
            stored, = self.db.execute('SELECT proof FROM users WHERE id=?', (device,)).fetchone()
            if not hmac.compare_digest(stored, proof):
                raise web.HTTPConflict()
        owner = self.owner(device)
        if not self.allowed(owner):
            raise web.HTTPForbidden()
        return owner

    async def handle(self, request):
        auth = request.headers.get('Authorization','')
        if not re.fullmatch('Bearer [a-f0-9]{64}',auth):
            raise web.HTTPUnauthorized()
        if request.content_type != 'application/json':
            raise web.HTTPUnsupportedMediaType()
        try:
            payload = await request.json()
        except (ValueError, UnicodeError, RecursionError):
            raise web.HTTPBadRequest()
        if not isinstance(payload, dict):
            raise web.HTTPBadRequest()
        token = auth[7:]
        device, owner = code(token), self.resolve(token)
        now = int(time.time())
        self.offers = {k:v for k,v in self.offers.items() if v[1] > now}
        self.limits = {k:v for k,v in self.limits.items() if v[0] == now//60}
        op = payload.get('action')
        bucket = device, op == 'join'
        n = self.limits.get(bucket,(0,0))[1]+1
        self.limits[bucket] = now//60,n
        if n > (6 if op == 'join' else 40):
            return error('Too many requests. Wait a minute.')
        db = self.db
        children = db.execute('SELECT count(*) FROM devices WHERE owner=?',(device,)).fetchone()[0]
        if op == 'offer':
            if device != owner:
                return error('Make a link code on your primary device.')
            self.offers = {k:v for k,v in self.offers.items() if v[0] != owner}
            while True:
                pin = '%012d' % secrets.randbelow(10**12)
                if pin not in self.offers:
                    break
            self.offers[pin] = owner,now+300
            return response(pin=pin,profile=owner)
        if op == 'join':
            pin = payload.get('pin')
            if not isinstance(pin,str) or pin not in self.offers:
                return error('Invalid or expired link code.')
            target = self.offers[pin][0]
            if device != owner or children or target == device:
                return error('Use a separate, unlinked device.')
            if not self.allowed(target) or self.owner(target) != target:
                return error('Profile unavailable.')
            with db:
                db.execute('INSERT INTO devices VALUES(?,?)',(device,target))
            self.offers = {k:v for k,v in self.offers.items() if k!=pin and v[0]!=device}
            return response(profile=target,linked=True)
        if op == 'unlink':
            # A child can only leave. The primary can disconnect all its other devices.
            with db:
                db.execute('DELETE FROM devices WHERE owner=? OR device=?',(device,device))
            self.offers = {k:v for k,v in self.offers.items() if v[0]!=device}
            return response(profile=device,linked=False)
        if op == 'status':
            return response(profile=owner,linked=device!=owner,device=device,others=children)
        slot = payload.get('slot')
        if type(slot) != int or not 0 <= slot <= 25:
            return error('Choose a supported Tama.')
        params = (owner, slot)
        head = db.execute('SELECT rev,stamp,source FROM saves WHERE owner=? AND slot=? ORDER BY rev DESC LIMIT 1',params).fetchone()
        rev, stamp, source = head or (0,0,'')
        if op == 'inspect':
            return response(profile=owner,rev=rev,stamp=stamp,other=bool(source and source!=device))
        if payload.get('profile') != owner or payload.get('rev') != rev or type(payload.get('rev')) != int:
            return error('The profile or save changed. Check it again.')
        if op in ('pull','previous'):
            version = rev - int(op=='previous')
            row = db.execute('SELECT data FROM saves WHERE owner=? AND slot=? AND rev=?',params+(version,)).fetchone()
            if not row:
                return error('No save here yet.')
            if not validate(slot, row[0]):
                return error('Invalid save. Try the previous version.')
            return response(profile=owner,rev=version,data=base64.b64encode(row[0]).decode())
        if op == 'push':
            try:
                data = base64.b64decode(payload.get('data'),validate=True)
            except (ValueError,TypeError):
                return error('Save data unreadable.')
            if not validate(slot,data):
                return error('Wrong model or incompatible save.')
            with db:
                db.execute('INSERT INTO saves VALUES(?,?,?,?,?,?)',params+(rev+1,now,device,data))
                db.execute('DELETE FROM saves WHERE owner=? AND slot=? AND rev<?',params+(rev,))
            return response(profile=owner,rev=rev+1)
        return error('Unknown action.')
