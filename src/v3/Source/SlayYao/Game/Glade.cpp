#include "Hollow.h"
namespace valley {
void Basin::upperTrail(){
    // Cut a gently rolling shelf into the bank. Preserve the stream bed and the main route.
    std::vector<Prop> keep=std::move(prop);prop.clear();
    for(auto& list:cells)list.clear();
    for(auto& s:grid)s.shade=1.f;
    for(auto& a:keep)a.z-=z(a.pos);
    const double entry=z(glade(0.)),exitHeight=z(glade(12.));
    for(int i=-44;i<8;++i)for(int j=-48;j<0;++j){
        const V p{double(i),double(j)};
        const double direct=std::abs(roadDist(p)),bank=bankDist(p);
        if(direct<1.11||bank<1.8)continue;
        auto& floor=at(i,j);
        double t=0.;const double d=detour(p,&t);
        double peak=4.75*smooth(.1,5.42,t)*smooth(11.91,6.4,t);
        const double grain=noise(p.x*.58,p.y*.44);
        const double grade=blend(entry,exitHeight,t/12.)+peak+.17*sin(2.*t)+.038*grain;
        const double centre=(1.-smooth(1.05,6.8,d))*smooth(1.11,2.4,direct)*smooth(1.8,3.,bank);
        const double lo=fbm(p.x*.177,p.y*.201,3);
        double shelf=grade+smooth(.93,3.8,d)*(.41*lo+.58*noise(42.+p.x*.098,p.y*.14)+.038*d*d);
        // Do not make a vertical cut where the high trail meets the hillside.
        const double south=smooth(-19.,-27.,p.y)*smooth(16.,7.,d);
        const double bankShelf=grade+std::max(0.,d-1.29)*(.50+.13*noise(i*.19,j*.22))+.98*lo;
        const double ridge=blend(floor.h,std::min(double(floor.h),bankShelf),south);
        floor.h=float(blend(ridge,shelf,centre));
        floor.path=std::max(floor.path,float(.85*smooth(1.2,.17,d+grain*.21)));
    }
    // A series of shelves on the far bank keeps the valley from ending in one smooth wall.
    // Only reshape land above the bank. The playable ford and the channel depth are unchanged.
    for(int x=25;x<=76;++x)for(int y=-43;y<0;++y){
        const V p{double(x),double(y)};
        const double d=bankDist(p);
        if(d<.07||p.y>riverY(p.x))continue;
        const double blendBank=smooth(26.,41.,x)*smooth(76.,64.,x)*smooth(.14,2.35,d)*smooth(31.,17.,d);
        const double cut=fbm(x*.16,y*.182,3);
        const double ridge=1.22*smooth(3.1,6.8,d+1.63*cut)+1.41*smooth(9.47,12.76,d-.82*cut);
        const double grade=pool(x)+.18+d*.38+ridge+.758*cut+.158*noise(x*.39,y*.36);
        auto& soil=at(x,y);
        soil.h=float(blend(soil.h,grade,blendBank));
    }
    // Preserve the seed and order of the existing creek planting. Keep sightlines to the sun.
    auto skyOpening=[](V p){
        const V a=p-V{-23.,-30.},b=p-V{-11.6,-27.4};
        const V sun=dir(.4014);
        return (a.dot(sun)>3.&&a.dot(sun)<32.&&std::abs(a.dot(sun.side()))<2.35)
            || (b.dot(sun)>1.&&b.dot(sun)<26.&&std::abs(b.dot(sun.side()))<1.92);
    };
    for(auto a:keep){
        if(a.pos.y<-10.4&&a.pos.x>-39&&a.pos.x<14.&&std::abs(roadDist(a.pos))>1.27){
            const bool crag=a.kind==Form::Crag||a.kind==Form::Stone;
            const bool tree=a.kind==Form::Fir||a.kind==Form::Elm;
            const double buffer=crag?1.42+.59*std::max(a.sx,a.sy):tree?1.85+a.radius:1.15+a.radius;
            if(detour(a.pos)<buffer)continue;
            if(tree&&a.sz>6.&&skyOpening(a.pos))continue;
            if(tree&&a.pos.y<-15.&&detour(a.pos)<12.&&a.shape<5){
                a.shape=a.kind==Form::Fir?5:6;
            }
        }
        // Place the orchard's low branches beyond the trailing shoulder.
        if(a.kind==Form::Elm && a.shape==7)a.pos=orchard();
        // Keep low, spreading branches to the outside of the inside bend.
        if(a.kind==Form::Elm&&a.pos.x>-26.3&&a.pos.x<-23.8&&a.pos.y>-20.&&a.pos.y<-12.){
            a.pos.x+=1.78;a.sx*=.69;a.sy*=.69;
        }
        if(a.pos.x>31.&&a.pos.x<70.&&a.pos.y<riverY(a.pos.x)&&bankDist(a.pos)<18.){
            if(a.kind==Form::Crag){
                const double k=std::min(1.,5.25/a.sz);
                a.z*=k;a.sz*=k;a.high*=k;
                a.z-=.132*a.sz;
                a.sx*=.6+.4*k;a.sy*=.68+.32*k;a.radius*=.6+.4*k;
            }
        }
        a.z+=z(a.pos);plant(a);
    }
    Random plants{7134572};
    // Broken bands of rock and bluff vegetation along the outer rim. Nest the roots on the bank.
    for(int j=0;j<81;++j){
        const double t=plants.range(2.5,8.7);
        V p=glade(t)-dir(gladeBearing(t)).side()*plants.range(2.79,9.2);
        const double h=plants.range(.79,3.1);
        if(detour(p)<1.9+.54*h||blocked(p,z(p),3.,.57*h))continue;
        plant({p,z(p)-h*.41,gladeBearing(t)+plants.range(-.69,.4),h*1.41,h*.87,h,Form::Crag,-1,h*.43,h*.83});
    }
    for(int j=0;j<510;++j){
        const double t=plants.range(.45,11.85);
        const V p=glade(t)+dir(gladeBearing(t)).side()*(plants.choose(2)?1.:-1.)*plants.range(2.4,11.4);
        if(p.y>-13.7||trailDist(p)<2.14||skyOpening(p)||blocked(p,z(p),3.,1.74)||gradient(p).len()>1.21)continue;
        const int model=plants.choose(15);
        bool pine=model<9;
        double h=pine?plants.range(14.,29.):model==14?plants.range(14.,19.):plants.range(5.,13.1);
        double w=h*plants.range(.78,1.11),r=h*(pine?.015:model==14?.047:.019);
        plant({p,z(p)-.126-.3*r,plants.range(0.,Tau),w,w,h,pine?Form::Fir:Form::Elm,
            pine?5:model==14?8:6,r,h*.86});
    }
    for(int j=0;j<1060;++j){
        const double t=plants.range(.56,11.69);
        const V p=glade(t)+dir(gladeBearing(t)).side()*(plants.choose(2)?1.:-1.)*plants.range(1.15,6.85);
        double d=trailDist(p);
        if(d<1.12||p.y>-11.3||gradient(p).len()>1.17||blocked(p,z(p),1.,.29,true))continue;
        const bool bush=d>1.57&&plants.unit()<.42;
        const double h=bush?plants.range(.48,1.24):plants.range(.20,.578);
        plant({p,z(p)-.038,plants.range(0.,Tau),h,h,h,Form::Hedge,bush?5:6,0.,h});
    }
    // Islands of young firs, ferns and broad crowns on the new shelves of the old headwater.
    Random rim{31945437};
    for(int j=0;j<980;++j){
        const double x=rim.range(31.,67.),bank=rim.range(.3,16.);
        const V p{x,riverY(x)-width(x)-bank};
        if(gradient(p).len()>1.23||blocked(p,z(p),2.2,j<254?1.64:.41,true))continue;
        const double a=rim.range(0.,Tau);
        if(j<254&&bank>1.6){
            const bool pine=rim.unit()<.48;
            const double h=pine?rim.range(5.,18.1):rim.range(4.,10.4);
            plant({p,z(p)-.23,a,h,h,h,pine?Form::Fir:Form::Elm,pine?5:6,h*.015,h*.84});
        }else if(rim.unit()<.31){
            const double s=rim.range(.49,1.72);
            plant({p,z(p)-.44*s,a,s*1.41,s*.78,s*.81,Form::Stone,rim.choose(6),s*.42,s*.71});
        }else{
            const double h=rim.range(.34,1.37);
            plant({p,z(p)-.06,a,h,h,h,Form::Hedge,h>.62?5:6,0.,h});
        }
    }
    // Loose, interrupted runs of river-worn stone at the actual intersection
    // of the lip and the bank. Very steep banks can be several metres inside
    // the analytic width, so solve for that level on the final height field.
    // A few protruding ledges give the water an irregular silhouette from the lookout.
    const struct Toe {double x,y,w,d,h,r;} revetment[]={
        {44.82,1.99,1.26,.68,.71,-.51},{45.37,1.71,.91,.94,.82,.74},
        {45.61,1.49,.57,.5,.62,1.4},{46.24,1.54,.92,.9,.57,.29},
        {46.99,.87,1.22,.91,.85,-.95},{47.26,.51,1.,1.02,.95,.84},
        {48.74,-.33,.62,.42,.7,-.39},{49.16,-.44,.57,.53,.62,.19}
    };
    int faceId=0;
    for(auto t:revetment){
        const V p{t.x,t.y};
        if(trailDist(p)>.74+t.w*.42)
            plant({p,z(p)-t.h*.29,t.r,t.w,t.d,t.h,Form::Stone,(faceId++)%6,t.d*.4,t.h*.72});
    }
    Random rubble{2723513};
    for(double x=41.84;x<58.;x+=rubble.range(.33,1.09)){
        for(int side:{1,-1}){
            if((side<0&&rubble.unit()<.36)||(x>47.9&&rubble.unit()<.29))continue;
            auto shore=[&](double along){
                double lo=0.,hi=width(along)+3.4;
                for(int k=0;k<12;++k){
                    double y=(lo+hi)*.5;
                    if(z({along,riverY(along)+side*y})>pool(along))hi=y;else lo=y;
                }
                return V{along,riverY(along)+side*lo};
            };
            const int count=2+rubble.choose(4);
            for(int j=0;j<count;j++){
                double dx=j?rubble.range(-.55,.55):0.;
                double h=j?rubble.range(.119,.43):rubble.range(.38,.97);
                V p=shore(x+dx);
                p.y+=side*(j?rubble.range(-.21,.36):rubble.range(-.32,.095));
                if(std::abs(z(p)-pool(p.x))>.39||trailDist(p)<1.33+h*.52)continue;
                if(blocked(p,z(p),h*.52,h*.21))continue;
                double a=rubble.range(-1.13,1.12);
                const double reach=h*rubble.range(.63,1.02),height=h*rubble.range(.56,1.04);
                plant({p,z(p)-height*.381,a,h,reach,height,Form::Stone,rubble.choose(6),h*.31,height*.66});
            }
        }
    }
    // Trim after seeding so the same spots still reserve their stone
    // and tree clearance. Bounds only shrink, leaving cells conservative.
    for(Prop& a:prop){
        // On the uphill shoulder a metre of bank plus a metre of shrub can
        // put the follow camera inside the crown. Grade the *height* of the
        // roadside understory to the walking surface. Keep the surrounding
        // woods dense, with the original seed, ground cover and wind rig.
        if(a.kind==Form::Hedge && a.shape!=6 && std::abs(roadDist(a.pos))<3.88){
            const V axis=dir(trackBearing(a.pos.x));
            const double along=(a.pos-walkline(a.pos.x)).dot(axis);
            const V nearest=walkline(a.pos.x+along*axis.x);
            const double distance=(nearest-a.pos).len();
            const double rise=z(a.pos)-z(nearest);
            const double edge=(1.-smooth(2.84,3.72,distance))*smooth(.14,.53,rise);
            const double top=clip(1.115-rise,.235,a.sz);
            const double ratio=blend(1.,top/a.sz,edge);
            a.sx*=ratio;a.sy*=ratio;a.sz*=ratio;a.high*=ratio;
            const double ground=z(a.pos);a.z=blend(ground,a.z,ratio);
        }
    }
}
}
