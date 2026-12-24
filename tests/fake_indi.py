#!/usr/bin/env python3
# C++17 port portions Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
#
# fake_indi.py: a small INDI server on 127.0.0.1 for trying XEphem's INDI panel without a telescope
# (17, requested by Forrest Cowcat).  It defines one device, "Fake Telescope", with a CONNECTION
# switch, an EQUATORIAL_EOD_COORD number pair and a text, sends a message, and answers every
# new*Vector it gets by setting the values and state Ok.  Everything it receives is printed.
#
#   python3 tests/fake_indi.py [--port 7624] [--full]
#
# --full (68): also what INDI Configuration's defaults name (Telescope.Pointing, Telescope.SetRADec2K,
# which moves the pointing, Mount, Weather), a property of every other kind (steps, AtMostOne, AnyOfMany,
# lights, write only) and a camera that sends a small FITS image once its BLOBs are enabled.
import argparse, base64, re, socket, struct, threading, time, zlib

DEFS = """<defSwitchVector device='Fake Telescope' name='CONNECTION' label='Connection' group='Main' state='Idle' perm='rw' rule='OneOfMany' timeout='0'>
  <defSwitch name='CONNECT' label='Connect'>Off</defSwitch>
  <defSwitch name='DISCONNECT' label='Disconnect'>On</defSwitch>
</defSwitchVector>
<defNumberVector device='Fake Telescope' name='EQUATORIAL_EOD_COORD' label='RA Dec' group='Main' state='Ok' perm='rw' timeout='0'>
  <defNumber name='RA' label='RA H:M:S' format='%10.6m' min='0' max='24' step='0'>5.58811</defNumber>
  <defNumber name='DEC' label='Dec D:M:S' format='%10.6m' min='-90' max='90' step='0'>-5.39111</defNumber>
</defNumberVector>
<defTextVector device='Fake Telescope' name='SITE' label='Site' group='Main' state='Idle' perm='ro' timeout='0'>
  <defText name='NAME' label='Name'>astro kitty test bench</defText>
</defTextVector>
<message device='Fake Telescope' timestamp='2026-12-19T22:00:00' message='fake_indi.py says hello'/>
"""

FULL = """<defNumberVector device='Telescope' name='Pointing' label='Pointing' group='' state='Ok' perm='ro'>
  <defNumber name='RA2K' label='RA' format='%10.6m' min='0' max='24' step='0'>5.59</defNumber>
  <defNumber name='Dec2K' label='Dec' format='%10.6m' min='-90' max='90' step='0'>-5.39</defNumber>
</defNumberVector>
<defNumberVector device='Telescope' name='SetRADec2K' label='Go to' group='' state='Idle' perm='wo'>
  <defNumber name='RA' label='RA' format='%10.6m' min='0' max='24' step='0'>0</defNumber>
  <defNumber name='Dec' label='Dec' format='%10.6m' min='-90' max='90' step='0'>0</defNumber>
</defNumberVector>
<defNumberVector device='Mount' name='Date' label='Date' group='Clock' state='Idle' perm='rw'>
  <defNumber name='JD' label='JD' format='%.5f' min='0' max='0' step='0'>0</defNumber>
</defNumberVector>
<defTextVector device='Mount' name='Date' label='Date' group='Clock' state='Idle' perm='rw'>
  <defText name='POSIX' label='POSIX'></defText>
</defTextVector>
<defTextVector device='Mount' name='GOTOedb' label='Object' group='Clock' state='Idle' perm='rw'>
  <defText name='edb' label='edb line'></defText>
</defTextVector>
<defNumberVector device='Mount' name='GEOGRAPHIC_COORD' label='Site' group='Place' state='Idle' perm='rw'>
  <defNumber name='LAT' label='Latitude' format='%9.6m' min='-90' max='90' step='1'>0</defNumber>
  <defNumber name='LONG' label='Longitude' format='%9.6m' min='-180' max='360' step='1'>0</defNumber>
</defNumberVector>
<defNumberVector device='Weather' name='WX' label='Weather' group='' state='Busy' perm='ro'>
  <defNumber name='Temp' label='Temp &lt;C&gt;' format='%.1f' min='0' max='0' step='0'>-3.5</defNumber>
  <defNumber name='Pres' label='Pressure' format='%.0f' min='0' max='0' step='0'>987</defNumber>
</defNumberVector>
<defLightVector device='Weather' name='Alerts' label='Alerts' group='' state='Idle'>
  <defLight name='WIND' label='Wind'>Ok</defLight>
  <defLight name='RAIN' label='Rain'>Alert</defLight>
  <defLight name='FOG' label='Fog'>Busy</defLight>
</defLightVector>
<defSwitchVector device='CCD' name='FILTER' label='Filter' group='Camera' state='Idle' perm='rw' rule='AtMostOne'>
  <defSwitch name='R' label='Red'>Off</defSwitch>
  <defSwitch name='G' label='Green'>Off</defSwitch>
</defSwitchVector>
<defSwitchVector device='CCD' name='OPT' label='Options' group='Camera' state='Idle' perm='rw' rule='AnyOfMany'>
  <defSwitch name='COOL' label='Cooler'>On</defSwitch>
  <defSwitch name='FAN' label='Fan'>Off</defSwitch>
</defSwitchVector>
<defBLOBVector device='CCD' name='Pixels' label='Image' group='Camera' state='Idle' perm='ro'>
  <defBLOB name='Img' label='Image'/>
</defBLOBVector>
<defBLOBVector device='CCD' name='Upload' label='Send a file' group='Camera' state='Idle' perm='wo'>
  <defBLOB name='File' label='File'/>
</defBLOBVector>
"""

