"""Placar casual do Lokuras. Aplicação WSGI e servidor de desenvolvimento."""
import hashlib
import json
import os
import re
import sqlite3
import time
from contextlib import closing
from datetime import datetime, timedelta, timezone
from pathlib import Path
from urllib.parse import parse_qs

ROOT = Path(__file__).resolve().parents[1]
API = "/api/v1/ranking"
BRASILIA = timezone(timedelta(hours=-3))
SCHEMA = """
CREATE TABLE IF NOT EXISTS scores(
    pilot TEXT NOT NULL, nick TEXT NOT NULL, mode INTEGER NOT NULL,
    difficulty INTEGER NOT NULL, daily INTEGER NOT NULL, code TEXT NOT NULL,
    points INTEGER NOT NULL, ms INTEGER NOT NULL, sector INTEGER NOT NULL,
    created INTEGER NOT NULL, PRIMARY KEY(pilot,code)
);
CREATE INDEX IF NOT EXISTS category ON scores(mode,difficulty,daily);
CREATE INDEX IF NOT EXISTS maps ON scores(code);
CREATE TABLE IF NOT EXISTS requests(source TEXT PRIMARY KEY, minute INTEGER, count INTEGER);
"""


class Invalid(Exception):
    def __init__(self, message, status="400 Bad Request"):
        super().__init__(message)
        self.status = status


def today():
    return datetime.now(BRASILIA).strftime("%Y%m%d")


def decode(code):
    match = re.fullmatch(r"L([123])([123])([01])-([1-9][0-9]{0,9})-([0-9]{2})", code)
    if not match or int(match[4]) > 4294967295:
        raise Invalid("Código de voo inválido.")
    check = 0
    for c in code[:-3]:
        check = (check * 31 + ord(c)) % 97
    if int(match[5]) != check:
        raise Invalid("Confira o código do mapa.")
    if match[3] == "1" and match[4] != today():
        raise Invalid("Desafio diário encerrado.")
    return int(match[1])-1, int(match[2])-1, int(match[3])


def record(db, data, source):
    if not isinstance(data, dict) or any(type(data.get(k)) is not int for k in ("ms", "sector", "points")):
        raise Invalid("Resultado incompleto.")
    if not all(isinstance(data.get(k), str) for k in ("code", "nick", "token")):
        raise Invalid("Identificação incompleta.")
    mode, difficulty, daily = decode(data["code"])
    nick, token = data["nick"], data["token"]
    if not re.fullmatch(r"[A-Za-z0-9_]{2,16}", nick) or not re.fullmatch("[a-f0-9]{32}", token):
        raise Invalid("Use de 2 a 16 letras sem acento, números ou sublinhados.")
    ms, points, sector = data["ms"], data["points"], data["sector"]
    if not 500 <= ms <= 86400000 or not 0 <= points <= 100000000 or type(data.get("won")) is not bool:
        raise Invalid("Resultado fora dos limites.")
    won = data["won"]
    if (mode == 2 and not 1 <= sector <= 6) or (mode != 2 and sector != 0):
        raise Invalid("Setor inválido.")
    if (mode == 0 and not won) or (mode == 1 and (ms > 180000 or won != (ms == 180000))) or (mode == 2 and won and sector != 6):
        raise Invalid("Resultado incompatível com o modo.")
    if won and points < 500:
        raise Invalid("Pontuação inválida.")

    # Uma identidade aleatória por navegador. A chave privada e o endereço
    # da conexão nunca aparecem na consulta pública.
    pilot = hashlib.sha256(token.encode()).hexdigest()
    minute = int(time.time()) // 60
    key = hashlib.sha256(f"{minute}/{source}".encode()).hexdigest()
    with db:
        db.execute("DELETE FROM requests WHERE minute != ?", (minute,))
        db.execute("""INSERT INTO requests VALUES(?,?,1) ON CONFLICT(source)
                      DO UPDATE SET count=count+1""", (key, minute))
        if db.execute("SELECT count FROM requests WHERE source=?", (key,)).fetchone()[0] > 30:
            raise Invalid("Muitos envios. Aguarde um minuto.", "429 Too Many Requests")
        before = db.total_changes
        db.execute("""INSERT INTO scores VALUES(?,?,?,?,?,?,?,?,?,?)
            ON CONFLICT(pilot,code) DO UPDATE SET nick=excluded.nick,points=excluded.points,
              ms=excluded.ms, sector=excluded.sector, created=excluded.created
            WHERE (scores.mode=0 AND excluded.ms<scores.ms) OR
              (scores.mode!=0 AND (excluded.points>scores.points OR
               (excluded.points=scores.points AND excluded.ms<scores.ms)))""",
            (pilot,nick,mode,difficulty,daily,data["code"],points,ms,sector,int(time.time())))
        return {"improved": db.total_changes > before}


