from compare import *
cpu.hook_del(cap)
aux.emu_start(0x238c9dc,0x238ca0c,count=300)
cpu.mem_write(0x27fff8c,bytes(aux.mem_read(0x27fff8c,4)))
from unicorn import UC_HOOK_CODE
from collections import defaultdict,Counter
from capstone import *
md=Cs(CS_ARCH_ARM,CS_MODE_ARM)
event=[]
def record(cpu,access,a,n,v,data):
 if not 0x27e2000<=a<0x27e4000:event.append(struct.pack("<III",a,n,v&0xffffffff))
recordHook=cpu.hook_add(UC_HOOK_MEM_WRITE,record)
seen={};edges=defaultdict(set);prev=None
def trace(cpu,a,n,_):
 global prev
 if prev!=None:edges[prev].add(a)
 prev=a
 if a==base+254:
  src,dst,c=[cpu.reg_read(k) for k in (UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2)]
  print("cpuSet",hex(src),hex(dst),hex(c))
  assert c>>24==5
  for j in range(c&0x1fffff):record(cpu,0,dst+4*j,4,int.from_bytes(cpu.mem_read(src,4),"little"),None)
  cpu.mem_write(dst,bytes(cpu.mem_read(src,4))*(c&0x1fffff))
  cpu.reg_write(UC_ARM_REG_PC,cpu.reg_read(UC_ARM_REG_LR));return
 if a not in seen:seen[a]=next(md.disasm(cpu.mem_read(a,n),a))
traceHook=cpu.hook_add(UC_HOOK_CODE,trace)
cpu.ctl_flush_tb()
try:cpu.emu_start(0x208c638,0x2000ba0,count=500000)
except Exception as e:print(e)
assert cpu.reg_read(UC_ARM_REG_PC)==0x2000ba0
edges[prev].add(0x2000ba0)
print('writes',len(event),hex(zlib.crc32(b''.join(event))))
assert len(event)==8946 and zlib.crc32(b''.join(event))==0x8938b004
assert cpu.reg_read(UC_ARM_REG_SP)==0x27e2f78
assert all(a in seen for a in struct.unpack('<138I',cpu.mem_read(0x20b7d40,552))[55:])
print("Reference reached 02000BA0")
