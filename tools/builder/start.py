"""start.py <out folder>: the save a new game starts from, made from the plain text beside it (start.txt, start-common.txt): every list Odyssey keeps, empty, and Mario before the castle"""
import struct, sys, zlib
from pathlib import Path
import oead
def pack(name, size, head, at):          # at: where the length of the list stands; the list comes behind it
    m = oead.byml.to_binary(oead.byml.from_text(Path(__file__).with_name(name).read_text(encoding='utf8')), False, 3); o = bytearray(size); o[:len(head)] = head; struct.pack_into('<I', o, at, len(m)); o[at + 4:at + 4 + len(m)] = m
    struct.pack_into('<I', o, 0, zlib.crc32(bytes(o[4:]))); return bytes(o)
def main(out):
    D = Path(out); D.mkdir(parents=True, exist_ok=True)
    (D / 'File1.bin').write_bytes(pack('start.txt', 2097164, struct.pack('<3I', 0, 1, 0x20000C), 12))
    (D / 'Common.bin').write_bytes(pack('start-common.txt', 1036, struct.pack('<6I4s', 0, 1, 0x40C, 3, 0, 0, b'USen') + bytes(32) + struct.pack('<I', 0xEAD), 68))          # (which of Odyssey's news he has seen: all of it)
if __name__ == '__main__': main(sys.argv[1])
