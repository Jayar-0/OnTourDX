"""Translate each observed ARM instruction to C. No instruction fetch or decoding at runtime."""
from inspect14 import decode,path,P,branch
seen,edges=decode(path)
STOP=path['end']
ends=set()
def go(a):
    if a in (0x20000fe,0x20006a4):return f'goto L{a:x};'
    if a==STOP:return 'goto reached;'
    if a in ends:return f'*status=ps;return !fault&&stop==0x{a:x}u;'
    return f'goto L{a:x};' if a in seen else 'return 0;'
def dispatch(a):
    return 'switch(target){'+''.join(f'case 0x{j:x}:{go(j)}' for j in edges.get(a,[]))+'default:return 0;}'
conditions=['Z','!Z','C','!C','N','!N','V','!V','C&&!Z','!C||Z','N==V','N!=V','!Z&&N==V','Z||N!=V']
def stmt(a,i):
    v=int.from_bytes(i.bytes,'little')
    n=v>>16&15;t=v>>12&15;m=v&15;s=v>>8&15
    def R(j):return f'r[{j}]' if j!=15 else f'0x{a+8:x}u'
    def shift():
        typ=(v>>5)&3
        if v&16:amt=f'({R(s)}&255)'
        else:
            k=(v>>7)&31
            if not k and not typ:return R(m)
            assert k or typ!=3
            amt=str(k or 32)
        return ['shiftLeft','shiftRight','arithmeticRight','rotateRight'][typ]+f'({R(m)},{amt},&carry)'
    def memop(width,b,off):
        assert n!=15 or v&1<<24
        update=(not v&1<<24) or (v&1<<21)
        instr=f'p={b};'
        if v&1<<24:instr+=f'p{sign}={off};'
        if v&1<<20:instr+=f'r[{t}]=load(mem,p,{width});'
        else:instr+=f'store(mem,p,{width},{R(t)});'
        if update:
            assert n!=t
            if not v&1<<24:instr+=f'p{sign}={off};'
            instr+=f'r[{n}]=p;'
        assert t!=15
        return instr
    sign='+' if v&1<<23 else '-'
    if a==0x2008954:return 'r[0]=cp[0x90001];'
    if i.mnemonic=='mcr':
        assert ', c7,' in i.op_str
        return 'cacheRequests++;'
    # SVC register bank during context saves and the exception return.
    if a==0x20080e4:return 'store(mem,r[1]+64,4,svc);'
    if a==0x2008130:return 'saved=r[1];'
    if a==0x2008134:return 'svc=load(mem,r[0]+64,4);'
    if a==0x2008138:return 'savedPC=load(mem,r[0]+60,4);'
    if a==0x2008144:return 'ps=saved;target=savedPC-4;'+dispatch(a)
    if i.mnemonic=='mrs':return f'r[{t}]=ps;'
    if i.mnemonic=='msr':return f'ps=(ps&~255u)|({R(m)}&255);'
    if v>>25&7==5:
        return (f'r[14]={a+4};' if v&1<<24 else '')+go(branch(a,v))
    if (v&0xffffff0) in (0x12fff10,0x12fff30):
        return f'target={R(m)}&~1u;'+(f'r[14]={a+4};' if v&32 else '')+dispatch(a)
    if v>>25&7==4:
        regs=[k for k in range(16) if v>>k&1];size=len(regs)*4
        off=(0 if v&1<<23 else -size)+(4 if bool(v&1<<24)==bool(v&1<<23) else 0)
        code=f'p=r[{n}]+({off});'
        for j,k in enumerate(regs):
            z=f'r[{k}]' if k<15 else 'target'
            code+=f'{z}=load(mem,p+{4*j},4);' if v&1<<20 else f'store(mem,p+{4*j},4,{z});'
        if v&1<<21:code+=f'r[{n}]'+('+=' if v&1<<23 else '-=')+f'{size};'
        if 15 in regs:code+=dispatch(a)
        return code
    if i.mnemonic.startswith("swp"):
        width=1 if v&1<<22 else 4
        return f'p=load(mem,r[{n}],{width});store(mem,r[{n}],{width},r[{m}]);r[{t}]=p;'
    if i.mnemonic in ('mul','mla'):return f'r[{n}]=r[{s}]*r[{m}]'+(f'+r[{t}]' if i.mnemonic=='mla' else '')+';'
    if i.mnemonic=='umull':return f'wide=(uint64_t)r[{s}]*r[{m}];r[{t}]=(U)wide;r[{n}]=wide>>32;'
    if i.mnemonic=='clz':return f'r[{t}]=r[{m}]?__builtin_clz(r[{m}]):32;'
    if (v&0x0e1000f0) in (0x001000d0,0x001000f0):
        width=2 if v&32 else 1
        off=str((v>>4&240)+(v&15)) if v&1<<22 else R(m)
        return memop(width,R(n),off)+f'r[{t}]=(U)(int32_t)(int{8*width}_t)r[{t}];'
    if (v&0x0e0000f0)==0x000000b0:
        return memop(2,R(n),str((v>>4&240)+(v&15)) if v&1<<22 else R(m))
    if v>>26&3==1:return memop(1 if v&1<<22 else 4,R(n),shift() if v&1<<25 else str(v&4095))
    assert v>>26&3==0,(a,i.mnemonic)
    op=(v>>21)&15
    flags=v&(1<<20)
    pfx='carry=C;'
    if v&1<<25:
        rot=2*s
        const=(((v&255)>>rot)|((v&255)<<(32-rot)))&0xffffffff
        val=hex(const)+'u'
        if rot:pfx=f'carry={const>>31};'
    else:val=shift()
    pfx+=f'b={val};'
    if op in (2,3,4,10,11):
        l,r=('b',R(n)) if op==3 else (R(n),'b')
        plus=op in (4,11)
        if flags:expr=('plusFlags' if plus else 'minusFlags')+f'({l},{r},&ps)'
        else:expr=l+('+' if plus else '-')+r
    else:
        expr={0:R(n)+'&b',1:R(n)+'^b',8:R(n)+'&b',9:R(n)+'^b',12:R(n)+'|b',13:'b',14:R(n)+'&~b',15:'~b'}[op]
        if flags:expr=f'logicFlags({expr},carry,&ps)'
    if op in (8,9,10,11):return pfx+expr+';'
    if t==15:return pfx+'target='+expr+';'+dispatch(a)
    return pfx+f'r[{t}]={expr};'
