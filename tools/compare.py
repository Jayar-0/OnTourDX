import zlib
from unicorn.arm_const import UC_ARM_REG_R0,UC_ARM_REG_LR
from translate import *
from unicorn import Uc,UC_ARCH_ARM,UC_MODE_ARM
from unicorn.arm_const import UC_ARM_REG_SP,UC_ARM_REG_PC
import re
cpu=Uc(UC_ARCH_ARM,UC_MODE_ARM)
cpu.mem_map(base,0x800000)
# Run the original autoload loop to preserve its register outputs.
# The old reference started after autoload with all non-stack registers zero.
cpu.mem_map(0x1ff8000,0x8000)
cpu.mem_write(base,load(sys.argv[1]))
cpu.reg_write(UC_ARM_REG_LR,0x20008a0)
cpu.emu_start(0x20009fc,0x2000a50,count=30000)
for resume_at in [0x2000a50,0x20008a0]:
    assert cpu.reg_read(UC_ARM_REG_PC)==0x2000a50
    # No cache simulation. Advance to the next table entry.
    cpu.emu_start(0x2000a68,resume_at,count=30000)
assert cpu.reg_read(UC_ARM_REG_PC)==0x20008a0
cpu.mem_write(0x20e2300,bytes(0x20a8))

cpu.reg_write(UC_ARM_REG_SP,0x27e2f7c)
cpu.emu_start(0x20008fc,0x20085f0,count=500)
assert cpu.reg_read(UC_ARM_REG_PC)==0x20085f0
assert cpu.reg_read(UC_ARM_REG_SP)==0x27e2f6c
rows=re.findall(r'Arena (\d) +([0-9A-F]+) - ([0-9A-F]+)',P(__file__).with_name('checks.txt').read_text())
assert len(rows)==6
for j,l,h in rows:
 for at,value in [(0x27ffda0,l),(0x27ffdc4,h)]:
    assert int.from_bytes(cpu.mem_read(at+int(j)*4,4),'little')==int(value,16)
print('All 12 bounds and stack pointer match ARM reference')
from unicorn import UC_HOOK_MEM_WRITE,UC_HOOK_MEM_READ
from unicorn.arm_const import UC_ARM_REG_CPSR
cpu.mem_map(0x4000000,4096)
cpu.mem_write(0x20e369c,b'\xa5'*128)
cpu.reg_write(UC_ARM_REG_CPSR,0x1f)
cpu.reg_write(UC_ARM_REG_SP,0x27e2f6c)
aux=Uc(UC_ARCH_ARM,UC_MODE_ARM)
aux.mem_map(0x2380000,0x30000)
aux.mem_map(0x4000000,4096)
aux.mem_write(0x2380000,P(sys.argv[1]).read_bytes()[0xe8400:0x110bf4])
def start():
    aux.emu_start(0x23874d8,0x23874f8,count=50)
    assert aux.reg_read(UC_ARM_REG_PC)==0x23874f8
def value7():return aux.mem_read(0x4000181,1)[0]&15
def tick(v):
    aux.mem_write(0x4000180,bytes([v]))
    aux.emu_start(0x23874fc,0x2387518 if v==0 and value7()==0 else 0x23874f8,count=50)
start()
tick(8)
assert value7()==7
tick(0)
assert value7()==7
start()
seq=[]
def reply(cpu,access,address,size,value,data):
    cpu.mem_write(address,bytes([ value7(),0 ]))
def sent(cpu,access,address,size,value,data):
    seq.append(value>>8)
    tick(value>>8)
cpu.hook_add(UC_HOOK_MEM_READ,reply,begin=0x4000180,end=0x4000180)
cpu.hook_add(UC_HOOK_MEM_WRITE,sent,begin=0x4000180,end=0x4000180)
cpu.emu_start(0x20085f0,0x20085f4,count=5000)
assert cpu.reg_read(UC_ARM_REG_PC)==0x20085f4
assert cpu.reg_read(UC_ARM_REG_SP)==0x27e2f6c
assert not cpu.reg_read(UC_ARM_REG_CPSR)&128
assert seq==list(range(8,-1,-1)),seq
assert aux.reg_read(UC_ARM_REG_PC)==0x2387518
assert ''.join(map(str,seq)) in P(__file__).with_name('checks.txt').read_text()
assert cpu.mem_read(0x20e369c,128)==bytes(128)
for a,v in [(0x27e0048,0x2009aa4),(0x4000210,0x40000),(0x4000184,0xc408)]:
 assert int.from_bytes(cpu.mem_read(a,4),'little')==v