def board(db, params):
    code = params.get("code", [""])[0]
    if code:
        mode, difficulty, daily = decode(code)
    else:
        mode, difficulty = (params.get(k, [""])[0] for k in ("mode", "difficulty"))
        if mode not in ("0","1","2") or difficulty not in ("0","1","2"):
            raise Invalid("Escolha modo e dificuldade.")
        mode, difficulty, daily = int(mode), int(difficulty), 0
    order = "ms ASC" if mode == 0 else "points DESC, ms ASC"
    # No geral, apenas a melhor marca de cada piloto em todos os mapas.
    rows = db.execute(f"""WITH ranked AS (
        SELECT nick,points,ms,code,sector,created,rowid AS id,
               row_number() OVER(PARTITION BY pilot ORDER BY {order},created,rowid) AS place
        FROM scores WHERE mode=? AND difficulty=? AND daily=? AND (?='' OR code=?)
        ) SELECT nick,points,ms,code,sector FROM ranked WHERE place=1
        ORDER BY {order},created,id LIMIT 10""",(mode,difficulty,daily,code,code))
    return {"entries": [dict(row) for row in rows]}


def application(env, start_response):
    origin = env.get("HTTP_ORIGIN", "")
    allowed = os.getenv("LOKURAS_ORIGIN", "")
    headers = [("Content-Type","application/json; charset=utf-8"),("Cache-Control","no-store"),
               ("X-Content-Type-Options","nosniff"),("Vary","Origin")]
    status = "200 OK"
    try:
        if env["PATH_INFO"] != API:
            raise Invalid("Rota inválida.", "404 Not Found")
        if origin and origin != env["wsgi.url_scheme"]+"://"+env.get("HTTP_HOST","") and origin != allowed:
            raise Invalid("Origem não permitida.", "403 Forbidden")
        if origin:
            headers += [("Access-Control-Allow-Origin",origin),("Access-Control-Allow-Methods","GET, POST, OPTIONS"),
                        ("Access-Control-Allow-Headers","Content-Type")]
        method = env["REQUEST_METHOD"]
        if method == "OPTIONS":
            result = {}
        elif method in ("GET", "POST"):
            path = Path(os.getenv("LOKURAS_DB", str(ROOT/"dist"/"ranking.sqlite3")))
            path.parent.mkdir(parents=True, exist_ok=True)
            with closing(sqlite3.connect(path, timeout=5)) as db:
                db.row_factory = sqlite3.Row
                db.executescript(SCHEMA)
                if method == "GET":
                    result = board(db,parse_qs(env.get("QUERY_STRING",""),max_num_fields=4))
                else:
                    size = int(env.get("CONTENT_LENGTH") or 0)
                    if not 0 < size <= 1024 or env.get("CONTENT_TYPE","").split(";")[0] != "application/json":
                        raise Invalid("Envie um resultado JSON de até 1 KB.")
                    result = record(db,json.loads(env["wsgi.input"].read(size)),env.get("REMOTE_ADDR",""))
        else:
            raise Invalid("Método inválido.", "405 Method Not Allowed")
    except Invalid as exc:
        status, result = exc.status, {"error": str(exc)}
    except (ValueError, RecursionError):
        status, result = "400 Bad Request", {"error":"Entrada inválida."}
    except (OSError,sqlite3.Error):
        status, result = "503 Service Unavailable", {"error":"Placar indisponível."}
    body = json.dumps(result).encode()
    start_response(status, headers+[("Content-Length",str(len(body)))])
    return [body]


if __name__ == "__main__":
    import argparse
    import mimetypes
    from wsgiref.simple_server import make_server

    def local(env, respond):
        name = env["PATH_INFO"].strip("/") or "index.html"
        if name not in {"index.html","index.js","index.wasm","index.data","ranking.json"}:
            return application(env,respond)
        path = ROOT/"bin"/"web"/name
        if not path.is_file():
            respond("404 Not Found",[])
            return [b""]
        mime = mimetypes.guess_type(name)[0] or "application/octet-stream"
        respond("200 OK",[("Content-Type",mime),("Content-Length",str(path.stat().st_size))])
        return [path.read_bytes()]

    parser = argparse.ArgumentParser()
    parser.add_argument("port",type=int,nargs="?",default=8000)
    parser.add_argument("--bind",default="127.0.0.1")
    args = parser.parse_args()
    with make_server(args.bind,args.port,local) as http:
        print(f"Lokuras em http://{args.bind}:{http.server_port}/",flush=True)
        http.serve_forever()
