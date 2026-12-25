"""stage.py <build folder> <stage> <x y z> [turn]: the converted objects put in one of the game's stages in place of what stood there:
kept are its other lists (death area lower down), Mario starts at x y z. -> build/<folder>/romfs/StageData"""
import json, sys
from pathlib import Path
import oead
ROOT = Path(__file__).resolve().parents[2]; ROM = (__import__('os').environ.get('SMO_ROMFS') and Path(__import__('os').environ['SMO_ROMFS']) or ROOT / 'external/dumps/smo/romfs') / 'StageData'
def vec(x, y, z): return oead.byml.Hash({'X': oead.F32(x), 'Y': oead.F32(y), 'Z': oead.F32(z)})
BASE = 'PeachWorldCostumeStage'   # the room everything but the level comes from: its sky, light and sound
def main(folder, stage, x, y, z, turn=0.0):
    out = ROOT / f'build/{folder}/romfs/StageData'; out.mkdir(parents=True, exist_ok=True); names = json.loads((ROOT / f'build/{folder}/objects.json').read_text())
    w = oead.SarcWriter.from_sarc(oead.Sarc(oead.yaz0.decompress((ROM / f'{BASE}Map.szs').read_bytes()))); by = oead.byml.from_binary(w.files[f'{BASE}Map.byml']); del w.files[f'{BASE}Map.byml']
    template = next(o for s in by for o in s['ObjectList'] if o['UnitConfigName'] == 'PeachWorldCostumeRoom'); text = oead.byml.to_binary(oead.byml.Array([template]), False, 3)
    for s in by:
        objs = []
        for i, n in enumerate(names):
            o = oead.byml.from_binary(text)[0]; o['UnitConfigName'] = n; o['Id'] = f'obj{9000 + i}'; o['Translate'] = vec(0, 0, 0); objs.append(o)
        s['ObjectList'] = oead.byml.Array(objs)
        for a in s['AreaList'] if 'AreaList' in s else []:
            if a['UnitConfigName'] == 'DeathArea': a['Translate'] = vec(0, -3000, 0); a['Scale'] = vec(60, 1, 60)
        if 'AreaList' in s: s['AreaList'] = oead.byml.Array([a for a in s['AreaList'] if a['UnitConfigName'] == 'DeathArea'])
        if 'PlayerStartInfoList' in s: s['PlayerStartInfoList'] = oead.byml.Array([])   # (the room's door)
        for k in ('PlayerList',):
            for o in s[k] if k in s else []: o['Translate'] = vec(x, y, z); o['Rotate'] = vec(0, turn, 0)
    for part in ('Design', 'Sound'):
        d = oead.SarcWriter.from_sarc(oead.Sarc(oead.yaz0.decompress((ROM / f'{BASE}{part}.szs').read_bytes())))
        for n in list(d.files):
            if BASE in n: d.files[n.replace(BASE, stage)] = bytes(d.files[n]); del d.files[n]
        (out / f'{stage}{part}.szs').write_bytes(oead.yaz0.compress(d.write()[1]))
    if stage.endswith('HomeStage'): w.files['ScenarioInfo.byml'] = bytes(oead.Sarc(oead.yaz0.decompress((ROM / f'{stage}Map.szs').read_bytes())).get_file('ScenarioInfo.byml').data)
    w.files[f'{stage}Map.byml'] = oead.byml.to_binary(by, False, 3); (out / f'{stage}Map.szs').write_bytes(oead.yaz0.compress(w.write()[1])); print(stage, len(by), 'scenarios,', len(names), 'objects')
if __name__ == '__main__': main(sys.argv[1], sys.argv[2], *map(float, sys.argv[3:]))
