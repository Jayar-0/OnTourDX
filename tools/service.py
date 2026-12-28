"""Direct calls to the registered callbacks and the ARM7 cartridge worker.

Only selected card, clock and VBlank callbacks run. The host schedules
the worker at its wait point. No transaction is sent to a real save chip.
"""
import struct
from collections import defaultdict
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.arm_const import *

def read(c,a):
    return int.from_bytes(c.mem_read(a,4),'little')

class Bridge:
    def __init__(self,cpu,aux):
        self.cpu,self.aux=cpu,aux
        self.opcodes={}
        self.links=defaultdict(set)
        self.starts=set()
        self.stops=set()
        self.writes=bytearray()
        self.incoming=[]
        self.outgoing=[]
        self.aux.mem_map(0x20e2000,4096)
        self.aux.mem_write(0x4000184,bytes([1,129]))
        self.aux.hook_add(UC_HOOK_MEM_WRITE,self.record7)
        self.cpu.hook_add(UC_HOOK_MEM_WRITE,self.sent,begin=0x4000188,end=0x4000188)
        self.run(aux,0x3804140,0x38036c0,0x1f,0x380f000)
        self.worker=aux.reg_read(UC_ARM_REG_R1)
        self.stack=aux.reg_read(UC_ARM_REG_R3)
        assert (self.worker,self.stack)==(0x3804284,0x380aa40)
        self.run(aux,0x38036cc,0x38036d8,0x1f,0x380f000)
        assert read(aux,0x3808c58)==0x38041ac
        assert read(aux,0x27fff8c)==0x3bf0
        self.cpu.mem_write(0x27fff8c,bytes(aux.mem_read(0x27fff8c,4)))

    def record7(self,c,access,a,n,v,_):
        self.writes.extend(struct.pack('<III',a,n,v&((1<<(n*8))-1)))
        if a==0x4000188:self.incoming.append(v)
    def sent(self,c,access,a,n,v,_):
        self.outgoing.append(v)
    def run(self,c,start,end,ps=None,sp=0,packet=None):
        self.starts.add(start)
        self.stops.add(end)
        if ps is not None:
            c.reg_write(UC_ARM_REG_CPSR,ps)
            for j in range(13):c.reg_write(UC_ARM_REG_R0+j,0)
            c.reg_write(UC_ARM_REG_SP,sp)
            c.reg_write(UC_ARM_REG_LR,end)
        if packet is not None:
            for j,v in enumerate((packet&31,packet>>6,(packet>>5)&1)):
                c.reg_write(UC_ARM_REG_R0+j,v)
        prev=None
        def step(c,a,n,_):
            nonlocal prev
            assert n==4
            if prev is not None:self.links[prev].add(a)
            if a not in self.opcodes:self.opcodes[a]=bytes(c.mem_read(a,n)).hex()
            prev=a
        handle=c.hook_add(UC_HOOK_CODE,step)
        c.ctl_flush_tb()
        try:c.emu_start(start,end,count=200000)
        finally:c.hook_del(handle)
        assert c.reg_read(UC_ARM_REG_PC)==end,(hex(start),hex(c.reg_read(UC_ARM_REG_PC)))
        self.links[prev].add(end)
    def deliver(self,word):
        assert word&31==11
        self.run(self.aux,read(self.aux,0x3808c58),0x380fe00,0x92,0x380fa00,word)
    def share(self,src,dst):
        dst.mem_write(0x20e2320,bytes(src.mem_read(0x20e2320,96)))
    def handshake(self):
        assert self.outgoing==[0x83916007,0x2b,0x8388c82b]
        self.share(self.cpu,self.aux)
        self.deliver(self.outgoing[1])
        assert read(self.aux,0x380a428)==1
        self.deliver(self.outgoing[2])
        assert read(self.aux,0x380a420)==0x20e2320
        self.run(self.aux,self.worker,0x38042ec,0x1f,self.stack)
        self.waiting=self.aux.context_save()
        self.share(self.aux,self.cpu)
        assert self.incoming==[0x6b]
        interrupted=self.cpu.context_save()
        self.run(self.cpu,read(self.cpu,0x20e36c8),0x27e3c00,0x92,0x27e3f7c,self.incoming[0])
        self.cpu.context_restore(interrupted)
        assert read(self.cpu,0x20e2494)==7
    def transact(self):
        assert self.outgoing[-1] in (0xab,0x1ab,0x22b,0x26b)
        previous=len(self.incoming)
        self.share(self.cpu,self.aux)
        if self.outgoing[-1] in (0x22b,0x26b):self.aux.mem_write(0x20e24a0,bytes(self.cpu.mem_read(0x20e24a0,256)))
        self.deliver(self.outgoing[-1])
        self.aux.context_restore(self.waiting)
        self.aux.reg_write(UC_ARM_REG_LR,0x38042f0)
        self.run(self.aux,0x38042f0,0x38042ec)
        self.waiting=self.aux.context_save()
        self.share(self.aux,self.cpu)
        if self.outgoing[-1]==0x1ab:
            addr=read(self.cpu,0x20e2330)
            n=read(self.cpu,0x20e2334)
            assert addr==0x20e24a0 and n in (1,256)
            self.cpu.mem_write(addr,bytes(self.aux.mem_read(addr,n)))
        assert len(self.incoming)==previous+1 and self.incoming[-1]==0x6b
        interrupted=self.cpu.context_save()
        self.run(self.cpu,read(self.cpu,0x20e36c8),0x27e3c00,0x92,0x27e3f7c,self.incoming[-1])
        self.cpu.context_restore(interrupted)
    def clock(self):
        # The clock stands still at 12:34:56. Run the original channel 5
        # reply encoder and ARM9 callback, with a fixed clock as the device.
        assert self.outgoing[-1]==0x48005
        command=(self.outgoing[-1]>>14)&127
        assert command==0x12
        dest=read(self.cpu,0x20e3728)
        self.cpu.mem_write(0x27ffdec,bytes((0x12,0x34,0x56,0)))
        self.run(self.aux,0x27f61c4,0x380fe00,0x1f,0x380f000,command)
        assert self.incoming[-1]==0x248005
        interrupted=self.cpu.context_save()
        self.run(self.cpu,read(self.cpu,0x20e36b0),0x27e3c00,0x92,0x27e3f7c,self.incoming[-1])
        self.cpu.context_restore(interrupted)
        assert [read(self.cpu,dest+4*i) for i in range(3)]==[12,34,56]
    def vblank(self):
        assert read(self.cpu,0x27e0000)==0x2026138
        assert read(self.cpu,0x4000208)&1 and read(self.cpu,0x4000210)&1 and read(self.cpu,0x4000004)&8
        interrupted=self.cpu.context_save()
        self.run(self.cpu,read(self.cpu,0x27e0000),0x27e3c00,0x92,0x27e3f7c)
        self.cpu.context_restore(interrupted)
        assert read(self.cpu,0x27e3ff8)&1
    def export(self):
        return dict(code=self.opcodes,edges={a:sorted(v) for a,v in self.links.items()},starts=sorted(self.starts),stops=sorted(self.stops))
