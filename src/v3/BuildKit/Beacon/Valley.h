#pragma once
#include "HuntTraits.h"
#include <fstream>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <omp.h>
using namespace valley;
namespace lab {
struct Field {
    Basin valley;
    Trip start;
    HuntPolicy wolf,heart;
    void init(){
        valley.generate();
        start.depart(valley,86741);
        auto load=[](const char* name,HuntPolicy& net){
            std::ifstream f(std::string("../../Content/Trail/Hunt/")+name,std::ios::binary);
            std::vector<unsigned char> b((std::istreambuf_iterator<char>(f)),{});
            if(!net.load(b.data(),int(b.size())))std::abort();
        };
        load("Wolf.bin",wolf);load("Heart.bin",heart);
        for(auto& n:start.nodes){
            if(n.kind==Kind::Loose&&n.item==Prism)n.stock=0;
            if(n.kind==Kind::Altar)n.hp=0;
        }
        start.kit.give(Prism);
        start.hunt.wolfNet=&wolf;start.hunt.heartNet=&heart;
    }
};
struct Case {
    Trip g;
    V path{},start{},from{};
    int style=0,change=0,until=0,party=1;
    double angle=0,side=0;
    unsigned id=0;
    void begin(const Field& field,unsigned key,int kind,int mode,bool practice=false){
        g=field.start;id=key;g.seed=key;g.random.state=key|1;
        auto& h=g.hunt;h.variant=mode;
        style=kind;party=style==4?2:1;
        Random rng{key*0x961679a5u+2991u};
        for(int t=0;t<6;++t)rng.next();
        change=4*Hz+rng.choose(4*Hz);
        until=(practice?18:style==6?54:27)*Hz;
        angle=(rng.unit()>.5?1.:-1.)*(style==2?rng.range(2.1,3.13):rng.range(.68,1.46));
        for(int t=0;t<120;++t){
            V p;double bearing=rng.range(-Pi,Pi);
            if(style==1){
                const double u=rng.range(-2.6,-.35);
                p=lake::centre+V{std::cos(u)*244.,std::sin(u)*168.};
                bearing=V{-244.*std::sin(u),168.*std::cos(u)}.angle()+(rng.unit()<.5?0.:Pi);
            }else if(style==6){
                p=dir(bearing)*(rim(bearing)-rng.range(67.,155.));bearing+=rng.range(-.55,.55);
            }else p={rng.range(-268.,268.),rng.range(-244.,24.)};
            path=dir(bearing);p=g.vacant(p,1.,1.15);
            if(border(p)<31.||g.terrain->wet(p)>.2||g.terrain->gradient(p).len()>.70)continue;
            g.p=g.safeAt=g.anchor=start=p;g.h=g.height(p);g.face=g.aim=bearing;
            g.v=path*5.17;
            h.actors.clear();
            const double sign=rng.unit()<.5?-1.:1.;
            for(int j=0;j<party;++j){
                const double x=style==6?rng.range(-22.,32.):rng.range(-14.,-.85);
                const double y=sign*(j?-1.:1.)*rng.range(14.,practice?41.:55.);
                V q=p+path*x+path.side()*y;
                int type=style==5?(rng.unit()<.5?HQueen:HKing):style==6?HWind:HWolf;
                if(border(q)<2.||h.add(g,type,q,false,3.25)<0)break;
                auto& a=h.actors.back();
                if(a.type==HWind||a.type==HKing)a.sealed=1;
                a.face=(g.p-a.p).angle();
            }
            if(int(h.actors.size())!=party)continue;
            if(style!=6&&(h.actors[0].p-p).dot(path)>0.)continue;
            from=h.actors[0].p;side=(from-p).dot(path.side());break;
        }
        if(int(h.actors.size())!=party)std::abort();
        // A depleted carrier in a subset of trials makes real loot possible.
        if(style==6||practice)g.blood=14.+(key%5)*7.;
    }
    Controls control(int k)const{
        Controls c;c.wish=path;
        if(style==1)c.wish=turn(path,(side>0?1.:-1.)*.018*k/Hz);
        if(style==2&&k>=change)c.wish=turn(path,angle);
        if(style==3){
            c.wish=turn(path,angle*std::sin(k/139.));
            c.dash=(k%239==0&&k>0);
        }
        c.aim=c.wish.angle();return c;
    }
};
}
