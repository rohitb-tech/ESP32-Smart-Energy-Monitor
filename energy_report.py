"""Run python energy_report.py in a folder with two current-*.csv exports.
Alternatively pass two CSV paths. Requires matplotlib. Writes Energy-Report.pdf.
"""
from pathlib import Path
import csv, sys
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.backends.backend_pdf import PdfPages
from matplotlib.ticker import MaxNLocator,ScalarFormatter

def read(path):
    with path.open(encoding='utf-8-sig') as f:
        rows=list(csv.DictReader(f))
    if len(rows)<2 or any(r['source']!='demo' for r in rows):
        raise ValueError('Use two dashboard demo exports with at least two rows each.')
    t=[int(r['seconds'])-int(rows[0]['seconds']) for r in rows]
    dt=[b-a for a,b in zip(t,t[1:])]
    if min(dt)<0 or t[-1]<=0: raise ValueError('Check sample order')
    v,a,w,e=[[float(r[k]) for r in rows] for k in ('V','A','W','Wh')]
    assert max(abs(x*y-z) for x,y,z in zip(v,a,w))<1e-6
    delta=e[-1]-e[0]
    est=sum(x*y for x,y in zip(w[1:],dt))/3600
    if abs(est-delta)>1e-7: raise ValueError('Unexpected energy integration method')
    large=[(l,r) for l,r in zip(t,t[1:]) if r-l>2]
    share=sum(y*x/3600 for y,x in zip(w[1:],dt) if x>2)
    values=[len(rows),f'{t[-1]} s',f'{sum(w)/len(w):.5f} W',f'{max(w):.5f} W',
            f'{delta*1000:.4f} mWh',f'{delta*3600/t[-1]:.5f} W',f'{max(dt)} s',
            len(large),f'{share/delta:.1%}' if delta else 'n/a']
    return path.name,t,[v,[x*1000 for x in a],w,[(x-e[0])*1000 for x in e]],large,values

paths=list(map(Path,sys.argv[1:])) or sorted(Path.cwd().glob('current-*.csv'),reverse=True)[:2]
if len(paths)!=2: sys.exit('Supply two current-*.csv paths or place both files here.')
runs=sorted(map(read,paths),key=lambda x:x[1][-1])
ink='#123445'; teal='#007968'; muted='#486575'; blue='#265ea2'
colors=[teal,blue]
def page(n,title,sub):
    f=plt.figure(figsize=(8.27,11.69))
    def txt(x,y,s,size=11,c=ink,b=False,**kwargs):
        f.text(x,y,str(s),fontsize=size,color=c,weight='bold' if b else 'normal',**kwargs)
    txt(.08,.946,'ESP32    /    SMART ENERGY MONITOR                                      DEMO DATA',10,teal,True)
    txt(.08,.892,title,22,ink,True)
    txt(.08,.856,sub,10,muted)
    txt(.08,.038,'ECE   /   Simulated DC load     •     No physical sensor measurements',9,muted)
    txt(.88,.038,f'{n} / 3',9,muted)
    return f,txt

with PdfPages('Energy-Report.pdf') as pdf:
    f,txt=page(1,'Energy across two sessions','Rohit Bhattacharya   /   Dashboard export analysis   /   Ordered by elapsed time')
    labels=['Samples','Elapsed time','Mean of sampled power','Peak sampled power','Energy change','Energy / elapsed time','Longest sample interval','Intervals over 2 seconds','Energy in those intervals']
    for i,lab in enumerate(['Metric']+labels):
        y=.788-i*.044
        f.add_artist(plt.Rectangle((.075,y-.014),.85,.044,transform=f.transFigure,color=ink if not i else ('#eff5f6' if i%2 else 'white'),zorder=-1))
        txt(.092,y,lab,10,'white' if not i else ink,i in (0,5))
        for j,run in enumerate(runs):
            txt(.666+.238*j,y,run[4][i-1] if i else 'Session '+('AB'[j]),10,'white' if not i else colors[j],True,ha='right')
    txt(.08,.329,'How to read the results',14,teal,True)
    txt(.08,.298,'The sample mean gives each row equal weight. Energy uses elapsed time instead.\nFor each interval the demo applies the power at its end to the entire interval.\nBoth exported energy totals match this calculation to within 0.0000001 Wh.',10,linespacing=1.55,va='top')
    txt(.08,.213,'Long gaps increase uncertainty. The shaded bands on the following pages mark\nintervals over two seconds. Values inside those gaps were not recorded. The demo\nalso includes synthetic startup history, so elapsed time includes that history.',10,linespacing=1.55,va='top')
    for j,run in enumerate(runs):txt(.08,.108-.025*j,'AB'[j]+'   /   '+run[0],9,colors[j],True)
    pdf.savefig(f);plt.close(f)
    for j,(name,t,series,gaps,values) in enumerate(runs):
        f,txt=page(j+2,'Session '+ 'AB'[j]+'   /   '+str(t[-1])+' seconds',name+'    •    '+str(len(t))+' samples    •    Shading marks gaps over 2 s')
        for i,(label,data) in enumerate(zip(['Load voltage (V)','Current (mA)','Power (W)','Energy since first sample (mWh)'],series)):
            ax=f.add_axes([.16,.686-i*.195,.755,.123])
            for a,b in gaps:ax.axvspan(a,b,color='#fce7ca',lw=0)
            xx=[];yy=[]
            for k,x in enumerate(t):
                if k and x-t[k-1]>2:xx.append(float('nan'));yy.append(float('nan'))
                xx.append(x);yy.append(data[k])
            ax.plot(xx,yy,color=colors[j],lw=1.25,marker='.',markersize=3)
            ax.set_title(label,loc='left',fontsize=10,color=ink,weight='bold')
            ax.set_xlim(0,t[-1]);ax.yaxis.set_major_locator(MaxNLocator(4))
            ax.yaxis.set_major_formatter(ScalarFormatter(useOffset=False))
            ax.grid(axis='y',color='#dae6e9');ax.tick_params(colors=muted,labelsize=8,length=0,pad=5)
            for s in ax.spines.values():s.set_visible(False)
        ax.set_xlabel('Elapsed time (seconds)',fontsize=9,color=muted)
        pdf.savefig(f);plt.close(f)
print('Saved Energy-Report.pdf')
