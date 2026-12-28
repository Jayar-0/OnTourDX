from translate import *
def build(d):
    blocks=[(0x8dd0,0x8de4),(0x8de4,0x8dfc),(0x73ac,0x73d4),(0x734c,0x7378),(0x7208,0x7288),(0x98ac,0x9990),(0x98a0,0x98a8),(0x85f0,0x85f4)]
    blocks += [(0x980c,0x9814),(0x75d0,0x763c),(0x74e4,0x7530),(0x753c,0x7548),
               (0x754c,0x75c0),(0x75c0,0x75cc),(0x95b4,0x95c8),(0x740c,0x74c8),
               (0x899c,0x89a4),(0x89a4,0x89ac),(0x8734,0x8794),(0x71f0,0x7204),
               (0x73d8,0x73fc),(0x89ac,0x8a0c),(0x85f4,0x8608)]
    blocks += [(0x907c,0x9088),(0x942c,0x94a4),(0x9888,0x98a0),(0x737c,0x73a8),(0x8d74,0x8db8),(0x8608,0x8610)]
    blocks += [(0x8fa4,0x8fd0),(0x77d0,0x77e4),(0x7918,0x7974),(0x8048,0x8050),(0x8050,0x80bc),
               (0x7fa8,0x7fcc),(0x7bd0,0x7cc0),(0x7a88,0x7b98),(0x99ac,0x99f0),(0x99f8,0x9a18),
               (0x8e74,0x8ec0),(0x8610,0x8618),(0x8618,0x861c)]
    blocks += [(0x380000+i,0x380000+j) for i,j in [(0x6f44,0x6f58),(0x6f58,0x6f70),(0x7544,0x758c),(0x6fc0,0x6ff0)]]
    assert d[254:258]==bytes.fromhex('0bdf7047')
    blocks += [(0x38f2d4,0x38f2e0),(0x219c,0x21a8),(0x7748,0x7798),(0x2164,0x2190),
               (0x7320,0x7348),(0x2638,0x2698),(0x9648,0x96c4),(0x2984,0x2994),(0x8e34,0x8e40),
               (0x7ebc,0x7ee0),(0x79c0,0x7a80),(0x7e94,0x7ebc),(0x28f8,0x2974),
               (0x22cc,0x22f4),(0x2240,0x2268),(0x8988,0x899c),(0x253c,0x2580),
               (0x2584,0x2624),(0x861c,0x8620)]
    blocks += [(0x7ddc,0x7e28),(0x1d54,0x1da8),(0xf00,0xf0c),(0xdd4,0xebc),
               (0x1d14,0x1d1c),(0x1f00,0x1f24),(0x1ca4,0x1d00),(0x8368,0x8380),
               (0x38b0dc,0x38b0e8),(0x38c9dc,0x38ca0c),(0x38c9f4,0x38ca00),(0x12894,0x12924),(0x85c8,0x85e8),(0x8620,0x8630)]
    blocks += [(0x8b88,0x8ba0),(0x8ba4,0x8c10),(0x8d34,0x8d70),(0x9bbc,0x9c20),
        (0x50c8,0x50cc),(0x8dbc,0x8dd0),(0x3a6a50,0x3a6a5c),
        (0x254ec,0x25520),(0x25520,0x25550),(0x25550,0x25584),(0x25584,0x255c0),
        (0x255c0,0x255f8),(0x255fc,0x25680),(0x25680,0x256f0),(0x256f4,0x2573c),
        (0x25740,0x25790),(0x2588c,0x25918),(0x25a34,0x25a98),(0x25a98,0x25ac0),
        (0x25ac0,0x25b18),(0x25ca4,0x25cdc),(0x25b24,0x25be4),(0x25be8,0x25ca0),
        (0x23f1c,0x23f64),(0x36aa8,0x36b08)]
    ctors=[]
    for j in range(55):
        start=word(d,base+0xb7d40+4*j)
        stop=start
        while word(d,stop)!=0xe12fff1e:
            assert stop-start<4096
            stop+=4
        ctors.append(start-base)
        blocks.append((start-base,stop+4-base))
    lines=['static int fn1d54(U*,unsigned char*);','static int transfer(U*,unsigned char*);']

    for lo,hi in blocks:
        lines.append(f'static int fn{lo:x}(U*r,unsigned char*mem){{U x=0,y=0;')
        for i in range(lo,hi,4):
            a=base+i;v=word(d,a);cc=v>>28;n=v>>16&15;t=v>>12&15
            if v>>16&4095 in (0x92d,0x8bd):
                regs=[k for k in range(16) if v>>k&1]
                if v>>16==0xe92d:
                    s=f'r[13]-={len(regs)*4};'+''.join(f'store(mem,r[13]+{4*j},4,r[{k}]);' for j,k in enumerate(regs))
                else:
                    if regs[-1]==14:
                        s=''.join(f'r[{k}]=load(mem,r[13]+{j*4},4);' for j,k in enumerate(regs))+f'r[13]+={len(regs)*4};'
                        lines.append(f'L{i:x}: {s}')
                        continue
                    assert regs[-1]==15
                    s=''.join(f'r[{k}]=load(mem,r[13]+{j*4},4);' for j,k in enumerate(regs[:-1]))+f'r[13]+={len(regs)*4};return !fault;'
            elif v&0xffff0fff==0xe10f0000:s=f'r[{t}]=mode|irqMask;'
            elif v&0xfffffff0==0xe121f000:s=f'irqMask=r[{v&15}]&128;'
            elif v&0x0f6000f0==0x014000b0:
                sign='+' if v&1<<23 else '-'
                addr=f'r[{n}]{sign}{((v>>4)&240)+(v&15)}'
                s=f'r[{t}]=load(mem,{addr},2);' if v&1<<20 else f'store(mem,{addr},2,r[{t}]);'
            elif i==0x7a2c:s='r[14]=0x2007a30;r[0]=0;'
            elif i==0x7a78:s='if(!transfer(r,mem))return 0;'
            elif i in (0x7a50,0x7a68,0x1da0):s='return 0;'
            elif i==0x1d80:s='r[14]=0x2001d84;if(!fn7ddc(r,mem))return 0;return paused;'
            elif i in (0x1d70,0x1d88):s=f'x=r[{n}]&8;y=0;'
            elif i==0xe00:s='if(r[1]!=0x20e2320||r[2]!=96)return 0;for(U j=0;j<96;j+=4)store(mem,r[1]+j,4,r[0]);'
            elif i==0xe0c:s='cacheRequests++;'
            elif i==0xe38:s='if(r[0]!=0x27ffe00||r[1]!=0x27ffa80||r[2]!=352)return 0;for(U j=0;j<352;j+=4)store(mem,r[1]+j,4,load(mem,r[0]+j,4));'
            elif i==0x128fc:s='store(mem,r[0]+r[1],2,r[2]);'
            elif i==0x85d4:s='r[0]=scanline();'
            elif i==0x3a6a58:
                assert branch(0x27f5fd4,v)==0x37ff394
                s='if(!fn387544(r,mem))return 0;'
            elif i==0x25ad0:s='if(r[2]!=0xc64||r[1]!=0||r[0]<0x2000000||r[0]>0x23ff39c)return 0;memset(addr(r[0]),0,0xc64);'
            elif v&0x0fff0ff0==0x016f0f10:s=f'r[{t}]=r[{v&15}]?__builtin_clz(r[{v&15}]):32;'
            elif i in (0x8b94,0x255a8,0x255e4,0x25614,0x25624,0x256bc,0x256dc,0x25720,0x25730):
                shift=(v>>8)&15
                op='>>' if v&32 else '<<'
                expr=f'(r[{shift}]>=32?0:r[{v&15}]{op}r[{shift}])'
                value={0:f'r[{n}]&',12:f'r[{n}]|',13:'',15:'~'}[(v>>21)&15]+expr
                s=f'r[{t}]={value};'
                if v&1<<20:s+=f'x=r[{t}];y=0;'
            elif i==0x25a9c:s='x=r[4]=r[1];y=0;'
            elif v>>25&7==5:
                dest=branch(a,v)-base
                if v&1<<24:
                    if dest not in dict(blocks) and dest not in (0x87a0,0x892c,0x8884,0x8940):
                        assert dest in (0x8dfc,0x8e10,0x7530,0x74d8,0x8154,0x2268,0x77e8)
                        lines.append(f'L{i:x}: return 0;')
                        continue
                    s=f'r[14]=0x{a+4:x};if(!fn{dest:x}(r,mem))return 0;'
                else:
                    assert lo<=dest<hi
                    s=f'goto L{dest:x};'
            elif i in (0x7544,0x75c8):
                target=word(d,a+4)
                s=f'return r[12]==0x{target:x} && fn{target-base:x}(r,mem);'
            elif i==0x21a0:s='if(r[12]!=0x20000ff||r[2]!=0x5000001)return 0;store(mem,r[1],4,load(mem,r[0],4));return !fault;'
            elif i in (0x7750,0x7768):s='r[2]=r[1]?__builtin_clz(r[1]):32;'
            elif i==0x7784:s='r[1]=r[2]<32?r[1]>>r[2]:0;'
            elif i==0x2694:s="postStop=0x2002694;return 0;"
            elif i==0x2664:s='x=r[1]&1;y=0;'
            elif i==0x2990:s='return r[12]==0x2009648 && fn9648(r,mem);'
            elif i in (0x9650,0x9680,0x96b4,0x96bc):s=f'x=r[{n}]&{v&255};y=0;'
            elif 0x9658<=i<=0x9670 or 0x9688<=i<=0x9690 or i==0x96b8:s='return 0;'
            elif i==0x9698:s='x=r[3]=r[2]&~3u;y=0;'
            elif i==0x96a8:s='store(mem,r[0],4,r[1]);r[0]+=4;'
            elif i==0x8988:s='r[2]=cp[0x50040];'
            elif i==0x8994:s='cp[0x50040]=r[2];'
            elif i==0x8fc0:s='store(mem,r[0]+r[1],2,r[2]);'
            elif i==0x8060:s='x=r[2]&4;y=0;'
            elif i==0x806c:s='x=r[1]=r[1]&1;y=0;'
            elif i==0x9a08:s='x=r[1]&(r[3]<<(r[0]&31));y=0;'
            elif i in (0x99d4,0x38756c):s='r[1]=r[2]|(r[1]<<(r[4]&31));'
            elif i in (0x99d8,0x387574):s='r[1]=~(r[1]<<(r[4]&31));'
            elif i in (0x943c,0x9478):s=f"r[{n}]=r[{v&15}]*r[{v>>8&15}];"
            elif i==0x980c:s='U old=load(mem,r[1],4);store(mem,r[1],4,r[0]);r[0]=old;'
            elif i in (0x75d4,0x7604):s=f'x=r[{t}]=r[{v&15}];y=0;'
            elif i in (0x7614,0x7594):s='return 0;'
            elif i in (0x899c,0x89a4):s=f'cp[{v&0xf00ef}]=r[0];'
            elif v==0xe12fff1c:s='return r[12]==0x20098ac && fn98ac(r,mem);'
            elif i==0x722c:s='x=r[0]&1;y=0;'
            elif i in [0x7248,0x7260]:s=f'r[{n}]=r[{v&15}]*r[{v>>8&15}]+r[{t}];'
            elif i==0x7270:s='store(mem,r[9],4,r[1]);store(mem,r[9]+4,4,r[12]);store(mem,r[9]+8,4,r[14]);'
            elif i==0x9930:s='x=r[14]=r[0]&15;y=0;'
            else:
                try:s=emit(a,v)
                except ValueError:print(hex(a),hex(v));raise
            if cc!=14:s='if('+conds[cc]+'){'+s+'}'
            lines.append(f'L{i:x}: if(fault||!--budget)return 0; {s} /* {v:08x} */')
        lines.append('return %d;}'%(lo in (0x85f0,0x85f4,0x8608,0x8610,0x8618,0x38f2d4,0x861c,0x38c9f4,0x3a6a50,0x38c9dc,0x38b0dc)))
    lines.append('static int (*const constructors[])(U*,unsigned char*)={'+','.join(f'fn{a:x}' for a in ctors)+'};')
    P('ipc.h').write_text('\n'.join(lines)+'\n')
if __name__=='__main__':build(load(sys.argv[1]).ljust(0x380000,bytes(1))+P(sys.argv[1]).read_bytes()[0xe8400:0x110bf4])
