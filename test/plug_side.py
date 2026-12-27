"""A second hand on the Force for test/plug_e2e.sh:  read (its whole state)  |  set <key> <value> (as a turn of a control)"""
import base64, os, re, socket, struct, sys, time
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
rows = re.findall(r'\{"([a-z0-9_]+)", "[^"]*", (K_[A-Z]+), ', open(os.path.join(root, "src", "vader_params.h")).read())
h = (2166136261 ^ len(rows)) & 0xffffffff
for k, kind in rows:
    if kind in ("K_SND", "K_GLOB", "K_TRIG"):
        for ch in k.encode(): h = ((h ^ ch) * 16777619) & 0xffffffff
s = socket.create_connection(("127.0.0.1", 6731)); s.settimeout(3)
s.sendall(("GET /mirror HTTP/1.1\r\nHost: x\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\n\r\n" % base64.b64encode(os.urandom(16)).decode()).encode())
buf = bytearray()
while b"\r\n\r\n" not in buf: buf += s.recv(4096)
buf = bytearray(bytes(buf).split(b"\r\n\r\n", 1)[1])
def send(p):
    m = os.urandom(4); s.sendall(bytes([0x82, 0x80 | len(p)]) + m + bytes(b ^ m[i & 3] for i, b in enumerate(p)))
def frame():
    while True:
        if len(buf) >= 2:
            n, o = buf[1] & 0x7f, 2
            if n == 126: n, o = buf[2] << 8 | buf[3], 4
            elif n == 127: n, o = int.from_bytes(buf[2:10], "big"), 10
            if len(buf) >= o + n:
                f = bytes(buf[o:o + n]); del buf[:o + n]; return f
        buf.extend(s.recv(65536))
frame(); send(b"\x40" + struct.pack("<III", 2, len(rows), h))
while True:
    f = frame()
    if f[0] == 0x31: break
if sys.argv[1] == "read": print(f[1:].decode())
else:
    send(b"\x41" + struct.pack("<Hf", [k for k, _ in rows].index(sys.argv[2]), float(sys.argv[3]))); time.sleep(1)