out=['''#include "armops.h"
#define N (ps>>31)
#define Z ((ps>>30)&1)
#define C ((ps>>29)&1)
#define V ((ps>>28)&1)
static int run_main(U*r,unsigned char*mem){
 U b=0,p=0,target=0,ps=31,svc=0x27e3fc0,saved=0,savedPC=0,carry=0;uint64_t wide=0;
 goto L2000ba0;''']
for a,i in sorted(seen.items()):
    try:body=stmt(a,i)
    except Exception:print(hex(a),i.mnemonic,i.op_str);raise
    cc=i.bytes[3]>>4
    if cc!=14:body='if('+conditions[cc]+'){'+body+'}'
    if a==0x2001e90:body='if(!processCardRequest(mem))return 0;'+body
    if a==0x2001ed4:body='if(gripInstalled&&fifoCount==16){regSnap[16]=ps;regSnap[17]=svc;regSnap[18]=saved;regSnap[19]=savedPC;goto reached;}'+body
    if a==0x2036ba4:body='if(!noGripTest&&!attachGrip())return 0;'+body
    if a==0x2036bac:body='gripSeen=r[0];'+body
    if a==0x200a2a8:body='if(!clockSample(mem))return 0;'+body
    if a==0x2000bac:body='returnedMain=1;'+body
    if a==0x20070a4:body='if(!displayInterrupt(mem))return 0;'+body
    out.append(f'L{a:x}: lastPC=0x{a:x};if(fault||!--budget)return 0;'+body+go(a+4))
out.append('L20000fe:if(r[2]!=0x5000400)return 0;biosFills++;p=load(mem,r[0],4);for(U j=0;j<4096;j+=4)store(mem,r[1]+j,4,p);target=r[14];'+dispatch(0x20000fe))
out.append('L20006a4:if(r[0]!=1)return 0;biosDelays++;target=r[14];'+dispatch(0x20006a4))
out.append('reached:return !fault;}\n#undef N\n#undef C\n#undef V\n#undef Z')
P('main.h').write_text('\n'.join(out)+'\n')
# Use the same ARM-state backend for the IRQ callbacks and worker.
info=path['service']
seen,edges=decode(info)
ends=set(info['stops'])
STOP=None
out=['''#define N (ps>>31)
#define Z ((ps>>30)&1)
#define C ((ps>>29)&1)
#define V ((ps>>28)&1)
static int run_service(U*r,unsigned char*mem,U entry,U stop,U*status){
 U b=0,p=0,target=0,ps=*status,carry=0;
 switch(entry){''']
for a in info['starts']:out.append(f'case 0x{a:x}:goto L{a:x};')
out.append('default:return 0;}')
for a,i in sorted(seen.items()):
    try:body=stmt(a,i)
    except Exception:print(hex(a),i.mnemonic,i.op_str);raise
    cc=i.bytes[3]>>4
    if cc!=14:body='if('+conditions[cc]+'){'+body+'}'
    if a==0x37fd2c4:body='if(r[0]!=5||r[14]!=0x380378c)return 0;delays7++;goto L380378c;'
    out.append(f'L{a:x}: servicePC=0x{a:x};if(fault||!--budget)return 0;'+body+go(a+4))
out.append('}\n#undef N\n#undef C\n#undef V\n#undef Z')
P('service.h').write_text('\n'.join(out)+'\n')
