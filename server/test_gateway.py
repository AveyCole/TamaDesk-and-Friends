import asyncio, secrets, tempfile
from pathlib import Path
from aiohttp.test_utils import TestClient, TestServer
from run import gateway, friends

async def test():
    key = secrets.token_hex(32)
    with tempfile.TemporaryDirectory() as directory:
        app = gateway(Path(directory), {friends.code(key)})
        async with TestClient(TestServer(app)) as client:
            assert (await client.post("/names/")).status == 403
            assert (await client.get("/ir")).status == 403
            r = await client.post("/names/", json={"op":"sync","name":"Clover"},
                                  headers={"Authorization":"Bearer " + key})
            assert r.status == 200 and (await r.json())["id"] == friends.code(key)
            print("PASS invited sync and uninvited chat and IR rejection")

asyncio.run(test())
