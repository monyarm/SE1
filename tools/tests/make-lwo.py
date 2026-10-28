#!/usr/bin/env python3
"""Writes a small LightWave object (LWO2) for the editors' tests: make-lwo.py <out.lwo> [scale]

A tetrahedron: 4 points, 4 triangles on two surfaces (Red, Blue) with a UV map."""
import struct, sys

def chunk(cid, data):
    pad = b"\0" if len(data) % 2 else b""
    return cid + struct.pack(">I", len(data)) + data + pad

def s0(s):
    b = s.encode() + b"\0"
    return b + (b"\0" if len(b) % 2 else b"")

scale = float(sys.argv[2]) if len(sys.argv) > 2 else 1.0
pts = [(0, 1, 0), (-1, -1, 1), (1, -1, 1), (0, -1, -1)]
faces = [((0, 1, 2), 0), ((0, 2, 3), 0), ((0, 3, 1), 1), ((1, 3, 2), 1)]
uvs = [(0.5, 0), (0, 1), (1, 1), (0.5, 0.5)]

body = b"LWO2"
body += chunk(b"TAGS", s0("Red") + s0("Blue"))
body += chunk(b"LAYR", struct.pack(">HH", 0, 0) + struct.pack(">fff", 0, 0, 0) + s0("Layer"))
body += chunk(b"PNTS", b"".join(struct.pack(">fff", *(c*scale for c in p)) for p in pts))
body += chunk(b"VMAP", b"TXUV" + struct.pack(">H", 2) + s0("UV") +
              b"".join(struct.pack(">Hff", i, *uv) for i, uv in enumerate(uvs)))
body += chunk(b"POLS", b"FACE" + b"".join(struct.pack(">HHHH", 3, *f) for f, _ in faces))
body += chunk(b"PTAG", b"SURF" + b"".join(struct.pack(">HH", i, s) for i, (_, s) in enumerate(faces)))
for name, rgb in (("Red", (1, 0, 0)), ("Blue", (0, 0, 1))):
    body += chunk(b"SURF", s0(name) + s0("") + b"COLR" + struct.pack(">H", 14) + struct.pack(">fff", *rgb) + struct.pack(">H", 0))
open(sys.argv[1], "wb").write(chunk(b"FORM", body))
