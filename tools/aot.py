"""Static YGHE ARM9 to AMD64 compiler. Direct jumps within the code image.
   Returns and virtual calls use native entry offsets. No runtime decoder."""
from translate import load
from pathlib import Path
import struct,sys
rom=load(sys.argv[1])
lo=0x1ff8000
hi=0x2094000
code=rom[0xe2300:0xe4340]+bytes(0x8000-0x2040)+rom[:hi-0x2000000]
F=open('engine.s','w',buffering=1<<20)
def emit(*a):F.write('\n'.join(a)+'\n')
def label(x):return '.Lb%x'%x
def M(i):return 'DWORD PTR [r12+%d]'%(4*i)
def D(i):return 'BYTE PTR [r12+%d]'%(64+i)
def R(i):return str(pc+8) if i==15 else M(i)
def mov(dst,v):return 'mov %s,%s'%(dst,v)
def L(i):return label(i) if lo<=i<hi else '.Lbad'
def go(i):
 if i<=pc:emit('dec r15d',f'jnz {L(i)}',mov('eax',i),'jmp .Lend')
 else:emit('jmp '+L(i))
def jump():emit('jmp .Lindirect')
def special(k):emit(mov('edx',k),mov('eax',pc),'jmp .Lexit')
def shift(v,fl=False):
 m=v&15;reg=v&16;typ=v>>5&3;amt=v>>7&31
 emit(mov('edx',R(m)))
 if not reg and amt==0 and typ==0:return
 if reg:
  emit(mov('ecx',R(v>>8&15)), 'and ecx,255')
  if typ!=3:emit('cmp ecx,32','jb 5f','mov ecx,32','jne 6f','jmp 5f','6: inc ecx','5:')
  emit('call '+['lsl','lsr','asr32','ror32'][typ]+('S' if fl else 'N'),mov('edx','eax'))
  return
 if amt==0 and typ==3:emit('bt DWORD PTR [r12+66],0','rcr edx,1')
 elif amt==0:emit(('sar' if typ==2 else 'shr')+' edx,31',('sar' if typ==2 else 'shr')+' edx,1')
 else:emit(['shl','shr','sar','ror'][typ]+' edx,'+str(amt))
 if fl:emit('setc '+D(2))
def nz():emit('sets '+D(0),'setz '+D(1))
def cond(cc):
 if cc==14:return
 if cc<=7:emit('cmp '+D([1,2,0,3][cc>>1])+',0',('jne' if cc&1 else 'je')+' 9f')
 if cc in (8,9):emit('mov al,'+D(2),'cmp al,'+D(1),('jg' if cc==9 else 'jle')+' 9f')
 if cc>=10:
  emit('mov al,'+D(0),'xor al,'+D(3))
  if cc>=12:emit('or al,'+D(1))
  emit(('je' if cc&1 else 'jne')+' 9f')