def fits(w=120, h=90):
    cards = ["SIMPLE  = %20s" % "T", "BITPIX  = %20d" % 16, "NAXIS   = %20d" % 2, "NAXIS1  = %20d" % w,
             "NAXIS2  = %20d" % h, "END"]
    head = "".join(s.ljust(80) for s in cards).ljust(2880).encode()
    px = b"".join(struct.pack(">h", 100 + 8*x + (3000 if (x-60)**2 + (y-45)**2 < 200 else 0))
                  for y in range(h) for x in range(w))
    return head + px + bytes(-len(px) % 2880)

def blob():
    raw = fits()
    b = base64.b64encode(zlib.compress(raw)).decode()
    return ("<setBLOBVector device='CCD' name='Pixels' state='Ok' timestamp='2026-12-23T01:02:03'>\n"
            "<oneBLOB name='Img' size='%d' format='.fits.z'>\n%s\n</oneBLOB>\n</setBLOBVector>\n" % (len(raw),
            "\n".join(b[i:i+72] for i in range(0, len(b), 72))))

def serve(c, full=False):
    buf = ""
    sent_defs = False
    while True:
        d = c.recv(4096)
        if not d:
            print("fake_indi: client closed", flush=True)
            return
        s = d.decode("utf-8", "replace")
        print(s, end="", flush=True)
        buf += s
        if not sent_defs and "<getProperties" in buf:
            c.sendall((DEFS + (FULL if full else "")).encode())
            sent_defs = True
        m = re.search(r"<enableBLOB[^>]*>(\w+)</enableBLOB>", buf)
        if m:
            if m.group(1) == "Also":
                c.sendall(blob().encode())
            buf = buf[:m.start()] + buf[m.end():]
        # answer each complete new*Vector with set*Vector, state Ok
        while True:
            m = re.search(r"<new(\w+)Vector([^>]*)>(.*?)</new\1Vector>", buf, re.S)
            if not m:
                break
            kind, attrs, body = m.group(1), m.group(2), m.group(3)
            dev = re.search(r"device='([^']*)'", attrs).group(1)
            name = re.search(r"name='([^']*)'", attrs).group(1)
            reply = "<set%sVector device='%s' name='%s' state='Ok'>%s</set%sVector>\n" % (
                kind, dev, name, body, kind)
            c.sendall(reply.encode())
            if name == "SetRADec2K":        # the telescope is there at once
                v = re.findall(r"<oneNumber[^>]*>([^<]*)", body)
                c.sendall(("<setNumberVector device='Telescope' name='Pointing' state='Ok'><oneNumber name='RA2K'>%s"
                           "</oneNumber><oneNumber name='Dec2K'>%s</oneNumber></setNumberVector>\n" % tuple(v)).encode())
            if kind == "Switch" and name == "CONNECTION":
                c.sendall(("<message device='%s' message='CONNECTION set to %s'/>\n" % (
                    dev, "On" if "CONNECT'>On" in body else "Off")).encode())
            buf = buf[m.end():]

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", type=int, default=7624)
    ap.add_argument("--full", action="store_true")
    a = ap.parse_args()
    ls = socket.socket()
    ls.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    ls.bind(("127.0.0.1", a.port))
    ls.listen(4)
    print("fake_indi: listening on 127.0.0.1:%d" % a.port, flush=True)
    while True:
        c, _ = ls.accept()
        print("fake_indi: client connected", flush=True)
        threading.Thread(target=serve, args=(c, a.full), daemon=True).start()

if __name__ == "__main__":
    main()
