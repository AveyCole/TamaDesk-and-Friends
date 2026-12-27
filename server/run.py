"""Start a local test server or a TLS endpoint restricted to invited codes."""
import argparse, os, re, ssl
from pathlib import Path
from aiohttp import web
import friends, names, plaza

def gateway(data, allow=None):
    private = friends.create(str(data / "friends.sqlite"))
    room = plaza.create()
    app = names.create(str(data / "names.sqlite"))
    relay = next(r.handler for r in private.router.routes()
                 if r.method == "GET" and r.resource.canonical == "/ir")
    app.router.add_get("/ir", relay)

    @web.middleware
    async def invited(request, handler):
        if allow is not None:
            auth = request.headers.get("Authorization", "")
            if not re.fullmatch("Bearer [0-9a-f]{64}", auth) or friends.code(auth[7:]) not in allow:
                raise web.HTTPForbidden()
        return await handler(request)
    app.middlewares.append(invited)

    async def services(app):
        runners = []
        try:
            for service, port in [(private, 31835), (room, 31837)]:
                runner = web.AppRunner(service, access_log=None)
                await runner.setup()
                runners.append(runner)
                await web.TCPSite(runner, "127.0.0.1", port).start()
            yield
        finally:
            for runner in reversed(runners):
                await runner.cleanup()
    app.cleanup_ctx.append(services)
    return app

if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8443)
    parser.add_argument("--cert")
    parser.add_argument("--key")
    parser.add_argument("--invites")
    args = parser.parse_args()
    os.umask(0o077)
    data = Path.home() / ".tamadesk-server"
    data.mkdir(exist_ok=True, mode=0o700)
    tls = allow = None
    if args.host != "127.0.0.1" or args.cert or args.key or args.invites:
        if not (args.cert and args.key and args.invites):
            parser.error("Network mode requires --cert, --key and --invites")
        allow = set(Path(args.invites).read_text(encoding="utf-8-sig").split())
        if not allow or any(not re.fullmatch("[0-9]{12}", code) for code in allow):
            parser.error("Put one 12-digit friend code per line in the invite file")
        tls = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        tls.load_cert_chain(args.cert, args.key)
    web.run_app(gateway(data, allow), host=args.host, port=args.port,
                ssl_context=tls, access_log=None)
