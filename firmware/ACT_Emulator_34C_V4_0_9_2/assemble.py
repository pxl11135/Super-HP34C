import re,pathlib
p=pathlib.Path(__file__).resolve().parent; sy={}; rows=[]
def val(s): return int(s[1:],8) if s.startswith('@') else int(s) if s.isdigit() else sy[s]
for f in ['1820-2162.inc','1820-2162.asm','34c.asm']:
 pc=0; bank=0
 for l in (p/f).read_text().splitlines():
  l=' '.join(l.split(';')[0].split());
  if not l:continue
  m=re.fullmatch(r'(\S+) \.equ (\S+)',l)
  if m: sy[m[1]]=val(m[2]);continue
  if l.startswith('.bank '):bank=int(l.split()[1]);continue
  if l.startswith('.org '):pc=val(l.split()[1])+4096*bank;continue
  if l=='.check':l='.dw @0533'
  if l.startswith('.') and not l.startswith('.dw'):continue
  if ':' in l: a,l=l.split(':',1);sy[a]=pc;l=l.strip()
  if l:rows.append((pc,l));pc+=1
fields='p wp xs x s m w ms'.split()
ops=['0 -> a','0 -> b','a exchange b','a -> b','a exchange c','c -> a','b -> c','b exchange c','0 -> c','a + b -> a','a + c -> a','c + c -> c','a + c -> c','a + 1 -> a','shift left a','c + 1 -> c','a - b -> a','a - c -> c','a - 1 -> a','c - 1 -> c','0 - c -> c','0 - c - 1 -> c','if b = 0','if c = 0','if a >= c','if a >= b','if a # 0','if c # 0','a - c -> a','shift right a','shift right b','shift right c']
fixed={'display off':0o310,'display toggle':0o210,'c exchange m1':0o410,'m1 -> c':0o510,'c exchange m2':0o610,'m2 -> c':0o710,'c -> stack':0o1310,'stack -> a':0o1010,'y -> a':0o1210,'down rotate':0o1110,'f -> a[x]':0o1610,'f exchange a[x]':0o1710,'clear registers':0o10,'keys -> rom address':0o20,'keys -> a':0o120,'a -> rom address':0o220,'reset twf':0o320,'decimal':0o1410,'binary':0o420,'rotate left a':0o520,'return':0o1020,'nop':0,'rom check':0o1460,'bank toggle':0o1060,'hi iam woodstock':0o1760,'clear status':0o110,'p + 1 -> p':0o720,'p - 1 -> p':0o620,'c -> data address':0o1160,'c -> data':0o1360,'data -> c':0o70,'clear data registers':0o1260}
load=[12,8,5,9,1,14,11,2,3,13,6,4,7,10];test=[11,5,3,7,0,10,6,14,1,4,13,12,2,9]
def enc(s):
 s=s.lower(); # symbols case insensitive
 if s.startswith('bank toggle go to '):return 0o1060
 if s in fixed:return fixed[s]
 for pat,fn in [(r'\.dw (\S+)',lambda a:val(a)),(r'jsb (\S+)',lambda a:(val(a)&255)*4+1),(r'(?:if n/c )?go to (\S+)',lambda a:(val(a)&255)*4+3),(r'then go to (\S+)',lambda a:val(a)&1023),(r'delayed rom (\S+)',lambda a:val(a)*64+0o64),(r'select rom (\S+)(?: \(.*\))?',lambda a:val(a)*64+0o40),(r'select rom go to (\S+)',lambda a:(val(a)>>8)*64+0o40),(r'load constant (\S+)',lambda a:val(a)*64+0o30),(r'([01]) -> s (?:key |f )?(\S+)',lambda a,b:val(b)*64+(4 if a=='1' else 12)),(r'if s (?:key |f )?(\S+) ([=#]) ([01])',lambda a,b,c:val(a)*64+(0o24 if (b=='=')==(c=='1') else 0o34)),(r'p <- (\d+)',lambda a:load[int(a)]*64+0o74),(r'if p ([=#]) (\d+)',lambda a,b:test[int(b)]*64+(0o44 if a=='=' else 0o54)),(r'c -> register (\d+)',lambda a:int(a)*64+0o50),(r'register -> c (\d+)',lambda a:int(a)*64+0o70)]:
  m=re.fullmatch(pat,s)
  if m:return fn(*m.groups())
 m=re.search(r'\[(\w+)\]',s)
 if m:
  f=fields.index(m[1]); t=s.replace(m[0],'');
  if t in ops:return ops.index(t)*32+f*4+2
 raise ValueError(s)
fixed.update({"clear regs":0o10,"m1 exchange c":0o410,"m2 exchange c":0o610})
sy={k.lower():v for k,v in sy.items()}; rom={};bad=set()
for a,s in rows:
 try:rom[a]=enc(s)
 except Exception as e:bad.add(str(e))
print(len(rows),len(rom), sorted(bad));
if not bad:
 assert len(rom)==7168
 for start in [0,1024,2048,3072,5120,6144,7168]:
  crc=1023
  for a in range(start,start+1024):
   w=rom[a]
   for i in range(10):
    b=crc&1;crc>>=1
    if b^(w&1):crc^=0x331
    w>>=1
  print('CRC',oct(crc))
 (p/'HP34C_ROM.txt').write_text('\n'.join(f'{a:04o} {rom[a]:04o}' for a in sorted(rom)))