print('ARM reference confirmed dual ARM IPC sequence, vector, mask, FIFO write, table and return')
cpu.mem_write(0x27fffc0,b'\xa5'*40)
cpu.mem_write(0x27e0068,b'\xa5'*8)
cpu.emu_start(0x20085f4,0x200899c,count=5000)
assert cpu.reg_read(UC_ARM_REG_PC)==0x200899c
assert cpu.reg_read(UC_ARM_REG_R0)==0x200002b
cpu.emu_start(0x20089a0,0x20089a4,count=50)
assert cpu.reg_read(UC_ARM_REG_PC)==0x20089a4
assert cpu.reg_read(UC_ARM_REG_R0)==0x23e0021
cpu.emu_start(0x20089a8,0x2008608,count=200)
assert cpu.reg_read(UC_ARM_REG_PC)==0x2008608
assert cpu.reg_read(UC_ARM_REG_SP)==0x27e2f6c
for a,v in [(0x27ffff0,127),(0x27ffff4,127),(0x27fffb0,0xffffffff),(0x27fffb4,0xffff0000),(0x4000204,0x880),(0x27e3f7c,0xfddb597d),(0x27e2f80,0x7bf9dd5b),(0x27ffd9c,0x2008a1c),(0x27e3fdc,0x2008a1c)]:
 assert int.from_bytes(cpu.mem_read(a,4),'little')==v,hex(a)
assert cpu.mem_read(0x27fffc0,40)==bytes(40)
assert cpu.mem_read(0x27e0068,8)==bytes(8)
print('Original ARM code confirmed lock, protection inputs, stack markers and handler addresses')
cpu.mem_write(0x20e366c,b'\xa5'*16)
cpu.mem_write(0x40000b0,b'\xff'*12)
cpu.emu_start(0x2008608,0x2008610,count=300)
assert cpu.reg_read(UC_ARM_REG_PC)==0x2008610
assert cpu.reg_read(UC_ARM_REG_SP)==0x27e2f6c
assert cpu.mem_read(0x4000247,1)==bytes([3])
assert cpu.mem_read(0x40000b0,12)==struct.pack('<III',0,0,0x81400001)
assert cpu.mem_read(0x20e366c,16)==bytes(16)
assert cpu.mem_read(0x20e3668,2)==bytes([1,0])
print('RAM selection, DMA configuration and state match')
cpu.mem_write(0x20e3680,bytes([165])*22)
cpu.emu_start(0x2008610,0x2008618,count=4000)
assert cpu.reg_read(UC_ARM_REG_PC)==0x2008618
assert cpu.mem_read(0x20e3680,22)==bytes(22)
for a,v in [(0x20e3360,0x20e342c),(0x20e3494,0x20e336c),(0x20e33dc,32),(0x20e33ac,0x2007fd4),(0x20e34ec,0x7bf9dd5b),(0x20e35b0,0xfddb597d)]:
 assert int.from_bytes(cpu.mem_read(a,4),'little')==v,hex(a)
print('Thread list, context, guard values verified')
aux.mem_map(0x3800000,65536)
aux.mem_map(0x27ff000,4096)
aux.reg_write(UC_ARM_REG_SP,0x380fa00)
from unicorn.arm_const import UC_ARM_REG_LR
aux.reg_write(UC_ARM_REG_LR,0x2387000)
aux.emu_start(0x2386fc0,0x2387000,count=200)
assert aux.reg_read(UC_ARM_REG_PC)==0x2387000
assert aux.mem_read(0x3808c5c,4)==struct.pack('<I',0x37fee58)
cpu.mem_write(0x27fff8c,bytes(aux.mem_read(0x27fff8c,4)))
cpu.emu_start(0x2008618,0x200861c,count=500)
assert cpu.reg_read(UC_ARM_REG_PC)==0x200861c
assert cpu.mem_read(0x27fff88,8)==struct.pack('<II',4096,4096)
assert cpu.mem_read(0x20e36cc,4)==struct.pack('<I',0x2008ec8)
print('Channel 12 registration confirmed for both CPUs')
aux.emu_start(0x238f2d4,0x238f2e0,count=200)
assert aux.reg_read(UC_ARM_REG_PC)==0x238f2e0
assert aux.mem_read(0x3808c60,4)==struct.pack('<I',0x38072ec)
cpu.mem_write(0x27fff8c,bytes(aux.mem_read(0x27fff8c,4)))
cpu.mem_write(0x27ffc30,b'\xff\xff')
cpu.mem_write(0x20e2bec,b'\xef\xbe\xad\xde')
from unicorn.arm_const import UC_ARM_REG_R1,UC_ARM_REG_R2
cpu.emu_start(0x200861c,0x200219c,count=500)
assert cpu.reg_read(UC_ARM_REG_PC)==0x200219c
assert cpu.reg_read(UC_ARM_REG_R2)==0x5000001
cpu.mem_write(cpu.reg_read(UC_ARM_REG_R1),bytes(cpu.mem_read(cpu.reg_read(UC_ARM_REG_R0),4)))
snapshot=cpu.context_save()
original=bytes(cpu.mem_read(base,0x800000))
cpu.mem_write(0x4000300,bytes([1]))
cpu.emu_start(0x2002180,0x2002694,count=5000)
assert cpu.reg_read(UC_ARM_REG_PC)==0x2002694 and cpu.reg_read(UC_ARM_REG_R0)==64
assert cpu.mem_read(0x4000208,2)==bytes([1,0])
cpu.context_restore(snapshot)
cpu.mem_write(base,original)
cpu.mem_write(0x4000300,bytes([0]))
cpu.mem_write(0x4000208,bytes(2))
cpu.emu_start(0x2002180,0x2008988,count=5000)
assert cpu.reg_read(UC_ARM_REG_PC)==0x2008988,hex(cpu.reg_read(UC_ARM_REG_PC))
assert cpu.reg_read(UC_ARM_REG_R0)==0xf000 and cpu.reg_read(UC_ARM_REG_R1)==0x5000
cpu.emu_start(0x2008998,0x2008620,count=100)
assert cpu.reg_read(UC_ARM_REG_PC)==0x2008620
assert cpu.reg_read(UC_ARM_REG_SP)==0x27e2f6c
for a,v in [(0x20e2bec,0x400000),(0x27fffb0,0x7fffffff),(0x20e36d0,0x2002864),(0x20e36e0,0x20028e4),(0x27fff88,0x23000),(0x20e3494,0x20e2ce0),(0x20e2d48,0x20e336c),(0x20e2d44,1),(0x20e2d20,0x200299c),(0x20e2d50,20),(0x20e2d70,0x20e2df0),(0x20e2d74,0x20e31f0)]:
 assert int.from_bytes(cpu.mem_read(a,4),'little')==v,hex(a)
