"""Collect control-flow edges and reference checksums from the supported boot path."""
from mainprobe import *
from unicorn import UC_HOOK_BLOCK
from unicorn.arm_const import *
from video import hardware,dmas
import json
from collections import deque
hist=deque(maxlen=12)
capacity=len(rom)//1048576
ID=((capacity-1)<<8)|0xc2
pack=lambda x:struct.pack('<I',x)
def read(a):return int.from_bytes(cpu.mem_read(a,4),'little')
cpu.mem_write(0x27ff800,pack(ID))
cpu.mem_write(0x27ffc00,pack(ID))
aux.emu_start(0x238b0dc,0x238b0e8,count=200)
assert aux.reg_read(UC_ARM_REG_PC)==0x238b0e8
from service import Bridge
from eeprom import Backup
backup=Backup(aux)
assert read(0x20e36c8)==0x2001d20
assert int.from_bytes(aux.mem_read(0x3808c48,4),"little")==0x380360c
bridge=Bridge(cpu,aux)
hardware(cpu)
cpu.hook_del(recordHook);cpu.hook_del(traceHook);cpu.hook_del(cartHook)
buffer=bytearray(b''.join(event))
writefmt=struct.Struct('<III')
def logwrite(cpu,ac,a,n,v,data):
 if not 0x27e2000<=a<0x27e4000:buffer.extend(writefmt.pack(a,n,v&0xffffffff))
cpu.hook_add(UC_HOOK_MEM_WRITE,logwrite)
idcount=0
def cardid(cpu,a,n,_):
 global idcount
 idcount+=1
 cpu.mem_write(0x4100010,pack(ID))
 cpu.mem_write(0x40001a4,pack((read(0x40001a4)|0x800000)&0x7fffffff))
fills=0
delays=0
def delay(cpu,a,n,_):
 global delays
 assert cpu.reg_read(UC_ARM_REG_R0)==1 and cpu.reg_read(UC_ARM_REG_LR)==0x2008e58
 delays+=1
 cpu.reg_write(UC_ARM_REG_PC,cpu.reg_read(UC_ARM_REG_LR))
def fill(cpu,a,n,_):
 global fills
 fills+=1
 src,dst,c=[cpu.reg_read(k) for k in (UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2)]
 assert c>>24==5
 w=read(src)
 for j in range(c&0x1fffff):logwrite(cpu,0,dst+4*j,4,w,None)
 cpu.mem_write(dst,pack(w)*(c&0x1fffff))
 cpu.reg_write(UC_ARM_REG_PC,cpu.reg_read(UC_ARM_REG_LR))
for a,callback in [(0x2001af0,cardid),(0x2001a38,hw),(0x2008954,hw),(0x20000fe,fill),(0x20006a4,delay)]:
 cpu.hook_add(UC_HOOK_CODE,callback,begin=a,end=a)
