"""Resume the flash service through both writes and their verification replies."""
from path14 import *
delays7=[]
def afterwrite(c,a,n,data):
    assert a==0x37fd2c4
    delay=c.reg_read(UC_ARM_REG_R0)
    ret=c.reg_read(UC_ARM_REG_LR)
    assert (delay,ret)==(5,0x380378c)
    delays7.append((delay,ret))
    c.reg_write(UC_ARM_REG_PC,ret)
aux.hook_add(UC_HOOK_CODE,afterwrite,begin=0x37fd2c4,end=0x37fd2c4)
for i,cmd in enumerate((0x22b,0x26b,0x1ab,0x22b,0x26b)):
    assert bridge.outgoing[-1]==cmd
    bridge.transact()
    print('Save request',hex(cmd),'written',len(backup.written),'ARM7 writes',len(bridge.writes)//12)
    if i!=4:
        run_segment(0x2001e90,0x2008dd0)
        run_segment(0x2008dd0,0x2001e90)
assert backup.written==list(range(512)) and len(delays7)==32
assert zlib.crc32(backup.memory)==0xfc0e85a4
run_segment(0x2001e90,0x2008dd0)
run_segment(0x2008dd0,0x2001ed4)
assert read(0x20e2320)==0 and cpu.reg_read(UC_ARM_REG_R1)==0
assert len(buffer)==1453783*12 and zlib.crc32(buffer)==0xbe9ce194
assert len(bridge.writes)==12381*12 and zlib.crc32(bridge.writes)==0x8d51a6cd
print("Both halves written and verified. ARM9 success at 0x02001ED4.")
path['code']={a:bytes(ins.bytes).hex() for a,ins in seen.items()}
path['edges']={a:sorted(v) for a,v in edges.items()}
path['service']=bridge.export()
P('flow16.json').write_text(json.dumps(path))
