#include "HuntTraits.h"

namespace valley {
namespace {
constexpr int ListenerLimit=4;
constexpr int EchoLife=beacon::Period+36;
constexpr double FirstRadius=184.,PulseRadius=138.;
void releaseRoutes(Hunt& group){
    for(auto& a:group.actors)if(a.route.until>=0)a.route={};
    group.receivers=0;
}
double costOfRun(const Basin& land,V p,V d,double r,bool wolf){
    double cost=0.,prev=land.z(p),last=0.;
    for(double u:{.4,.7,1.}){
        V q=p+d*(u*r);
        const double z=land.z(q);
        const double grade=std::abs(z-prev)/((u-last)*r);
        const double water=smooth(.04,.58,land.wet(q))*(wolf?.85:.04);
        const bool block=land.blocked(q,z+.1,1.2,.38);
        cost+=clip(water+.46*smooth(.22,1.35,grade)+(block?.45:0.)+(border(q)<1.?1.:0.));
        last=u;prev=z;
    }
    return cost/3.;
}
}
void Hunt::signal(const Trip& g){
    if(noPlayer||!g.fieldTrip)return;
    const int now=g.tick;
    int mode=Dark,id=-1;
    V pos{};double z=0;bool cave=false;
    if(g.alive()&&g.prize()){
        if(!g.inside&&!g.windLift){mode=Carried;pos=g.p;z=g.h+1.14;}
    }else{
        // The original stone under the mountain stays quiet. Search the
        // physical pickups, never the ghost or the player's waypoint.
        const int holder=prismHolder();
        if(holder>=0){
            const auto& owner=actors[holder];
            if(owner.item==Prism&&owner.ritual()){
                mode=Rite;id=holder;pos=owner.p;z=owner.h+1.4;cave=owner.inside;
            }
        }else{
            for(int j=0;j<int(g.nodes.size());++j){
                const auto& n=g.nodes[j];
                if(n.kind!=Kind::Loose||(n.item!=Prism&&n.item!=Astra)||!n.harvest()||n.inCave)continue;
                mode=Fallen;id=j;pos=n.p;z=ground::height(g,n.p,false,HHeart)+.42;break;
            }
        }
    }
    const bool changed=light!=mode||emitter!=id;
    if(changed){
        releaseRoutes(*this);
        light=mode;emitter=id;ignition=now;
    }
    if(mode==Dark||(!changed&&now-flash<beacon::Period))return;
    flash=now;gleam=pos;gleamZ=z;underRock=cave;
    if(mode==Rite){
        // Existing below-ground sound travels through a broken gate only.
        if(!changed)noise(g,pos,cave,124.,id);
        return;
    }
#if defined(BEACON_LAB)
    // Remove later transients in this control, preserving normal vision.
    if(variant==3&&!changed&&mode==Carried){
        for(auto& a:actors)if(a.route.until>now&&now-a.notice<=HuntStride)
            a.route.until=now+EchoLife;
        return;
    }
#endif
    // Bound the extra pursuit load. No assignments of flanks or targets
    // within a species. Preserve recent listeners across the next pulse.
    int picks[ListenerLimit];double ranks[ListenerLimit];int n=0;
    for(int i=0;i<int(actors.size());++i){
        const auto& a=actors[i];
        if(!a.live()||a.boss()||a.ritual()||a.inside||a.item==Prism||a.hp<a.maxHp*.22)continue;
        const bool incumbent=now<a.route.until;
        const double d=(pos-a.p).len();
        if(d>(changed&&mode==Carried?FirstRadius:incumbent?PulseRadius+15.:PulseRadius))continue;
        // A dropped stone primarily attracts creatures that can use it.
        if(mode==Fallen&&!huntEligible(a))continue;
        double rank=d*(incumbent?.76:1.)*(huntEligible(a)?.9:1.);
        int place=n;
        while(place>0&&ranks[place-1]>rank)--place;
        if(place>=ListenerLimit)continue;
        for(int k=std::min(ListenerLimit-1,n);k>place;--k){picks[k]=picks[k-1];ranks[k]=ranks[k-1];}
        picks[place]=i;ranks[place]=rank;n=std::min(n+1,ListenerLimit);
    }
    for(int i=0;i<int(actors.size());++i){
        auto& a=actors[i];
        if(std::find(picks,picks+n,i)==picks+n){
            if(a.route.until>=0)a.route={};
            continue;
        }
        auto& r=a.route;
        if(now>=r.until)r={};
        r.fix.pulse(a.p,pos,now);
        r.until=now+EchoLife;
        a.alertUntil=std::max(a.alertUntil,r.until);
        if(!a.awake)a.nextThink=now+(i*5)%HuntStride;
    }
    receivers=n;
}
void Hunt::navigate(const Trip& g,int i,const HuntObs& obs){
    auto& a=actors[i];auto& r=a.route;
    const int now=g.tick;
    r.following=false;r.aimOffset=0.;
    if(now>=r.until||a.inside||a.boss()||a.item==Prism){r={};return;}
    // The short-range controller owns the last few metres, including
    // dodges, all swings, blocking, rituals and the actual pickup.
    if(a.striking()||a.ritual()||now<a.busy||a.hp<a.maxHp*.22)return;
    const bool seen=a.foe==HunterPlayer&&obs.x[51]>.5f&&light==Carried;
    const double reach=huntReach(a.type);
    if(a.foe!=-1&&!seen)return;
    const V delta=a.enemyPos-a.p;
    bool closePolicy=a.wolf();
#if defined(BEACON_LAB)
    // During the route curriculum the separate last-stride head does not
    // exist yet. Keep those episodes reproducible after its installation.
    if(variant==4||chooseRoute)closePolicy=false;
#endif
    if(seen&&closePolicy&&delta.len2()<sq(6.)&&a.enemyV.len2()>sq(1.4)&&
       (a.action==HClose||a.action==HWait||a.action==HStrike||a.action==HSpecial)){
        const V d=delta.norm();
        beacon::LastStep state;
        auto* x=state.x;
        x[0]=float(delta.len()/6.);x[1]=float(a.enemyV.dot(d)/6.);x[2]=float(a.enemyV.dot(d.side())/6.);
        x[3]=float(a.v.dot(d)/7.);x[4]=float(a.v.dot(d.side())/7.);
        x[5]=obs.mask[HStrike];x[6]=obs.mask[HSpecial];x[7]=float(a.type==HWind);
        x[8]=obs.x[6];x[9]=obs.x[44];x[10]=obs.x[66];x[11]=float(d.dot(dir(a.face)));
        x[12]=float(d.side().dot(dir(a.face)));x[13]=obs.x[49];x[14]=obs.x[1];x[15]=obs.x[72];
        int move;
#if defined(BEACON_LAB)
        if(lastStep)move=lastStep(trial,i,state);
        else
#endif
        move=beacon::commit(state);
        const double offset=(move%7-3)*(Pi/6.);
        r.next=now;
        if(move<7){
            a.action=HClose;r.goal=limit(a.p+turn(d,offset)*3.2,1.2);r.following=true;
        }else{
            a.action=move<14?HStrike:HSpecial;
            r.aimOffset=offset;
        }
        return;
    }
    if(seen&&delta.len2()<=sq(std::max(reach+.76,huntReach(a.type,true)+.45)))return;
    if(light==Fallen){
        if(a.lootItem==Prism||a.lootItem==Astra||a.item)return;
        r.goal=r.fix.spot;r.following=(r.goal-a.p).len2()>sq(1.);
        return;
    }
    if(light!=Carried||a.action==HEat||a.action==HTake||a.action==HDrop||
       a.action==HStrike||a.action==HSpecial||a.action==HSwitch)return;
#if defined(BEACON_LAB)
    // A stronger baseline which refreshes steering at each sight sample.
    if(variant==4||variant==5){
        if(seen)r.fix.see(a.enemyPos,a.enemyV,now);
        r.goal=r.fix.spot;r.following=true;r.choice=0;return;
    }
#endif
    if(now>=r.next){
        if(seen)r.fix.see(a.enemyPos,a.enemyV,now);
        beacon::Frame f;
        const bool mate=a.ally>=0&&a.allyInside==a.inside;
        const V mv=mate?actors[a.ally].v:V{};
        f.sense(r.fix,now,a.p,a.v,huntPace(a.type),reach,a.allyPos,mv,mate,border(a.p));
        if(r.sampled==r.fix.at&&!seen)f.x[6]=f.x[7]=0;
        r.sampled=r.fix.at;
        f.fan([&](V p,V d,double range){return costOfRun(*g.terrain,p,d,range,a.wolf());});
#if defined(BEACON_LAB)
        if(variant==2)std::fill_n(r.memory,beacon::H*2,0.f);
        if(variant==1)r.choice=0;
        else if(chooseRoute)r.choice=chooseRoute(trial,i,f,r);
        else
#endif
        r.choice=beacon::decide(f,r);
        const double horizon=clip((r.fix.spot-a.p).len(),10.,45.);
        r.goal=limit(a.p+f.heading(r.choice)*horizon,1.2);
        r.next=now+Hz;++r.decisions;
    }
    if(r.choice<0)return;
    if(r.choice==beacon::Still)r.goal=a.p;
    r.following=true;
}
}