prev=0x2001aec
visited=set()
checkpoints=[]
def block(cpu,a,size,_):
 global prev
 edges[prev].add(a)
 hist.append(a)
 if a in (0x200ea18,0x2036e50,0x2001dc8) and a not in visited:
  print('checkpoint',hex(a),len(reads),len(buffer)//12,hex(zlib.crc32(buffer)),flush=True)
  checkpoints.append((a,len(reads),len(buffer)//12,zlib.crc32(buffer)))
 if a not in visited:
  visited.add(a)
  if a not in (0x20000fe,0x20006a4):
   assert size>0 and size%4==0,(hex(a),size)
   for i in md.disasm(cpu.mem_read(a,size),a):seen[i.address]=i
 prev=a if a in (0x20000fe,0x20006a4) else a+max(0,size-4)
def run_segment(start,end):
 hook=cpu.hook_add(UC_HOOK_BLOCK,block)
 cpu.ctl_flush_tb()
 try:cpu.emu_start(start,end,count=60000000)
 finally:cpu.hook_del(hook)
 pc=cpu.reg_read(UC_ARM_REG_PC)
 assert pc==end,(hex(pc),[hex(a) for a in hist])
 edges[prev].add(pc)
run_segment(0x2001af0,0x2001e90)
assert zlib.crc32(buffer)==0x14ccdcb3
bridge.handshake()
run_segment(0x2001e90,0x2008dd0)
run_segment(0x2008dd0,0x2001e90)
assert len(buffer)==1447799*12 and zlib.crc32(buffer)==0x5daf564f
bridge.transact()
assert zlib.crc32(bridge.writes[:106*12])==0x724a6dff
run_segment(0x2001e90,0x2008dd0)
run_segment(0x2008dd0,0x2001e90)
bridge.transact()
print("EEPROM",backup.messages,backup.addresses,backup.readbacks,hex(read(0x20e24a0)))
assert bridge.incoming==[0x6b]*3
assert backup.addresses==[0] and read(0x20e24a0)&255==255
assert backup.readbacks==[0,240,0,240,0,240,0,0,255]
print("ARM7 writes",len(bridge.writes)//12,hex(zlib.crc32(bridge.writes)))
assert len(reads)==5156 and all(n==512 for _,n in reads)
assert len(dmas)==4 and idcount==437
sectorcrc=zlib.crc32(b''.join(pack(off)+rom[off:off+n] for off,n in reads))
assert sectorcrc==0xcc6f11ed
print('ROM sector reads',len(reads),'CRC32',hex(sectorcrc),'ID reads',idcount,'initial DMA',len(dmas))
run_segment(0x2001e90,0x2036ba4)
# Both tests start from the same live state before the accessory check.
checkpoint=cpu.context_save()
save_prev=prev
save_used=len(buffer)
save_fifo=len(bridge.outgoing)
save_regions=[(a,bytes(cpu.mem_read(a,n))) for a,n in [
 (0x2000000,0x400000),(0x27e0000,0x4000),(0x27ff000,4096),(0x4000000,8192),
 (0x5000000,2048),(0x7000000,2048),(0x6600000,131072)]]
run_segment(0x2036ba4,0x20070a4)
for frame in range(34):
 assert cpu.reg_read(UC_ARM_REG_PC)==0x20070a4
 if frame in (0,15,17,18,33):
  print('frame',frame,len(buffer)//12,hex(zlib.crc32(buffer)),hex(read(0x400006c)),hex(read(0x400106c)),len(dmas))
 bridge.vblank()
 run_segment(0x20070a4,0x20070a8)
 run_segment(0x20070a8,0x20070a4 if frame<33 else 0x2036ec8)
print('ARM9 at',hex(cpu.reg_read(UC_ARM_REG_PC)),'writes',len(buffer)//12,hex(zlib.crc32(buffer)),'SP',hex(cpu.reg_read(UC_ARM_REG_SP)),'last',hex(prev))
print('delays',delays,'VBlank',read(0x20f0e3c),'fills',fills,'DMA',len(dmas),'messages',list(map(hex,bridge.outgoing)))
print('Translated instruction addresses',len(seen),'main and',len(bridge.opcodes),'service')
for a,n in ((0x6600000,10368),(0x50007e0,32),(0x7000400,1024)):
 print('Video',hex(a),n,hex(zlib.crc32(cpu.mem_read(a,n))))
assert len(buffer)==1458955*12 and zlib.crc32(buffer)==0x6690a012
assert len(bridge.writes)==277*12 and zlib.crc32(bridge.writes)==0x60dc9e4f

cpu.context_restore(checkpoint)
for a,payload in save_regions:cpu.mem_write(a,payload)
del buffer[save_used:]
del bridge.outgoing[save_fifo:]
prev=save_prev
cpu.mem_map(0x8000000,0x20000)
# Synthetic Slot-2 identification with accessory type 25.
cpu.mem_write(0x27ffc30,bytes([255,249])+bytes(10))
cpu.mem_write(0x801fffe,bytes([255,249]))
run_segment(0x2036ba4,0x2036bac)
assert cpu.reg_read(UC_ARM_REG_R0)==1
run_segment(0x2036bac,0x200a2a8)
print("Slot-2 test reached the RTC read")
bridge.clock()
run_segment(0x200a2a8,0x2000bac)
print("Clock callback confirmed. Startup returned to main at 02000BAC.")
run_segment(0x2000bac,0x20070a4)
for f in range(2):
 bridge.vblank()
 run_segment(0x20070a4,0x20070a8)
 run_segment(0x20070a8,0x20070a4 if f==0 else 0x2001e90)
for save_offset in (0,256,0):
 assert read(0x20e232c)==save_offset and bridge.outgoing[-1]==0x1ab
 bridge.transact()
 run_segment(0x2001e90,0x2008dd0)
 run_segment(0x2008dd0,0x2001e90)
print("Next packet",hex(bridge.outgoing[-1]),"frame",read(0x20f0e3c),"SP",hex(cpu.reg_read(UC_ARM_REG_SP)))
print('ARM9 grip writes',len(buffer)//12,hex(zlib.crc32(buffer)),'previous',hex(prev))
print('ARM7 grip writes',len(bridge.writes)//12,hex(zlib.crc32(bridge.writes)))
print('spi addresses',len(backup.addresses),len(backup.messages),'packets',list(map(hex,bridge.outgoing)),list(map(hex,bridge.incoming)))
print('proposed save',hex(zlib.crc32(cpu.mem_read(0x20e24a0,256))),len(dmas),idcount,len(reads),fills,delays)
assert bridge.outgoing[-1]==0x22b and len(bridge.outgoing)==12
assert backup.addresses==[0]+list(range(512))+list(range(256))
assert len(buffer)==1453473*12 and zlib.crc32(buffer)==0x2484c425
assert len(bridge.writes)==3773*12 and zlib.crc32(bridge.writes)==0x33413be4
assert zlib.crc32(cpu.mem_read(0x20e24a0,256))==0x9122deec
print('code',len(seen),len(bridge.opcodes))
path={'code':{a:bytes(i.bytes).hex() for a,i in seen.items()},'edges':{a:sorted(v) for a,v in edges.items()},'end':0x2036ec8,'checks':checkpoints,'service':bridge.export()}
P('flow14.json').write_text(json.dumps(path))
