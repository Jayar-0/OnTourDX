"""Translate observed ARM blocks. Stop on an unmapped successor."""
from probe import *
def go(a):
 return f'goto L{a:x};' if a in seen or a in (base+254,base+0xba0) else 'return 0;'
def indirect(a):
 return 'switch(target){'+''.join(f'case {j}u:{go(j)}' for j in sorted(edges[a]))+'default:return 0;}'
def stmt(a,i):
 v=int.from_bytes(i.bytes,'little');n=v>>16&15;t=v>>12&15;m=v&15;s=v>>8&15
 op=i.mnemonic
 if op=="clz":return f"r[{t}]=r[{m}]?__builtin_clz(r[{m}]):32;"
 if a==0x1ff9cbc:return "store(mem,r[4],4,r[6]);r[4]+=4;"
 if a==0x2009a08:return "x=r[1]&(r[3]<<(r[0]&31));y=0;"
 if a==0x20099d4:return "r[1]=r[2]|(r[1]<<(r[4]&31));"
 if a==0x20099d8:return "r[1]=~(r[1]<<(r[4]&31));"
 if v>>25&7==5:
  return (f'r[14]={a+4};' if v&1<<24 else '')+go(branch(a,v))
 if op.startswith('bx') or op=='blx':
  return f'target=r[{m}]&~1u;'+(f'r[14]={a+4};' if op=='blx' else '')+indirect(a)
 if v>>25&7==4:
  regs=[k for k in range(16) if v>>k&1];size=len(regs)*4
  off=(0 if v&1<<23 else -size)+(4 if bool(v&1<<24)==bool(v&1<<23) else 0)
  code=f'p=r[{n}]+({off});'
  for j,k in enumerate(regs):
   z=f'r[{k}]' if k<15 else 'target'
   code+=f'{z}=load(mem,p+{4*j},4);' if v&1<<20 else f'store(mem,p+{4*j},4,{z});'
  if v&1<<21:code+=f'r[{n}]'+('+=' if v&1<<23 else '-=')+f'{size};'
  if 15 in regs:code+=indirect(a)
  return code
 if op=="swp":return f"p=load(mem,r[{n}],4);store(mem,r[{n}],4,r[{m}]);r[{t}]=p;"
 if op=='swpb':return f'p=load(mem,r[{n}],1);store(mem,r[{n}],1,r[{m}]);r[{t}]=p;'
 if op in ('mul','mla'):return f'r[{n}]=r[{s}]*r[{m}]'+(f'+r[{t}]' if op=='mla' else '')+';'
 if op in ('ldrh','strh'):
  off=(v>>4&240)+(v&15)
  return f'r[{t}]=load(mem,r[{n}]+{off},2);' if op=='ldrh' else f'store(mem,r[{n}]+{off},2,r[{t}]);'
 if op=='mrs':return f'r[{t}]=ps;'
 if op=='msr':return f'ps=r[{m}]&255;'
 if op=='tst':
  b=str(v&255) if v&1<<25 else f'((U)((int32_t)r[{m}]>>((r[{s}]&255)>31?31:(r[{s}]&255))))'
  return f'x=r[{n}]&{b};y=0;'
 if op=='movs':return f'x=r[{t}]=r[{m}];y=0;'
 if op=='subs':return f'x=r[{n}];y={v&255};r[{t}]=x-y;'
 if v&16 and not v&(1<<25) and v>>26&3==0:
  b=f"((r[{s}]&255)>=32?0:r[{m}]<<(r[{s}]&31))" if op!="asr" else f"((U)((int32_t)r[{m}]>>((r[{s}]&255)>31?31:(r[{s}]&31))))"
  if op=="lsr":b=b.replace("<<",">>")
  if op=="ands":return f"x=r[{t}]=r[{n}]&{b};y=0;"
  if op=="orr":return f"r[{t}]=r[{n}]|{b};"
  if op=="mvn":return f"r[{t}]=~{b};"
  return f"x=r[{n}];y={b};" if op=="cmp" else f"r[{t}]={b};"
 return emit(a,v)
out=['static int run_init(U*r,unsigned char*mem){U x=0,y=0,p,target,ps=31;goto L208c638;']
for a,i in sorted(seen.items()):
 try:body=stmt(a,i)
 except Exception:print(hex(a),i.mnemonic,i.op_str);raise
 cc=i.bytes[3]>>4
 if cc!=14:body='if('+conds[cc]+'){'+body+'}'
 out.append(f'L{a:x}: lastPC={a};if(fault||!--budget)return 0;'+body+go(a+4))
out+=['L20000fe: if(r[2]!=0x5000400)return 0;p=load(mem,r[0],4);for(U j=0;j<4096;j+=4)store(mem,r[1]+j,4,p);target=r[14];'+indirect(base+254),'L2000ba0:return !fault;}']
P('init.h').write_text('\n'.join(out)+'\n')
