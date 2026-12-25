"""newsave.py <folder>: a fresh Odyssey save for the mod: Mario has his hat, no stars yet"""
import struct, sys, zlib
from pathlib import Path
import oead
def read(p): d = p.read_bytes(); return d, oead.byml.from_binary(d[16:])
def crc_ok(d): c = struct.unpack_from('<I', d)[0]; return [n for n, v in {'4:': zlib.crc32(d[4:]), '8:': zlib.crc32(d[8:]), '12:': zlib.crc32(d[12:]), '16:': zlib.crc32(d[16:]), 'zero': zlib.crc32(b'\0' * 4 + d[4:])}.items() if v == c]
if __name__ == '__main__':
    p = Path(sys.argv[1]) / 'File1.bin'; d, b = read(p); how = crc_ok(d); print('checksum over', how, 'header', d[:20].hex(), 'round trip', oead.byml.to_binary(b, False, d[18]) == d[16:16 + len(oead.byml.to_binary(b, False, d[18]))])
    b['IsEnableCap'] = True
    for x in b['ShineData']: x['IsGet'] = False; x['Status'] = oead.S32(0); x['GetTime'] = oead.U64(0)
    W = 14; b['StageName'] = 'PeachWorldHomeStage'; b['WorldId'] = oead.S32(W); b['NextWorldId'] = oead.S32(W); b['PrevWorldId'] = oead.S32(W)      # (the Mushroom Kingdom: its moons are stars)
    b['WorldInfo'][W]['MainShineNo'] = oead.S32(0); b['WorldInfo'][W]['UnlockedWorldId'] = oead.S32(0); b['GameProgressData']['IsFirstTimeWorld'][W] = False
    q = b['SequenceDemoSkipData']['WorldData'][W]; q['IsFirstWorldIntroCamera'] = False; q['IsFirstScenarioStartCamera'] = oead.byml.Array([False] * 10)
    b['CoinNum'] = oead.S32(0); b['TotalCoinNum'] = oead.S32(0)
    if len(sys.argv) > 2:
        import shutil; out = Path(sys.argv[2]); out.mkdir(parents=True, exist_ok=True); shutil.copy(p.with_name('Common.bin'), out / 'Common.bin')
        n = oead.byml.to_binary(b, False, d[18]); o = bytearray(len(d)); o[:16] = d[:16]; struct.pack_into('<I', o, 12, len(n)); o[16:16 + len(n)] = n; struct.pack_into('<I', o, 0, zlib.crc32(bytes(o[4:]))); (out / 'File1.bin').write_bytes(bytes(o)); print('written', out)
