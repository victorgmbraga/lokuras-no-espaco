import io
import json
import os
import tempfile
import unittest
from unittest.mock import patch

import ranking


def code(category, seed):
    body = f"L{category}-{seed}"
    check = 0
    for char in body:
        check = (check*31+ord(char))%97
    return f"{body}-{check:02d}"


class RankingTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        env = patch.dict(os.environ, LOKURAS_DB=folder.name+"/ranking.db",
                         LOKURAS_ORIGIN="https://game.example")
        env.start()
        self.addCleanup(env.stop)
        self.race = dict(code="L120-42-89", nick="Lia", points=500, ms=5200,
                         sector=0, won=True, token="a"*32)

    def call(self, data=None, query="", status=200, origin="https://game.example", method=None):
        raw = json.dumps(data).encode()
        env = {"REQUEST_METHOD":method or ("POST" if data else "GET"), "CONTENT_LENGTH":str(len(raw)),
               "PATH_INFO":ranking.API, "CONTENT_TYPE":"application/json", "HTTP_ORIGIN":origin,
               "wsgi.url_scheme":"https", "wsgi.input":io.BytesIO(raw), "QUERY_STRING":query}
        headers = {}
        def start(result, values):
            self.assertEqual(int(result.split()[0]),status)
            headers.update(values)
        body = b"".join(ranking.application(env,start))
        if status == 200:
            self.assertEqual(headers["Access-Control-Allow-Origin"],origin)
        self.assertNotIn(b"token",body)
        self.assertNotIn(b"pilot",body)
        return json.loads(body)

    def test_race(self):
        self.assertTrue(self.call(self.race)["improved"])
        self.assertFalse(self.call(dict(self.race,ms=6300))["improved"])
        self.call(dict(self.race,ms=4832,nick="BIA",token="b"*32))
        self.call(dict(self.race,ms=4650,code=code("120",99)))
        self.call(dict(self.race,code=code("130",42),nick="Nilo",token="c"*32))
        board = self.call(query="code=L120-42-89")["entries"]
        self.assertEqual([r["ms"] for r in board],[4832,5200])
        self.assertEqual([r["ms"] for r in self.call(query="mode=0&difficulty=1")["entries"]],[4650,4832])
        self.assertTrue(self.call(dict(self.race,ms=4897))["improved"])

    def test_scores(self):
        for i in range(12):
            self.call(dict(self.race,code=code("320",1),token=f"{i:032x}",nick=f"Piloto{i}",
                           won=False,sector=3,points=900+i))
        entries = self.call(query="mode=2&difficulty=1")["entries"]
        self.assertEqual([e["points"] for e in entries],list(range(911,901,-1)))
        self.call(dict(self.race,code=code("220",1),ms=180000,points=15000))
        self.assertEqual(len(self.call(query="mode=1&difficulty=1")["entries"]),1)

    def test_daily(self):
        day = code("121",ranking.today())
        self.call(dict(self.race,code=day))
        self.assertEqual(self.call(query="mode=0&difficulty=1")["entries"],[])
        self.assertEqual(len(self.call(query="code="+day)["entries"]),1)
        self.call(dict(self.race,code=code("121",19910101)),status=400)

    def test_input_limits(self):
        self.call(method="OPTIONS")
        self.call(origin="https://wrong.example",status=403)
        self.call(query="mode=2&difficulty=11",status=400)
        for invalid in (dict(ms=0), dict(nick="<html>"), dict(token="short"), dict(points=True),
                        dict(code="L120-42-88"), dict(code=code("220",42)), dict(won=False),
                        dict(sector=1),dict(code=code("320",42),sector=3),dict(code="A"*1100)):
            self.call(dict(self.race,**invalid),status=400)
        with patch("ranking.time.time", return_value=12345):
            for _ in range(30):
                self.call(self.race)
            self.call(self.race,status=429)


if __name__ == "__main__":
    unittest.main()
