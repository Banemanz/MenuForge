"""IDA Python 3: run through File > Script file with matching GTA SA database open.
Read-only exporter. No patches; one-hop xrefs are candidates, not a complete call graph.
"""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import json
import ida_bytes, ida_funcs, ida_kernwin, ida_nalt, idautils, idc
from catalog import FUNCS, TABLE_VA, MANAGER_VA, PAGES, PAGE_SIZE
from decode_table import export

def main():
    folder=ida_kernwin.ask_str(str(Path.home()/'sa-frontend-export'),0,'Output directory (new or existing)')
    if not folder:return
    if ida_nalt.get_imagebase()!=0x400000:
        raise RuntimeError('Unexpected image base; do not assume these addresses apply.')
    out=Path(folder);out.mkdir(parents=True,exist_ok=True)
    raw=ida_bytes.get_bytes(TABLE_VA,len(PAGES)*PAGE_SIZE)
    if not raw:raise RuntimeError('Menu table unavailable')
    # Fail early on implausible main menu header/action data; not an executable identity proof.
    if not raw[34*PAGE_SIZE:34*PAGE_SIZE+8].startswith(b'FEM_'):
        # Some patched databases have modified labels. Explicit confirmation only.
        if ida_kernwin.ask_yn(ida_kernwin.ASKBTN_NO,'Main menu header differs from expected prefix. Export anyway?')!=ida_kernwin.ASKBTN_YES:return
    export(raw,out/'pages');(out/'aScreens.bin').write_bytes(raw)
    results=[]; candidates=set()
    def enclosing(ea):
        f=ida_funcs.get_func(ea)
        return f.start_ea if f else None
    def item(ea):return {'address':hex(ea),'name':idc.get_func_name(ea) or idc.get_name(ea)}
    for ea,name,category in FUNCS:
        f=ida_funcs.get_func(ea)
        rec={'expected_address':hex(ea),'expected_name':name,'category':category,'exact_function_start':bool(f and f.start_ea==ea),'ida_name':idc.get_name(ea),'callers':[],'direct_code_targets':[]}
        if rec['exact_function_start']:
            callers={enclosing(x.frm) for x in idautils.XrefsTo(ea,0)}-{None}
            targets={enclosing(x.to) for h in idautils.FuncItems(ea) for x in idautils.XrefsFrom(h,0) if x.iscode}-{None,ea}
            candidates.update(callers|targets)
            rec['callers']=[item(x) for x in sorted(callers)];rec['direct_code_targets']=[item(x) for x in sorted(targets)]
        results.append(rec)
    data_refs={}
    for label,base,length in [('aScreens',TABLE_VA,len(raw)),('FrontEndMenuManager',MANAGER_VA,1)]:
        refs=set()
        for address in range(base,base+length):
            refs.update(x.frm for x in idautils.XrefsTo(address,0))
        data_refs[label]=[{'from':hex(x),'function':item(enclosing(x)) if enclosing(x) is not None else None} for x in sorted(refs)]
    (out/'xrefs.json').write_text(json.dumps({'input_file':ida_nalt.get_root_filename(),'input_sha256':ida_nalt.retrieve_input_file_sha256().hex() if ida_nalt.retrieve_input_file_sha256() else None,'functions':results,'one_hop_candidates':[item(x) for x in sorted(candidates)],'data_references':data_refs},indent=2)+'\n',encoding='utf-8')
    print('Exported frontend metadata to',out)

if __name__=='__main__':main()
