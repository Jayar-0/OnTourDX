from probe import *
seen.clear();edges.clear();event.clear()
cpu.ctl_flush_tb()
state=cpu.reg_read(UC_ARM_REG_CPSR)
cpu.reg_write(UC_ARM_REG_CPSR,(state&~31)|19)
cpu.reg_write(UC_ARM_REG_SP,0x27e3fc0)
cpu.reg_write(UC_ARM_REG_CPSR,state)
rom=P(sys.argv[1]).read_bytes()
cpu.mem_map(0x4100000,4096)
reads=[]
def hw(cpu,a,n,_):
 if a==0x2008954:cpu.reg_write(UC_ARM_REG_R0,0x27e000a);cpu.reg_write(UC_ARM_REG_PC,a+4)
 if a==0x2001a38:
  status=int.from_bytes(cpu.mem_read(0x40001a4,4),'little')
  off=int.from_bytes(cpu.mem_read(0x40001a9,4),'big')
  if not reads or reads[-1][1]==512:reads.append([off,0])
  pos=off+reads[-1][1]
  cpu.mem_write(0x4100010,rom[pos:pos+4])
  cpu.mem_write(0x40001a4,struct.pack('<I',status|0x80800000 if reads[-1][1]<508 else (status|0x800000)&0x7fffffff))
  reads[-1][1]+=4
cartHook=cpu.hook_add(UC_HOOK_CODE,hw)
try:cpu.emu_start(0x2000ba0,0x2001af0,count=160000)
except Exception as e: print(e)
assert cpu.reg_read(UC_ARM_REG_PC)==0x2001af0
assert reads==[[0x110e00,512]]
assert cpu.mem_read(0x20e29e0,512)==rom[0x110e00:0x111000]
edges[0x2001aec].add(0x2001af0)
print("Main writes",len(event),hex(zlib.crc32(b''.join(event))))
assert len(event)==438 and zlib.crc32(b"".join(event))==0xbc5beafe
