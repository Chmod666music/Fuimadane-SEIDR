"""Load each CLAP library, query its factory and verify the exported descriptor."""
import ctypes as c, sys, pathlib
P=c.c_void_p
S=c.c_char_p
U=c.c_uint32
F=c.CFUNCTYPE
class Desc(c.Structure):
    _fields_=[('version',U*3)]+[(s,S) for s in 'id name vendor url manual support release description'.split()]+[('features',c.POINTER(S))]
class Factory(c.Structure):
    _fields_=[('count',F(U,P)),('descriptor',F(c.POINTER(Desc),P,U)),('create',P)]
class Entry(c.Structure):
    _fields_=[('version',U*3),('init',F(c.c_bool,S)),('deinit',F(None)),('factory',F(P,S))]
def probe(bundle,ident,feature):
    path=bundle/'Contents'/'MacOS'/bundle.stem if bundle.is_dir() else bundle
    lib=c.CDLL(str(path.resolve()))
    entry=Entry.in_dll(lib,'clap_entry')
    assert entry.version[0]==1 and entry.init(str(bundle.resolve()).encode())
    try:
        addr=entry.factory(b'clap.plugin-factory')
        assert addr
        fac=Factory.from_address(addr)
        assert fac.count(addr)==1 and fac.create
        d=fac.descriptor(addr,0).contents
        print(d.name,d.id,d.release,flush=True)
        assert d.id==ident and d.name.decode()==bundle.stem and d.release==b'0.1.3'
        assert d.features[0]==feature
    finally:entry.deinit()
base=pathlib.Path(sys.argv[1])
probe(base/'Fuimadane - SEIDR.clap',b'dk.fuimadane.granularsynthlab',b'instrument')
probe(base/'Fuimadane - SEIDR FX.clap',b'dk.fuimadane.seidrfx',b'audio-effect')
