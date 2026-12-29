import http.server,ssl,threading,subprocess,re,pathlib,os
from pathlib import Path
block=bytes(range(256))*4096
class Server(http.server.ThreadingHTTPServer):
 def handle_error(self,*args):pass
class Handler(http.server.BaseHTTPRequestHandler):
 def log_message(self,*a):pass
 def do_GET(self):
  if self.path.startswith('/api'):
   self.send_response(302);self.send_header('Location',self.path[4:]);self.end_headers();return
  lo,hi=map(int,re.fullmatch(r'bytes=(\d+)-(\d+)',self.headers['Range']).groups())
  size=10*len(block)+87
  if self.path=='/ignore':
   self.send_response(200);self.end_headers();self.wfile.write(block);return
  self.send_response(206)
  pos=lo+int(self.path=='/offset' and lo>0)
  self.send_header('Content-Range',f'bytes {pos}-{hi}/{size}')
  if self.path!='/notag':self.send_header('ETag','"new"' if self.path=='/changed' and lo else '"same"')
  self.send_header('Content-Length',str(hi-lo+1))
  self.end_headers()
  if self.path=='/short' and lo:return
  while lo<=hi:
   buf=block[lo%len(block):][:hi-lo+1];self.wfile.write(buf);lo+=len(buf)
s=Server(('127.0.0.1',0),Handler)
ctx=ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER);ctx.load_cert_chain('test7.crt','test7.key')
s.socket=ctx.wrap_socket(s.socket,server_side=True)
threading.Thread(target=s.serve_forever,daemon=True).start()
p=Path('result7.part')
for case in ['valid','ignore','offset','changed','short','notag']:
 p.unlink(missing_ok=True)
 subprocess.run(['./testserver13',f'https://127.0.0.1:{s.server_port}/api/{case}',str(int(case=='valid'))],check=True,timeout=25)
 if case=='valid':assert p.read_bytes()==block*10+block[:87]
 else:assert not p.exists() or p.stat().st_size<10*len(block)+87
 print(case,'OK')
 assert not Path('result7.part.dual13').exists()
s.shutdown()


