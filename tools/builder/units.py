"""units.py <romfs> <out.json>: which kinds of objects Odyssey's own levels place, and with what settings"""
import oead,glob,collections,json,sys,os
from multiprocessing import Pool
def one(p):
    out={}
    try:
        s=oead.Sarc(oead.yaz0.decompress(open(p,'rb').read())); st=os.path.basename(p)[:-7]; f=s.get_file(st+'Map.byml')
        if f is None: return out
        by=oead.byml.from_binary(bytes(f.data))
    except Exception: return out
    for sc in by[:3]:
        for lst in sc:
            v=sc[lst]
            if not isinstance(v,oead.byml.Array): continue
            for o in v:
                try: u=str(o['UnitConfigName']); pc=str(o['UnitConfig']['ParameterConfigName'])
                except Exception: continue
                k=(lst,u,pc); 
                if k not in out:
                    skip={'UnitConfigName','UnitConfig','Id','Translate','Rotate','Scale','LayerConfigName','IsLinkDest','PlacementFileName','comment','SrcUnitLayerList','ResourceCategory'}
                    q={a:(str(o[a]) if not isinstance(o[a],(oead.byml.Hash,oead.byml.Array)) else '{'+','.join(list(o[a].keys()) if isinstance(o[a],oead.byml.Hash) else [])+'}') for a in o if a not in skip}
                    out[k]=[1,st,q]
                else: out[k][0]+=1
    return out
if __name__=='__main__':
    import multiprocessing; multiprocessing.freeze_support(); A={}
    with Pool(max(2,min(6,(os.cpu_count() or 4)-2))) as P:
        for d in P.imap(one,sorted(glob.glob(glob.escape(sys.argv[1])+'/StageData/*Map.szs'))):
            for k,v in d.items():
                if k in A: A[k][0]+=v[0]
                else: A[k]=v
    json.dump([[*k,*v] for k,v in A.items()],open(sys.argv[2],'w',encoding='utf8'),ensure_ascii=False); print(len(A),'kinds of objects')
