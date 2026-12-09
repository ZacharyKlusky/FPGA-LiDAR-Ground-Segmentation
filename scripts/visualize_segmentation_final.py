from pathlib import Path
import argparse
import numpy as np
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
from mpl_toolkits.axes_grid1.inset_locator import inset_axes

ROOT = Path(__file__).resolve().parent
parser = argparse.ArgumentParser(description='Plot validated V3 CPU predictions')
parser.add_argument('--frames', nargs='+', help='Optional frame IDs, e.g. 000004')
parser.add_argument('--data-dir', type=Path, default=ROOT/'data',
                    help='Directory containing exported prediction CSVs')
parser.add_argument('--output-dir', type=Path, default=ROOT/'figures_final',
                    help='Directory for generated figures')
args = parser.parse_args()
files = sorted(args.data_dir.glob('*.csv'))
if args.frames:
    files = [p for p in files if p.stem in args.frames]
if not files:
    raise SystemExit(f'No matching CSV files in {args.data_dir}')
G,N,FP,FN,I = '#239b56','#536b85','#dc2626','#f59e0b','#cbd5e1'
plt.rcParams.update({'font.size':10,'figure.facecolor':'white','savefig.facecolor':'white'})
def handles(colors, labels):
    return [Line2D([],[],marker='o',linestyle='none',markerfacecolor=c,markeredgecolor='none',label=l,markersize=6) for c,l in zip(colors,labels)]
seg=handles([G,N,I],['Ground','Non-ground','Ignored'])
err=handles(['#c4cbd2',FP,FN,I],['Correct','False positive','False negative','Ignored'])
def save(fig,path):
    fig.savefig(path,dpi=250)
    plt.close(fig)
for path in files:
    d=np.genfromtxt(path,delimiter=',',names=True)
    x,y,z,t,p=[d[k] for k in ['x','y','z','truth','prediction']]
    tp=(t==1)&(p==1); tn=(t==0)&(p==0); fp=(t==0)&(p==1); fn=(t==1)&(p==0); ig=t==-1
    acc=100*(tp.sum()+tn.sum())/(~ig).sum()
    truth=np.where(t==1,G,N); truth[ig]=I
    pred=np.where(p==1,G,N); pred[ig]=I
    folder=args.output_dir/path.stem; folder.mkdir(parents=True,exist_ok=True)
    xy=(abs(x)<=50)&(abs(y)<=50)
    idx=np.flatnonzero(xy); idx=idx[np.argsort(z[idx])]
    def top(ax,kind):
        ax.set(xlim=(-50,50),ylim=(-50,50),xlabel='X (m)',ylabel='Y (m)')
        ax.set_aspect('equal'); ax.set_facecolor('#f8fafc'); ax.grid(alpha=.15); ax.set_axisbelow(True)
        if kind==0:
            a=ax.scatter(x[idx],y[idx],c=z[idx],s=.8,cmap='viridis',vmin=-3,vmax=5,linewidths=0)
            cax=inset_axes(ax,width='3%',height='33%',loc='lower right',borderpad=1.5)
            ax.figure.colorbar(a,cax=cax,ticks=[-3,0,5],label='Z (m)')
        elif kind in (1,2):
            ax.scatter(x[idx],y[idx],c=(truth if kind==1 else pred)[idx],s=.8,linewidths=0)
        else:
            for m,c,s in [(tp|tn,'#c4cbd2',.6),(ig,I,.5),(fp,FP,2),(fn,FN,2)]:
                j=idx[m[idx]]; ax.scatter(x[j],y[j],c=c,s=s,linewidths=0)
        ax.set_title(['Raw point cloud','SemanticKITTI ground truth','V3 CPU prediction','Classification errors'][kind],fontweight='bold')
    fig,axes=plt.subplots(2,2,figsize=(11,11)); fig.subplots_adjust(left=.08,right=.96,bottom=.09,top=.89,wspace=.23,hspace=.27)
    for k,ax in enumerate(axes.flat): top(ax,k)
    fig.suptitle(f'LiDAR ground segmentation | Frame {path.stem}\nFull-scan accuracy: {acc:.3f}% | {len(d):,} points | XY crop ±50 m',fontsize=15,fontweight='bold',y=.97)
    fig.legend(handles=seg,loc='lower left',bbox_to_anchor=(.07,.015),ncol=3,frameon=False)
    fig.legend(handles=err,loc='lower right',bbox_to_anchor=(.98,.015),ncol=2,frameon=False)
    save(fig,folder/'segmentation_comparison.png')
    keep=(abs(x)<=30)&(abs(y)<=30)&(z>=-5)&(z<=15)
    def view(ax,title,mask,colors):
        j=np.flatnonzero(keep&mask)
        ax.scatter(x[j],y[j],z[j],c=colors[j] if isinstance(colors,np.ndarray) else colors,s=.9,linewidths=0,depthshade=False)
        ax.set(title=title,xlim=(-30,30),ylim=(-30,30),zlim=(-5,15),xlabel='X (m)',ylabel='Y (m)')
        ax.set_xticks([-30,0,30]); ax.set_yticks([-30,0,30]); ax.set_zticks([-5,5,15]); ax.set_box_aspect((60,60,30)); ax.view_init(elev=24,azim=-60); ax.set_proj_type('ortho')
    allpts=np.ones(len(d),dtype=bool)
    for removal in (False,True):
        fig=plt.figure(figsize=(16,6)); fig.subplots_adjust(left=.02,right=.95,top=.82,bottom=.13,wspace=.12)
        axes=[fig.add_subplot(1,3,k+1,projection='3d') for k in range(3)]
        if removal:
            view(axes[0],'Original point cloud',allpts,N)
            view(axes[1],'Extracted ground',p==1,G)
            view(axes[2],'Remaining non-ground',p==0,N)
            subtitle='All predicted labels included, including unscored points'
            name='ground_removal.png'
        else:
            view(axes[0],'Ground truth',allpts,truth)
            view(axes[1],'V3 CPU prediction',allpts,pred)
            colors=np.full(len(d),'#c4cbd2'); colors[ig]=I; colors[fp]=FP; colors[fn]=FN
            view(axes[2],'Classification errors',allpts,colors)
            fig.legend(handles=seg+err[:3],loc='lower center',ncol=6,frameon=False)
            subtitle=f'Full-scan accuracy: {acc:.3f}%'
            name='segmentation_perspective.png'
        fig.suptitle(f'Frame {path.stem} | {subtitle}\nXY crop ±30 m | Z: -5 to 15 m | Vertical scale exaggerated 1.5×',fontsize=14,fontweight='bold',y=.97)
        save(fig,folder/name)
    print(f'{path.stem}: {acc:.3f}% | 3 final figures saved',flush=True)
