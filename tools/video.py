import struct
from collections import Counter
from unicorn import UC_HOOK_MEM_WRITE,UC_HOOK_MEM_READ
pack=lambda x:struct.pack('<I',x)
dmas=[]
def hardware(cpu):
 for a,n in [(0x4001000,4096),(0x5000000,4096),(0x6000000,0xb00000),(0x7000000,4096)]:
  cpu.mem_map(a,n)
 def get(a):return int.from_bytes(cpu.mem_read(a,4),'little')
 def dma(cpu,access,a,n,v,data):
  if a in (0x40000b8,0x40000c4,0x40000d0,0x40000dc) and n==4 and v&0x80000000:
   src=get(a-8);dst=get(a-4)
   size=4 if v>>26&1 else 2
   count=v&0x1fffff
   dmas.append((src,dst,v))
   if v>>27&7 or not count:raise ValueError(("delayed DMA",dmas[-1]))
   sm=(v>>23)&3;dm=(v>>21)&3
   if dm==0 and sm in (0,2):
    payload=cpu.mem_read(src,size*(1 if sm else count))
    cpu.mem_write(dst,bytes(payload)*(count if sm else 1))
   else:raise ValueError(('DMA mode',sm,dm))
 def rd(cpu,access,a,n,v,data):
  if a==0x4000184:cpu.mem_write(a,bytes([1,129]))
  if a in (0x40000b8,0x40000c4,0x40000d0,0x40000dc) and n==4 and get(a)>>31:
   cpu.mem_write(a,pack(get(a)&0x7fffffff))
 cpu.hook_add(UC_HOOK_MEM_READ,rd,begin=0x40000b0,end=0x4000185)
 cpu.hook_add(UC_HOOK_MEM_WRITE,dma,begin=0x40000b0,end=0x4000185)
