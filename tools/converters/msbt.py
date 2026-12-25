"""msbt.py: reads and writes Odyssey's text files (labels -> UTF-16 text, control codes kept as they are)"""
import struct
def read(d):
    n = struct.unpack_from('<H', d, 14)[0]; o = 32; S = []
    for _ in range(n): k = d[o:o + 4]; z = struct.unpack_from('<I', d, o + 4)[0]; S.append([k, d[o + 16:o + 16 + z]]); o += 16 + z; o += -o % 16
    return d[:32], S
def table(S): return dict((bytes(k), b) for k, b in S)
def labels(S):
    b = table(S)[b'LBL1']; n = struct.unpack_from('<I', b)[0]; L = {}
    for i in range(n):
        c, o = struct.unpack_from('<II', b, 4 + 8 * i)
        for _ in range(c): z = b[o]; L[b[o + 1:o + 1 + z].decode()] = struct.unpack_from('<I', b, o + 1 + z)[0]; o += 5 + z
    return L
def texts(S):
    b = table(S)[b'TXT2']; n = struct.unpack_from('<I', b)[0]; O = list(struct.unpack_from(f'<{n}I', b, 4)) + [len(b)]; return [b[O[i]:O[i + 1]] for i in range(n)]
def raw(s): return s.encode('utf-16le') + b'\0\0'
def write(head, S, change):
    """change: {label: text} (new labels are added)"""
    L = labels(S); T = texts(S); D = table(S); n0 = len(T)
    for k, v in change.items():
        if k in L: T[L[k]] = raw(v)
        else: L[k] = len(T); T.append(raw(v))
    N = struct.unpack_from('<I', D[b'LBL1'])[0]; G = [[] for _ in range(N)]
    for k, i in L.items():
        h = 0
        for c in k.encode(): h = (h * 0x492 + c) & 0xffffffff
        G[h % N].append((k.encode(), i))
    o = 4 + 8 * N; a = struct.pack('<I', N); b = b''
    for g in G: a += struct.pack('<II', len(g), o + len(b)); b += b''.join(bytes([len(k)]) + k + struct.pack('<I', i) for k, i in g)
    lbl = a + b; o = 4 + 4 * len(T); a = struct.pack('<I', len(T)); b = b''
    for t in T: a += struct.pack('<I', o + len(b)); b += t
    out = b''
    for k, d in S:
        d = lbl if k == b'LBL1' else a + b if k == b'TXT2' else d
        if k not in (b'LBL1', b'TXT2') and len(T) > n0 and k == b'ATR1': c, z = struct.unpack_from('<II', d); body = d[8:8 + c * z]; d = struct.pack('<II', len(T), z) + body + b'\0' * z * (len(T) - c) + d[8 + c * z:]
        if len(T) > n0 and k == b'TSY1': d = d + d[-4:] * (len(T) - n0)
        out += k + struct.pack('<I', len(d)) + b'\0' * 8 + d; out += b'\xab' * (-len(out) % 16)
    h = bytearray(head); struct.pack_into('<I', h, 18, len(out) + 32); return bytes(h) + out
