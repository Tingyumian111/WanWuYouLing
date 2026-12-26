#include "../../Source/SlayYao/Game/HuntTraits.h"
#include "../../Source/SlayYao/Game/Hollow.h"
#include <cstdio>
#include <fstream>
using namespace valley;
static int count=0,bad=0;
#define TEST(t) do {++count;if(!(t)){if(++bad<20)std::printf("fail %d: %s\n",__LINE__,#t);}}while(0)
bool loadPolicy(const char* name,HuntPolicy& net){
    std::ifstream file(std::string("../../Content/Trail/Hunt/")+name,std::ios::binary);
    std::vector<unsigned char> data((std::istreambuf_iterator<char>(file)),{});
    return net.load(data.data(),int(data.size()));
}
int main(){
    HuntPolicy wp,hp;Basin land;land.generate();
    TEST(loadPolicy("Wolf.bin",wp)&&loadPolicy("Heart.bin",hp));if(bad)return 2;
    Trip base;base.depart(land,8541);
    Trip g=base;
    auto prepare=[&](int item){
        g=base;g.tick=500;g.nodes.clear();
        g.hunt.wolfNet=&wp;g.hunt.heartNet=&hp;
        if(item)g.kit.give(item);
        g.p=walkline(-53.);g.h=g.height(g.p);g.safeAt=g.p;
        for(int j=0;j<7;++j)g.hunt.add(g,j%2?HWolf:HQueen,g.p+dir(j*.84)*(75.+j*6.),false,6.);
        TEST(g.hunt.actors.size()>=5);
    };
    auto beat=[&](){++g.tick;g.hunt.step(g);};
    auto& h=g.hunt;
    prepare(Nothing);beat();TEST(h.light==Hunt::Dark);
    prepare(Prism);beat();TEST(h.light==Hunt::Carried&&h.receivers==4);
    int accepted=0,unchanged=0;
    for(const auto& a:h.actors)accepted+=a.route.until>g.tick;
    TEST(accepted==4);
    int start=g.tick;V origin=h.gleam;
    const auto first=h.actors;
    g.p+=V{6.,0.};g.h=g.height(g.p);
    for(int j=1;j<180;++j){beat();TEST(h.flash==start);}
    for(int j=0;j<int(h.actors.size());++j)if(first[j].route.until>start){
        const auto& a=h.actors[j];unchanged+=a.route.decisions>=2&&
            (a.route.fix.spot-first[j].route.fix.spot).len()<.001;
    }
    TEST(unchanged==4);TEST((h.gleam-origin).len2()<.0001);beat();TEST(h.flash==start+180);
    const auto time=g.tick;g.focusFrames=Trip::FocusAfter;g.start(Focus);
    Controls focus;focus.focus=true;for(int j=0;j<15;++j)g.run(focus);TEST(g.tick==time);
    prepare(Astra);beat();TEST(h.light==Hunt::Carried);
    g.lose();beat();TEST(g.state==Ghost&&h.light==Hunt::Fallen);
    V dropped=h.gleam;g.p+=V{20.,-11.};g.h=g.height(g.p);
    for(int j=0;j<182;++j)beat();
    TEST((h.gleam-dropped).len()<.01);TEST(h.receivers==0);
    for(const auto& a:h.actors)TEST(!a.route.following);
    prepare(Prism);g.inside=true;g.p=lake::vent;g.h=g.height(g.p);g.windLift=true;
    for(int j=0;j<620&&g.windLift;++j){TEST(h.light==Hunt::Dark);g.run({});}
    TEST(!g.windLift&&!g.inside&&h.light==Hunt::Carried);
    prepare(Prism);g.inside=true;g.p={0.,129.};g.h=g.height(g.p);beat();TEST(h.light==Hunt::Dark);
    Controls walk;walk.wish={0.,-1.};walk.aim=-Pi/2.;
    for(int j=0;j<60&&g.inside;++j)g.run(walk);
    TEST(!g.inside&&h.light==Hunt::Carried&&h.flash==g.tick);
    prepare(Prism);h.actors.clear();
    int id=h.add(g,HWind,g.p+V{145.,0.},false,8.);TEST(id==0);if(id!=0)return 3;
    auto& a=h.actors[0];a.sealed=1;a.awake=false;a.lastActive=-1000;
    beat();TEST(a.awake&&a.route.until>g.tick&&a.foe==-1);
    g.lose();beat();TEST(h.light==Hunt::Fallen&&h.receivers==0);
    prepare(Prism);h.actors.clear();
    id=h.add(g,HWind,g.p+V{0.,20.},false,6.);TEST(id==0);if(id!=0)return 3;
    auto& b=h.actors[0];b.sealed=1;
    beat();g.lose();beat();TEST(h.light==Hunt::Fallen&&h.receivers==1);
    for(auto& node:g.nodes)if(node.item==Prism)node.stock=0;
    b.item=Prism;b.commit=g.tick+25;b.busy=b.commit;b.ritualStart=g.tick;b.ritualDuration=25;
    beat();TEST(h.light==Hunt::Rite&&h.emitter==0);
    for(int k=0;k<25;++k)beat();
    TEST(b.boss()&&h.light==Hunt::Dark&&h.prismHolder()==0&&b.trophy==Prism);
    h.hurt(g,0,10000.);beat();TEST(h.light==Hunt::Fallen&&h.prismHolder()<0);
    // Identical final observation and position, differing preceding motion.
    int opposite=0,neutral=0;
    for(int k=0;k<36;++k){
        int result[2]{};
        for(int j=0;j<2;++j){
            beacon::Trail history;beacon::Frame f;
            const double d=20.+k;
            history.fix.pulse({},V{d,j?15.5:-15.5},0);
            history.fix.pulse({},V{d,0.},180);
            f.sense(history.fix,180,{},{},6.68,1.73,{},{},false,200.);
            beacon::decide(f,history);
            f.x[6]=f.x[7]=0;f.x[2]=1.f/3.f;
            result[j]=beacon::decide(f,history);
            beacon::Trail blank;
            int choice=beacon::decide(f,blank);
            if(choice==0)++neutral;
        }
        if(result[0]>0&&result[0]<12&&result[1]==24-result[0])++opposite;
    }
    std::printf("Mirrored histories: %d/36 different signed choices, blank state straight %d/72\n",opposite,neutral);
    TEST(opposite>=18&&neutral>=36);
    int sessions=0,activated=0,contacts=0,casts=0;
    for(int seq=0;seq<16;++seq){
        g.depart(land,551223+seq);
        for(auto& node:g.nodes)if(node.kind==Kind::Loose&&node.item==Prism)node.stock=0;
        g.nodes[0].hp=0;g.kit.give(Prism);h.populate(g,wp,hp);
        TEST(h.actors.size()>=28);
        g.inside=true;g.p=seq%2?lake::vent:V{0.,129.};
        g.h=g.height(g.p);g.windLift=seq%2!=0;g.safeAt=g.p;
        int began=-1;bool acted=false;
        for(int t=0;t<1960&&!g.ended()&&g.alive();++t){
            Controls c=walk;
            if(!g.inside)c.wish=dir((seq%2?1.:-1.)*Pi*.5+(seq/2-3.5)*.22);
            c.aim=c.wish.angle();g.run(c);
            TEST(h.receivers<=4);
            if(h.light==Hunt::Carried){
                if(began<0)began=g.tick;
                for(const auto& u:h.actors)if(u.route.following)acted=true;
            }
        }
        TEST(began>=0);++sessions;activated+=acted;contacts+=h.damageAt>0;
        for(const auto& u:h.actors)casts+=u.route.decisions;
    }
    TEST(activated>=12);
    std::printf("Full populations, gate/lift: %d starts, %d active routes, %d contacted player, %d final stored decisions\n",sessions,activated,contacts,casts);
    std::printf("Beacon %d checks, %d errors\n",count,bad);
    return bad?1:0;
}
