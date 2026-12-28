from pathlib import Path
go=(335,242)
root=[(0,0,2299),(288,69,250)]
def test(m,events):
 p=Path('qa'+m);p.mkdir(exist_ok=True)
 t=1
 with (p/'actions').open('w') as f:
  for x,y,*args in root+events:
   t+=args[0] if args else 400
   print(x,y,args[1] if len(args)>1 else 0,t,file=f)
test('career',[(288,69),go,(228,35,100),go,go,go,go]+[go]*7+[(288,242)]+[(0,0,55,32|v) for v in (1,2,4,8)*4]+[(0,0,300)])
test('duel',[(288,98)]+[go]*4+[(238,242),go,go,(335,242,2200)])
test('practice',[(288,156),go,(288,159),go,(288,106,100),(335,242,1700)])
test('multi',[(235,242,340),(288,110),(288,104),(288,156),(235,242)])
test('quick',[(288,127),go,(335,242,1800),(999,0,40)])
test('guitar',[(288,156),go,(288,92),go,(335,242,1850)])
for i in range(4):test('lesson'+str(i),[(288,186),(288,65+i*37)]+[go]*6)
