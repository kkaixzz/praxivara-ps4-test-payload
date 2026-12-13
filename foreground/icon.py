"""Original geometric P on a 512px tile, PNG RGBA; uses only the standard library."""
import struct, sys, zlib
from pathlib import Path

def chunk(k,v):
    return struct.pack('>I',len(v))+k+v+struct.pack('>I',zlib.crc32(k+v)&0xffffffff)
raw=bytearray()
for y in range(512):
    raw.append(0)
    for x in range(512):
        glyph=144<=x<186 and 104<=y<408 or 186<=x<336 and (104<=y<146 or 245<=y<287) or 305<=x<347 and 138<=y<254
        raw.extend((94,218,194,255) if glyph else (16,24,40,255))
Path(sys.argv[1]).write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',512,512,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(raw,9))+chunk(b'IEND',b''))
