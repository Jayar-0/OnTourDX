"""512-byte save memory. Writes are local to this reference run."""
import struct
from unicorn import UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_MEM_WRITE
class Backup:
    def __init__(self,c):
        self.memory=bytearray([255])*512
        self.control=0
        self.response=0
        self.current=[]
        self.messages=[]
        self.readbacks=[]
        self.addresses=[]
        self.writable=False
        self.written=[]
        c.hook_add(UC_HOOK_MEM_READ|UC_HOOK_MEM_WRITE,self.bus,begin=0x40001a0,end=0x40001a3)
    def bus(self,c,access,a,n,v,_):
        assert n==2
        if a==0x40001a0:
            if access==UC_MEM_WRITE:self.control=v&0xffff
            return
        assert a==0x40001a2
        if access!=UC_MEM_WRITE:
            c.mem_write(a,struct.pack('<H',self.response))
            self.readbacks.append(self.response)
            return
        assert self.control&0xa000==0xa000
        self.current.append(v&255)
        cmd=self.current[0]
        assert cmd in (3,11,5,6,2,10,4),self.current
        self.response=0
        if cmd==5 and len(self.current)>1:self.response=0xf0+2*self.writable
        if cmd in (2,10,3,11) and len(self.current)>2:
            pos=(((cmd&8)<<5)+self.current[1]+len(self.current)-3)%512
            if cmd&1:
                self.addresses.append(pos)
                self.response=self.memory[pos]
            else:
                assert self.writable
                self.memory[pos]=v&255
                self.written.append(pos)
        if not self.control&64:
            if cmd==6:self.writable=True
            if cmd in (2,10,4):self.writable=False
            self.messages.append(bytes(self.current))
            self.current=[]
