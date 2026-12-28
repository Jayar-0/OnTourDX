"""Decode only the addresses observed by the ARM reference run."""
from translate import P,branch
import json
from capstone import Cs,CS_ARCH_ARM,CS_MODE_ARM
path=json.loads(P('flow16.json').read_text())
md=Cs(CS_ARCH_ARM,CS_MODE_ARM)
def decode(data):
    seen={int(a):next(md.disasm(bytes.fromhex(v),int(a))) for a,v in data['code'].items()}
    edges={int(k):v for k,v in data['edges'].items()}
    return seen,edges
if __name__=='__main__':
    print(len(path['code']),'main instructions and',len(path['service']['code']),'service instructions')
