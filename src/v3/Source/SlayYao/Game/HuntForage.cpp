#include "HuntTraits.h"

namespace valley {
double huntPace(int type){return huntTraits[type].stride;}
void huntClip(HuntActor& a,int clip,int now,bool reset){
    if(a.clip!=clip||reset){a.previousClip=a.clip;a.clip=clip;a.clipStart=now;}
}
void huntRing(Trip& g,int index,int kind,V p,double h,double r,V axis){
    auto& list=g.hunt.rings;
    if(g.hunt.external)return;
    if(list.size()>=128)list.erase(list.begin(),list.begin()+32);
    list.push_back({p,axis,h,r,g.tick,index,kind});
}
int Hunt::add(Trip& g,int type,V p,bool inside,double spread){
    if(type<0||type>=HForms||!g.terrain)return -1;
    HuntActor a;
    assignTraits(a,type);
    a.random.state=(g.seed^(0x9e3779b9u*(uint32_t(actors.size())+1)))|1u;
    if(!ground::place(g,a,p,inside,spread))return -1;
    // A stable disposition per spawn. Never reroll willingness on each
    // observation, or a long ritual becomes an almost certain betrayal.
    Random temper{(g.seed+0x846ca68bu*(uint32_t(actors.size())+1))^0x537b4d29u};
    temper.next();temper.next(); // mix adjacent map seeds before sampling
    a.contestsKin=temper.unit()<.125;
    a.seedItem=huntTraits[type].gift;
    a.born=a.lastTick=g.tick;a.clip=restClip(type);a.clipStart=g.tick;
    a.hp=a.maxHp;a.qi=a.maxQi;a.face=a.random.range(-Pi,Pi);
    a.home=a.goal=a.roam=a.lastP=a.p;
    a.awake=external;a.lastActive=g.tick;
    actors.push_back(a);
    return int(actors.size())-1;
}
int Hunt::prismHolder()const{
    for(int k=0;k<int(actors.size());++k){
        const auto& a=actors[k];
        if(a.live()&&(a.trophy==Prism||a.item==Prism))return k;
    }
    return -1;
}
// An enemy drop has its own floor and its own side of the mountain.
// Never project it from the avatar's position, layer or inventory.
void beastDrop(Trip& g,const HuntActor& a,V near,int t,int n){
    if(!t||n<=0)return;
    V best=a.p;
    for(int j=0;j<22;++j){
        V pos=limit(near+dir(j*2.399963)*(.29*std::sqrt(double(j))),.86);
        if(a.inside?!lake::passage(pos,.5):lake::shaft(pos,-.34))continue;
        double z=ground::height(g,pos,a.inside,a.type);
        if(std::abs(z-a.h)>1.24)continue;
        if(!a.inside&&g.terrain->blocked(pos,z+.08,.73,.19))continue;
        bool ok=true;
        for(const auto& b:g.nodes)if((b.inCave==a.inside||b.kind==Kind::Altar)&&b.solid()&&
            (b.p-pos).len2()<sq(b.rad+.18)){ok=false;break;}
        if(ok&&ground::line(g,a.p,a.h+.91,a.inside,pos,z+.43,a.inside,false)){
            best=pos;break;
        }
    }
    int id=g.add(best,Kind::Loose,t,n);
    g.nodes[id].inCave=a.inside;
}

bool huntEligible(const HuntActor& a){
    return a.live()&&(a.type==HWind||a.type==HKing)&&a.sealed!=0;
}
bool huntRival(const HuntActor& a,const HuntActor& b){
    // Kinship is universal. A contest only exists while someone is actually
    // holding the unrefined stone and both participants can ascend.
    return a.wolf()==b.wolf()&&huntEligible(a)&&huntEligible(b)
        &&(a.item==Prism||b.item==Prism);
}
int huntRitualTicks(const HuntActor& a){
    if(!a.item)return 0;
    if(fruit(a.item))return a.wolf()?35:a.type==HJester?61:113;
    // Each ascension leaves a readable window to intervene, even before
    // the lake. Better material buys more resolve, not a longer channel.
    return (a.wolf()?32:30)*Hz;
}
double huntResolve(const HuntActor& a){
    // The shell is spent once. A medium can instead be staggered with
    // a short burst, with partial concentration recovered between bursts.
    return a.wolf()?(a.item==Prism?174.:92.):
        a.item==Prism?80.:huntNeed(a)==Jade?60.:42.;
}
void Hunt::beginRitual(Trip& g,int i){
    auto& a=actors[i];
    const int now=g.tick;
    a.v=a.push={};a.windup=false;a.ranged=false;
    a.ritualStart=now;a.ritualDuration=huntRitualTicks(a);
    a.barrier=a.maxBarrier=a.disruption=0.;
    a.commit=now+a.ritualDuration;
    const bool food=fruit(a.item);
    if(a.wolf()){
        a.unlock=now+(food?0:26);
        a.busy=a.commit+(food?61:22);
        huntClip(a,food?HSwallow:HStalk,now,true);
    }else if(a.type==HJester){
        a.busy=now+96;huntClip(a,HCrouch,now,true);
    }else{
        a.busy=a.commit+(food?31:18);huntClip(a,HAbsorb,now,true);
    }
    if(!food)noise(g,a.p,a.inside,a.item==Prism?120.:huntNeed(a)==Jade?40.:22.,i);
}

void Hunt::collect(Trip& g,int i){
    auto& a=actors[i];
    if(!validNode(g,a.loot)||a.item)return;
    Node& n=g.nodes[a.loot];
    const int t=huntGoods(n);
    if(!n.harvest()||t!=a.lootItem||!huntWants(a,t)||
       (a.p-n.p).len2()>sq(huntPickRange(a)+n.rad))return;
    const double z=ground::height(g,n.p,n.inCave,a.type);
    if(std::abs(z-a.h)>1.91||!ground::sees(g,a,n.p,z+(n.kind==Kind::Tree?1.34:.47),n.inCave,false,a.loot))return;
    // A bag is a single ingredient. Its contents leave that bag on the
    // ground before its slot can be recycled by Trip::add.
    const bool pouch=n.kind==Kind::Chest;
    const Kit contents=n.contents;
    const V at=n.p;
    --n.stock;n.last=g.tick;n.contents={};g.pluck(n);
    a.item=t;a.takenAt=g.tick;a.stats.pickups++;a.face=(at-a.p).angle();
    a.ritualUntil=g.tick+(t==Prism?52:fruit(t)?9:24);
    a.busy=g.tick+10;
    if(pouch)for(const auto& cell:contents.slots)if(cell.item)beastDrop(g,a,at+a.random.disc(.66),cell.item,cell.n);
    if(t==Prism){messageAt=g.tick;message=i;messageType=1;}
    huntRing(g,i,HDropFx,at,z+.15,.45);
}

void Hunt::spill(Trip& g,int i,bool dead){
    auto& a=actors[i];
    int number=0;
    auto scatterOne=[&](int t){
        if(!t)return;
        const V desired=a.p+dir(a.face+2.399963*number)*(.56+.16*number);
        beastDrop(g,a,desired,t);
        if(t==Prism){messageAt=g.tick;message=i;messageType=3;}
        ++number;
    };
    scatterOne(a.item);
    a.item=0;a.delayedDrop=-1;a.commit=-1;
    a.barrier=a.maxBarrier=a.disruption=0.;a.ritualStart=-1;
    if(dead){
        for(auto& t:a.spent){scatterOne(t);t=0;}
        if(a.seedItem){scatterOne(a.seedItem);a.seedItem=0;}
        if(a.bounty){scatterOne(a.bounty);a.bounty=0;}
        a.trophy=0;
    }
    if(number)huntRing(g,i,HDropFx,a.p,a.h+.33,.88);
}

void Hunt::digest(Trip& g,int i){
    auto& a=actors[i];
    const int t=a.item;
    if(!t||a.delayedDrop>=0)return;
    a.commit=-1;a.barrier=a.maxBarrier=a.disruption=0.;a.ritualStart=-1;
    if(fruit(t)){
        if(t==Scarlet)a.hp=std::min(a.maxHp,a.hp+80.);
        else a.qi=std::min(a.maxQi,a.qi+70.);
        a.item=Nothing;a.stats.meals++;a.stats.reliefs++;
        huntRing(g,i,HGlowFx,a.p,a.h+.62,.56);return;
    }
    // One physical object buys at most one step, even if it was forged
    // from several usable ingredients. An unprimed elite needs a catalyst.
    const bool elite=a.type==HKing||a.type==HWind;
    const int next=elite&&!a.sealed?a.type:a.type+1;
    if(a.boss()||next>=HForms||a.food>=4){spill(g,i,false);return;}
    const double vitality=a.hp/a.maxHp;
    const int old=a.type;
    if(next!=old){
        const V oldp=a.p;
        const bool layer=a.inside;
        assignTraits(a,next);
        if(!ground::place(g,a,oldp,layer,1.72)){
            assignTraits(a,old);spill(g,i,false);a.ritualUntil=g.tick+125;return;
        }
        a.hp=a.maxHp*std::min(1.,vitality+.23);
        a.qi=a.maxQi*.91;
        a.brain={};a.promoted=g.tick;
        ++a.stats.promotions;++promotions;
        a.omenPoint=a.p;a.omenFloor=a.h;a.omenInCave=a.inside;
        if(t==Prism){a.trophy=Prism;a.stats.prisms++;}
        // One shared disturbance. The normal hearing, cave and visibility
        // rules still apply. It supplies no target id, faction order or GPS.
        noise(g,a.p,a.inside,a.boss()?212.:(next==HWind||next==HKing)?72.:46.,i);
        if(t==Prism||(!noPlayer&&a.inside==g.inside&&(a.p-g.p).len2()<sq(32.))){
            messageAt=g.tick;message=i;messageType=2;
        }
        huntClip(a,restClip(next),g.tick,true);
        a.busy=g.tick+(a.boss()?72:30);
    }else{
        a.qi=a.maxQi;a.hp=std::min(a.maxHp,a.hp+36.);
    }
    if(a.type==HKing||a.type==HWind)a.sealed=1;
    a.spent[a.food++]=t;a.item=0;a.stats.meals++;
    huntRing(g,i,HGlowFx,a.p,a.h+.66,a.boss()?2.83:1.5);
}
}
