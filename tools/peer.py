from translate import *
import zlib
def gen(path):
    load(path)
    d=P(path).read_bytes()[0xe8400:0x110bf4]
    start=0x2380000
    code=[f'#define ARM7CRC 0x{zlib.crc32(d):x}u',"""
static U sr[16],peer,posted,finished,retries;
static void step7(U reply){
 U *r=sr,x=0,y=0;
 if(finished){fault=1;return;}
 if(posted)goto L74fc;
 """]
    for i in range(0x74d8,0x7518,4):
        a=start+i;v=struct.unpack_from('<I',d,i)[0];cc=v>>28
        if i==0x74dc:
            assert v==0xe59f805c
            s=f'r[8]=0x{struct.unpack_from("<I",d,i+8+(v&4095))[0]:x};'
        elif i==0x74f0:
            assert v==0xe1c800b0
            s='if(r[8]!=0x4000180){fault=1;return;}peer=(r[0]>>8)&15;posted++;'
        elif i==0x74f8:
            assert branch(a,v)==0x2386fa8
            s='r[14]=0x23874fc;return; /* yield at delay */'
        elif i==0x74fc:
            assert v==0xe1d800b0
            s='r[0]=reply&15;'
        elif v>>25&7==5:s=f'goto L{branch(a,v)-start:x};'
        else:s=emit(a,v)
        if i==0x7508:s+='retries++;'
        if cc!=14:s='if('+conds[cc]+'){'+s+'}'
        code.append(f'L{i:x}: if(!--budget){{fault=1;return;}} {s} /* {v:08x} */')
    code.append('finished=1;}')
    P('peer.h').write_text('\n'.join(code)+'\n')
if __name__=='__main__':gen(sys.argv[1])
