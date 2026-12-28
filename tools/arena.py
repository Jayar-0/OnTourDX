from translate import *
def build_arena(d):
    blocks=[(0x893c-16,0x8940),(0x8940,0x8954),(0x87a0,0x8864),(0x8884,0x8910),(0x8630,0x8730),(0x85e8,0x85f0),(0x36aa0,0x36aa8),(0x8fc,0x900)]
    starts={base+i for i,j in blocks}
    out=[]
    for lo,hi in blocks:
        out.append('static int fn%x(U*r,unsigned char*mem){U x=0,y=0;'%lo)
        for i in range(lo,hi,4):
            a=base+i;v=word(d,a);cc=v>>28
            if v==0xe92d4008:s='r[13]-=8;store(mem,r[13],4,r[3]);store(mem,r[13]+4,4,r[14]);'
            elif v&0xfffffff==0x8bd8008:s='r[3]=load(mem,r[13],4);r[13]+=8;return !fault;'
            elif v==0x908ff100:
                s='switch(r[0]){'+''.join(f'case {j}:goto L{i+8+4*j:x};' for j in range(7))+'default:return 0;}'
            elif v>>25&7==5:
                t=branch(a,v)
                if v&1<<24:
                    s=f'r[14]=0x{a+4:x};if(!fn{t-base:x}(r,mem))return 0;' if t in starts else 'return 0;'
                else:
                    assert lo<=t-base<hi
                    s=f'goto L{t-base:x};'
            else:s=emit(a,v)
            if cc!=14:s='if('+conds[cc]+'){'+s+'}'
            out.append(f'L{i:x}: if(fault||!--budget)return 0; {s} /* {v:08x} */')
        out.append('return %d;}'%(hi in [0x85f0,0x36aa8,0x900]))
    P('arena.h').write_text('\n'.join(out)+'\n')
if __name__=='__main__':build_arena(load(sys.argv[1]))
