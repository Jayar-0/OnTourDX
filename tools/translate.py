"""Static ARM-state leaf translator for the supplied YGHE revision. No runtime CPU decoder."""
import hashlib,struct,sys,pathlib
P=pathlib.Path
base=0x2000000
def load(file):
    rom=P(file).read_bytes()
    if hashlib.sha256(rom).hexdigest()!='95059da144290fa05abffd49f5ec8e24128943fbf63ab884fc26f1cd48bece20':
        raise SystemExit('Expected original US YGHE dump')
    return rom[0x4000:0xe83b8]
def word(d,a):return struct.unpack_from('<I',d,a-base)[0]
def branch(a,v):return a+8+(((v&0xffffff)^0x800000)-0x800000)*4
def reg(i):
    if i>=15:raise ValueError('PC operand')
    return f'r[{i}]'
def operand(v):
    if v&16:raise ValueError('register shift or extended instruction')
    x=reg(v&15);s=(v>>7)&31;k=(v>>5)&3
    if not s and k:raise ValueError('special shift')
    if not s:return x
    return [f'({x}<<{s})',f'({x}>>{s})',f'((U)((int32_t){x}>>{s}))',f'(({x}>>{s})|({x}<<{32-s}))'][k]
conds=['x==y','x!=y','x>=y','x<y','(int32_t)(x-y)<0','(int32_t)(x-y)>=0',None,None,'x>y','x<=y','(int32_t)x>=(int32_t)y','(int32_t)x<(int32_t)y','(int32_t)x>(int32_t)y','(int32_t)x<=(int32_t)y','1',None]
def emit(a,v):
    n=(v>>16)&15;t=(v>>12)&15;op=(v>>21)&15
    if v&0xfffffff==0x12fff1e:return 'return 1;'
    if v&0xfffffff==0x8a10001:return 'store(mem,r[1],4,r[0]); r[1]+=4;'
    if v&0xc000000==0x4000000:
        if not v&1<<24 or v&1<<21:raise ValueError('address writeback')
        off=operand(v) if v&1<<25 else str(v&4095)
        b=reg(n) if n!=15 else hex(a+8)+'u'
        addr=b+('+' if v&1<<23 else '-')+off
        size=1 if v&1<<22 else 4
        if v&1<<20:return f'{reg(t)}=load(mem,{addr},{size});'
        return f'store(mem,{addr},{size},{reg(t)});'
    if v&0xc000000:raise ValueError('control flow or coprocessor')
    if v&1<<25:
        rot=2*((v>>8)&15);z=v&255
        b=hex(((z>>rot)|(z<<(32-rot)))&0xffffffff)+'u'
    else:b=operand(v)
    if op==10 and v&1<<20 and t==0:return f'x={reg(n)}; y={b};'
    if v&1<<20:raise ValueError('flag write')
    if op in (13,15) and n==0:return reg(t)+'='+('~' if op==15 else '')+b+';'
    if op==3:return f'{reg(t)}={b}-{reg(n)};'
    sym={0:'&',1:'^',2:'-',4:'+',12:'|',14:'&~'}.get(op)
    if not sym:raise ValueError('other ALU')
    return f'{reg(t)}={reg(n)}{sym}{b};'
def lift(d,start):
    body=[];flags=False
    for a in range(start,start+128,4):
        v=word(d,a);cc=v>>28
        if cc!=14 and (not flags or not conds[cc]):raise ValueError('condition')
        if a==0x2000948 and v==0xbafffffc and start==0x200093c:
            stmt='goto L2000940;'
        else:stmt=emit(a,v)
        if stmt.startswith('x='):
            if cc!=14:raise ValueError('conditional flags')
            flags=True
        if cc!=14:stmt='if('+conds[cc]+'){'+stmt+'}'
        body.append(f'L{a:x}: {stmt} /* {v:08x} */')
        if v==0xe12fff1e:
            return 'static int f%x(U*r,unsigned char*mem){U x,y;\n'%start+'\n'.join(body)+'\n}\n'
    raise ValueError('length')
def generate(d):
    targets=sorted({branch(a,word(d,a)) for a in range(base+2048,base+len(d)-3,4) if word(d,a)>>24==235})
    good={};report=['address,status']
    for a in targets:
        if not base+2048<=a<base+len(d)-128:continue
        try:good[a]=lift(d,a);status='translated'
        except ValueError as e:status=str(e)
        report.append(f'{a:08x},{status}')
    P('coverage.csv').write_text('\n'.join(report)+'\n')
    P('generated.h').write_text(''.join(good.values())+'int run(U a,U*r,unsigned char*m){fault=0;switch(a){\n'+''.join(f'case 0x{a:x}:return f{a:x}(r,m)&&!fault;\n' for a in good)+'default:return 0;}}\n#define TOTAL '+str(len(good))+'\n')
    return good
if __name__=='__main__':print(len(generate(load(sys.argv[1]))),'translated candidates')
