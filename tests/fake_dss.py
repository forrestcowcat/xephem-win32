#!/usr/bin/env python3
# C++17 port portions Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
#
# fake_dss.py: a stand-in for the DSS servers, on 127.0.0.1, for testing 16's in-process DSS
# download without the network (requested by Forrest Cowcat).  It is an https proxy: it takes
# "CONNECT archive.stsci.edu:443" (or archive.eso.org), then speaks TLS itself with a self-signed
# certificate (XEphem does not check certificates, as the original) and answers the GET with a
# gzip-compressed 300x300 FITS image that has a WCS (so XEphem names it from RA/Dec), sent in one
# go and then held open for --hold seconds, so a reader that waits on the socket while OpenSSL
# still holds decrypted bytes (BUGFIXES 19) stalls and is caught.
#
#   fake_dss.py --run dss_test       run "dss_test --proxy PORT" against it (ctest dss_https)
#   fake_dss.py --serve [--html]     serve until killed; prints "PORT n"; --html answers with a
#                                    web page instead of an image (the "Message from server" path)
#
# Every request it gets is printed as "GET ..." so the caller can compare it.
import argparse, gzip, os, socket, ssl, struct, subprocess, sys, tempfile, threading, time

W = H = 300

def fits_file():
    rows = ["SIMPLE  =                    T", "BITPIX  =                   16",
            "NAXIS   =                    2", "NAXIS1  = %20d" % W, "NAXIS2  = %20d" % H,
            "OBJECT  = 'fake_dss'",
            "CTYPE1  = 'RA---TAN'", "CTYPE2  = 'DEC--TAN'",
            "CRPIX1  = %20.1f" % (W / 2.0), "CRPIX2  = %20.1f" % (H / 2.0),
            "CRVAL1  = %20.6f" % 83.822083, "CRVAL2  = %20.6f" % -5.391111,
            "CDELT1  = %20.10f" % (-1.7 / 3600), "CDELT2  = %20.10f" % (1.7 / 3600),
            "CROTA2  = %20.1f" % 0.0, "EQUINOX = %20.1f" % 2000.0, "END"]
    hdr = b"".join(r.ljust(80).encode() for r in rows)
    hdr += b" " * (-len(hdr) % 2880)
    pix = bytearray()
    for y in range(H):
        for x in range(W):
            # a soft star field on a gradient
            v = 2000 + x * 3 + y * 2
            for sx, sy in ((150, 150), (60, 220), (240, 80)):
                d2 = (x - sx) ** 2 + (y - sy) ** 2
                if d2 < 64:
                    v += (64 - d2) * 300
            pix += struct.pack(">h", min(v, 32767))
    pix += b"\0" * (-len(pix) % 2880)
    return hdr + pix

def read_head(s):
    buf = b""
    while b"\r\n\r\n" not in buf:
        c = s.recv(1)
        if not c:
            break
        buf += c
    return buf.decode("latin-1")

def serve_one(c, ctx, body, html, hold):
    try:
        req = read_head(c)
        if not req.startswith("CONNECT "):
            c.close()
            return
        c.sendall(b"HTTP/1.0 200 Connection established\r\n\r\n")
        t = ctx.wrap_socket(c, server_side=True)
        get = read_head(t)
        print(get.split("\r\n")[0], flush=True)
        if html:
            page = b"<html><body>\nfake_dss: no image here\n</body></html>\n"
            t.sendall(b"HTTP/1.0 200 OK\r\nContent-Type: text/html\r\n\r\n" + page)
        else:
            ctype = "application/x-fits" if "archive.eso.org" in req else "image/x-fits"
            t.sendall(("HTTP/1.0 200 OK\r\nServer: fake_dss\r\nContent-Type: %s\r\n\r\n"
                       % ctype).encode() + body)
        time.sleep(hold)
        t.close()
    except Exception as e:
        print("fake_dss:", e, flush=True)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--run")
    ap.add_argument("--serve", action="store_true")
    ap.add_argument("--html", action="store_true")
    ap.add_argument("--hold", type=float, default=10)
    a = ap.parse_args()

    tmp = tempfile.mkdtemp(prefix="fake_dss")
    crt, key = os.path.join(tmp, "c.pem"), os.path.join(tmp, "k.pem")
    subprocess.run(["openssl", "req", "-x509", "-newkey", "rsa:2048", "-nodes", "-days", "1",
                    "-subj", "/CN=fake_dss", "-keyout", key, "-out", crt],
                   check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    ctx.load_cert_chain(crt, key)
    body = gzip.compress(fits_file())

    ls = socket.socket()
    ls.bind(("127.0.0.1", 0))
    ls.listen(4)
    port = ls.getsockname()[1]

    def loop():
        while True:
            c, _ = ls.accept()
            threading.Thread(target=serve_one, args=(c, ctx, body, a.html, a.hold),
                             daemon=True).start()
    threading.Thread(target=loop, daemon=True).start()

    if a.run:
        r = subprocess.run([a.run, "--proxy", str(port)], timeout=120)
        sys.exit(r.returncode)
    print("PORT", port, flush=True)
    while True:
        time.sleep(3600)

if __name__ == "__main__":
    main()
