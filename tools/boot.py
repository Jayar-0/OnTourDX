import zlib
from translate import *
def build(d):
    lines=['#define ARMCRC 0x%xu'%zlib.crc32(d),'static int startup(U*r,unsigned char*mem){U x=0,y=0;']
    for lo,hi in [(0x800,0x8fc),(0x93c,0x958),(0x9f8,0xa70),(0xa74,0xb30),(0xe190,0xe194)]:
        for off in range(lo,hi,4):
            a=base+off;v=word(d,a);cc=v>>28
            if v==0xe12fff1e:
                s='switch(r[14]){'+''.join('case 0x%x:goto L%x;'%(base+i,base+i) for i in [0x818,0x870,0x880,0x890,0x89c,0x8a0,0x8fc])+'default:return 0;}'
            elif v>>25&7==5:
                s=(f'r[14]=0x{a+4:x};' if v&1<<24 else '')+f'goto L{branch(a,v):x};'
            elif v==0xe1dc00b6:s='r[0]=scanline();'
            elif v==0xe58cc208:s='ime=r[12]&1;'
            elif v>>24==0xee:
                key=(v&0xf00ef)
                s=f'r[0]=cp[{key}];' if v&1<<20 else f'cp[{key}]=r[{v>>12&15}];'
            elif v in (0xe121f000,0xe12ff000):s='sp[mode]=r[13]; mode=r[0]&31; r[13]=sp[mode];'
            elif v in (0xe31d0004,0xe31d0000):s='x=r[13]&4;y=0;'
            elif v&0x0f000000==0x04000000:
                t,n=v>>12&15,v>>16&15
                assert v&4095==4 and v&1<<23
                s=(f'r[{t}]=load(mem,r[{n}],4);' if v&1<<20 else f'store(mem,r[{n}],4,r[{t}]);')+f'r[{n}]+=4;'
            else:s=emit(a,v)
            if cc!=14:s='if('+conds[cc]+'){'+s+'}'
            lines.append(f'L{a:x}: if(fault||!--budget)return 0; {s} /* {v:08x} */')
            if off==0x954:lines.append('return 0;')
    lines.append('L20008fc: return !fault;}')
    P('boot.h').write_text('\n'.join(lines)+'\n')
if __name__=='__main__':build(load(sys.argv[1]))