def inst(v):
 n=v>>16&15;t=v>>12&15;m=v&15;s=v>>8&15
 op=v>>21&15;f=(v>>20)&1;grp=v>>25&7
 if v>>28==15:return special(1)
 if grp==5:
  to=pc+8+(((v&0xffffff)^0x800000)-0x800000)*4
  if v&1<<24:emit(mov(M(14),pc+4))
  if not lo<=to<hi:return special(1)
  return go(to)
 if v&0xffffff0 in (0x12fff10,0x12fff30):
  emit(mov('eax',R(m)))
  if v&32:emit(mov(M(14),pc+4))
  return jump()
 if grp==4:
  li=[i for i in range(16) if v>>i&1]
  if not li:return special(1)
  sign=1 if v&1<<23 else -1
  emit(mov('r14d',R(n)))
  if v&1<<21:
   if n==15:return special(1)
   emit('add '+M(n)+','+str(sign*len(li)*4))
  off=(0 if sign>0 else -4*len(li))+(4 if bool(v&1<<24)==(sign>0) else 0)
  for i in li:
   emit('lea ecx,[r14%+d]'%off)
   if f:
    emit('call read4')
    if i==15:jump()
    else:emit(mov(M(i),'eax'))
   else:emit(mov('edx',R(i)),'call write4')
   off+=4
  return
 if v&0xfff0ff0==0x16f0f10:
  emit(mov('edx',R(m)),'bsr eax,edx','jnz 4f','mov eax,-1','4: neg eax','add eax,31',mov(M(t),'eax'));return
 if v&0xfb00ff0==0x1000090:
  width=1 if v&1<<22 else 4
  emit(mov('ecx',R(n)),f'call read{width}',mov('r14d','eax'),mov('ecx',R(n)),mov('edx',R(m)),f'call write{width}',mov(M(t),'r14d'));return
 if v&0xfc000f0==0x90:
  emit(mov('eax',R(m)),'imul eax,'+R(s))
  if v&1<<21:emit('add eax,'+R(t))
  if f:emit('test eax,eax');nz()
  emit(mov(M(n),'eax'));return
 if v&0xf8000f0==0x800090:
  emit(mov('eax',R(m)),mov('ecx',R(s)),('imul' if v&1<<22 else 'mul')+' ecx')
  if v&1<<21:emit('add eax,'+R(t),'adc edx,'+R(n))
  if f:emit('test edx,edx','sets '+D(0),'mov ecx,eax','or ecx,edx','setz '+D(1))
  emit(mov(M(t),'eax'),mov(M(n),'edx'));return
 if grp==0 and (v&0xf900090)==0x1000080:
  high=bool(v&64);h=bool(v&32)
  emit(mov('eax',R(m)),mov('edx',R(s)))
  if high:emit('sar edx,16')
  else:emit('movsx edx,dx')
  if op==9:
   emit('imul edx','shrd eax,edx,16')
   if not h:emit('add eax,'+R(t))
  elif op in [8,11]:
   emit('sar eax,16' if h else 'movsx eax,ax','imul eax,edx')
   if op==8:emit('add eax,'+R(t))
  else:return special(1)
  emit(mov(M(n),'eax'));return
 if grp in (2,3) or (grp==0 and v&0x90==0x90):
  extra=grp==0
  if extra:
   typ=(v>>5)&3
   if not typ or (not f and typ!=1):return special(1)
   w=1 if typ==2 else 2
   offset=str(((v>>4)&240)+m) if v&1<<22 else R(m)
  else:
   w=1 if v&1<<22 else 4
   if grp==3:
    if v&16:return special(1)
    shift(v);offset='edx'
   else:offset=str(v&4095)
  emit(mov('ecx',R(n)))
  pre=v&1<<24
  if not pre:emit('mov r14d,ecx')
  if offset!='0':emit(('add' if v&1<<23 else 'sub')+' ecx,'+offset)
  if (not pre or v&1<<21) and n!=15:emit(mov(M(n),'ecx'))
  if not pre:emit('mov ecx,r14d')
  if f:
   emit('call read%d'%w)
   if extra and typ>1:emit('movsx eax,'+('al' if w==1 else 'ax'))
   if t==15:jump()
   else:emit(mov(M(t),'eax'))
  else:emit(mov('edx',R(t)),f'call write{w}')
  return
 if grp>=6:
  if (v&0xfff00ff)==0xe070f15 or (v&0xf100f10)==0xe000f10:
   if v&0xfff0fff==0xe070f90:return special(2)
   return
  if v&0xf100f10==0xe100f10:
   emit(mov(M(t),0x27e000a if v&0xf000f==0x90001 else 0));return
  return special(1)
 if 8<=op<=11 and not f:
  if v&0xfbf0fff==0x10f0000:emit('call getPS',mov(M(t),'eax'));return
  if v&0xfb0fff0==0x120f000:
   emit(mov('ecx',R(m)),mov('edx',n),'call setPS');return
  if v&0xfb0f000==0x320f000:
   rot=s*2;u=v&255
   emit(mov('ecx',((u>>rot)|(u<<(32-rot)))&0xffffffff),mov('edx',n),'call setPS');return
  return special(1)
 logic=op in (0,1,8,9,12,13,14,15)
 if grp==1:
  rot=s*2;u=v&255;b=((u>>rot)|(u<<(32-rot)))&0xffffffff
  emit(mov('edx',b))
  if logic and f and rot:emit(mov(D(2),b>>31))
 else:shift(v,f and logic)
 if op in (13,15):emit('mov eax,edx')
 else:emit(mov('eax',R(n)))
 if op in (3,7):emit('xchg eax,edx')
 if op in (5,6,7):emit('bt DWORD PTR [r12+66],0')
 if op in (6,7):emit('cmc')
 if op==14:emit('not edx')
 if op==15:emit('not eax')
 if op not in (13,15):emit(['and','xor','sub','sub','add','adc','sbb','sbb','and','xor','sub','add','or','','and',''][op]+' eax,edx')
 if f:
  if logic:emit('test eax,eax')
  else:emit(('setc ' if op in (4,5,11) else 'setnc ')+D(2),'seto '+D(3))
  nz()
 if op not in (8,9,10,11):
  if t==15:jump()
  else:emit(mov(M(t),'eax'))
emit('''.intel_syntax noprefix
.text
.globl execute
execute:
 push r12
 push r13
 push r14
 push r15
 sub rsp,40
 mov r12,rcx
 mov r15d,r8d
 lea r13,[rip+.Ltable]
 mov eax,edx
 jmp .Llookup
.Lindirect:
 dec r15d
 jz .Lend
.Llookup:
 mov ecx,eax
 sub ecx,0x1ff8000
 cmp ecx,0x9c000
 jae .Lbad
 test ecx,3
 jnz .Lbad
 movsxd rcx,DWORD PTR [r13+rcx]
 add rcx,r13
 jmp rcx
.Lbad:
 mov edx,1
 jmp .Lexit
.Lend:
 xor edx,edx
.Lexit:
 mov DWORD PTR [r12+60],eax
 mov eax,edx
 add rsp,40
 pop r15
 pop r14
 pop r13
 pop r12
 ret
.p2align 4
.Ltable:''')
hooks=[0x20000fe,0x20006a4,0x20070a4,0x20080e4,0x2008130,0x2008134,0x2008138,0x2008144,0x2000c00,0x2000bd0,0x2000bec]
for pc in range(lo,hi,4):emit('.long '+label(pc)+'-.Ltable')
for pc in range(lo,hi,4):
 v=struct.unpack_from('<I',code,pc-lo)[0]
 emit(label(pc)+':')
 # Feed PC Select into the Star Power input check. Charge, touch,
 # activation, depletion and scoring remain in the game.
 if pc==0x204a3f0:
  assert v==0xe59f00bc
  special(3);continue
 if pc in hooks:
  emit('cmp '+M(18)+','+str(pc),'je 7f')
  special(3);emit('7: '+mov(M(18),0))
 if 0x1ffa040<=pc<0x2000000:special(1);continue
 if pc%64==0:emit(mov(M(15),pc))
 if v>>28!=15:cond(v>>28)
 inst(v)
 if v>>28<14:emit('9:')
emit(mov('eax',hi),'jmp .Lbad')
F.close()