print('Worker context, queue, lock, callback and return checks matched on POSTFLG-clear path')
aux.emu_start(0x238c9f4,0x238ca00,count=200)
assert aux.reg_read(UC_ARM_REG_PC)==0x238ca00
cpu.mem_write(0x27fff8c,bytes(aux.mem_read(0x27fff8c,4)))
header=P(sys.argv[1]).read_bytes()[:352]
cpu.mem_write(0x27ffe00,header)
def until(a,b):
 cpu.emu_start(a,b,count=50000)
 assert cpu.reg_read(UC_ARM_REG_PC)==b,hex(cpu.reg_read(UC_ARM_REG_PC))
until(0x2008620,0x200857c)
for src,dest in [(0x2000e10,0x20e23c4),(0x2001d54,0x20e342c)]:
 until(src,0x20080c8)
 until(0x20080cc,0x2008114)
 assert int.from_bytes(cpu.mem_read(0x20e3360,4),'little')==dest
 until(0x2008118,0x2001d54 if dest==0x20e23c4 else 0x2008100)
assert cpu.reg_read(UC_ARM_REG_LR)==0x2007a30
until(0x2008100,0x2036aa8)
assert cpu.reg_read(UC_ARM_REG_SP)==0x27e2f74
assert cpu.mem_read(0x27ffa80,352)==header
for a,v in [(0x20e2484,0x20e23c4),(0x20e2428,0),(0x20e36c8,0x2001d20),(0x20e36d4,0x2001f2c),(0x20e36bc,0x2012938),(0x27fff8c,0x3100)]:
 assert int.from_bytes(cpu.mem_read(a,4),'little')==v,hex(a)
print('Context switches, header copy, handlers and OS return confirmed')
# Relocate both ARM7 autoload spans before executing the actual channel 5 call.
a7=P(sys.argv[1]).read_bytes()[0xe8400:0x110bf4]
aux.mem_map(0x37f8000,0x8000)
aux.mem_map(0x27e0000,0x18000)
aux.mem_write(0x37f8000,a7[0x1b0:0x10a84])
aux.mem_write(0x27e0000,a7[0x10a84:0x287dc])
aux.emu_start(0x27f5fcc,0x27f5fd8,count=200)
assert aux.reg_read(UC_ARM_REG_PC)==0x27f5fd8
assert aux.mem_read(0x3808c40,4)==struct.pack('<I',0x27f6080)
cpu.mem_write(0x27fff8c,bytes(aux.mem_read(0x27fff8c,4)))

cpu.mem_write(0x1ff8000,load(sys.argv[1])[0xe2300:0xe4340])
cpu.mem_write(0x2380000,a7)
until(0x2036aa8,0x2000900)
assert cpu.reg_read(UC_ARM_REG_SP)==0x27e2f7c
for a,v in [(0x20f0d84,0x2ea820),(0x20f0d88,0x1000),(0x20f0d9c,0x20f57e0),(0x20f0da0,0x20f6448),(0x20e36b0,0x2009cd4),(0x4000210,0x40008)]:
 assert int.from_bytes(cpu.mem_read(a,4),'little')==v,hex(a)
assert cpu.mem_read(0x4000102,2)==bytes([193,0])
for a,size in [(0x20f57e0,0x2ea820),(0x27e0080,4096)]:
 assert zlib.crc32(cpu.mem_read(a,size))=={0x20f57e0:0xca207005,0x27e0080:0x49388887}[a]
 print(hex(a),hex(zlib.crc32(cpu.mem_read(a,size))))
writes=[]
def capture(cpu,access,address,size,value,data):
 if not 0x27e2f00<=address<0x27e3000:
  assert size==4
  writes.append(struct.pack('<II',address,value&0xffffffff))
cap=cpu.hook_add(UC_HOOK_MEM_WRITE,capture)
until(0x2000900,0x208c638)
print('Initializers',len(writes),hex(zlib.crc32(b''.join(writes))))
assert len(writes)==546 and zlib.crc32(b''.join(writes))==0xc0be0c78
