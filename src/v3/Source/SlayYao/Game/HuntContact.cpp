#include "HuntTraits.h"

namespace valley {
namespace {
// Sweep the live weapon through the capsule in five temporal intervals.
// The small contact allowance is deliberately much shorter than a dodge.
bool touches(const Trip& g,const HuntActor& a,double reach,double dot){
    const Swordplay& f=g.bladeArt;
    for(int j=0;j<=5;++j){
        const double t=j/5.;
        const auto& grip=f.edge.grip;
        const auto& tip=f.edge.tip;
        const V from=f.lastEdge.grip.xy*(1.-t)+grip.xy*t;
        const V line=f.lastEdge.tip.xy*(1.-t)+tip.xy*t-from;
        const double s=clip((a.p-from).dot(line)/std::max(.0001,line.len2()));
        const double z=blend(blend(f.lastEdge.grip.z,grip.z,t),blend(f.lastEdge.tip.z,tip.z,t),s);
        if(z>=a.h-.09&&z<a.h+a.height+.17&&(from+line*s-a.p).len2()<sq(a.radius+.133))return true;
    }
    return f.age(g.tick)==f.move().hit&&dot>.4&&(a.p-g.p).len2()<sq(reach+a.radius);
}
}
int Hunt::target(const Trip& g,double range,double minCos)const{
    int at=-1;
    double best=1.e6;
    for(int i=0;i<int(actors.size());++i){
        const auto& a=actors[i];
        if(!a.live())continue;
        const V d=a.p-g.p;
        if(d.len2()>sq(range+a.radius))continue;
        const double front=d.norm().dot(dir(g.aim));
        if(front<minCos)continue;
        const double score=d.len()+(1.-front)*8.;
        if(score>=best||!ground::line(g,g.p,g.h+1.41,g.inside,a.p,a.h+a.height*.67,a.inside,true))continue;
        best=score;at=i;
    }
    return at;
}
bool Hunt::sweep(Trip& g,double reach,double cosine,double power,int key,bool precise){
    bool hit=false;
    for(int i=0;i<int(actors.size());++i){
        auto& a=actors[i];
        if(!a.live()||(precise?a.arc:a.struck)==key)continue;
        const V d=a.p-g.p;
        if(d.len2()>sq(reach+a.radius+.19)||a.h>g.h+1.55||a.h+a.height<g.h+.06)continue;
        const double front=dir(g.face).dot(d.norm());
        if(front<cosine)continue;
        if(g.act==Cut&&shield(g.kit.armed())&&
           (d.len2()>sq(reach+a.radius)||std::abs(d.dot(dir(g.face).side()))>a.radius+.35))continue;
        if(precise&&cosine>-.95&&!touches(g,a,reach,front))continue;
        if(precise&&g.bladeArt.orbit()){
            if(!g.bladeArt.orbitContact(g.tick,d.angle()-g.face))continue;
            // An enemy near the angle wrap can be in two adjacent arcs.
            if(a.arc==key-g.bladeArt.move().total&&a.damager==HunterPlayer&&g.tick-a.hurt<12)continue;
        }else if(precise&&cosine<=-.95&&g.bladeArt.age(g.tick)!=g.bladeArt.move().hit)continue;
        if(!ground::line(g,g.p,g.h+1.05,g.inside,a.p,a.h+a.height*.55,a.inside,false))continue;
        if(precise)a.arc=key;else a.struck=key;
        const int kind=g.kit.armed();
        const bool charged=precise&&g.bladeArt.series==g.chargedSwing;
        const double mass=g.act==Lunge?1.64:g.act==Riposte?1.72:shield(kind)?1.30:!kind?.5:
            g.bladeArt.orbit()?1.32:(kind==Heavy||kind==Wheel)?1.1+(charged?.70*clip(g.bladeArt.heavyPower):0.):
            kind==Astra?1.18:.65;
        const double impulse=g.strength*mass;
        hurt(g,i,power,HunterPlayer,d.norm(),impulse);
        hit=true;
    }
    return hit;
}
bool Hunt::shoot(Trip& g,const WaveShot& b,V from){
    int index=-1;
    const V step=b.p-from;
    double best=2.;
    for(int i=0;i<int(actors.size());++i){
        const auto& a=actors[i];
        if(!a.live()||(b.p-a.p).len2()>sq(1.+a.radius+b.radius))continue;
        const double t=clip((a.p-from).dot(step)/std::max(.00001,step.len2()));
        if(t>=best||(from+step*t-a.p).len2()>sq(a.radius+b.radius))continue;
        const double z=b.z-(1.-t)*step.len()*b.vz;
        if(z<a.h-b.radius||z>a.h+a.height+b.radius)continue;
        if(!ground::line(g,from,z,g.inside,a.p,a.h+a.height*.62,a.inside,false))continue;
        best=t;index=i;
    }
    if(index<0)return false;
    hurt(g,index,b.damage,HunterPlayer,b.d,g.strength*(b.item==Ward?1.46:b.item==Beam?.83:.37));
    return true;
}

void Hunt::hurt(Trip& g,int i,double amount,int by,V direction,double force){
    if(!hunterValid(g,i)||amount<=0.)return;
    auto& a=actors[i];
    const int now=g.tick;
    const bool player=by==HunterPlayer;
    // A bolt still belongs to its caster after release.
    const bool rival=by>=0&&by<int(actors.size())&&by!=i;
    const bool kin=rival&&actors[by].wolf()==a.wolf();
    if(kin&&!huntRival(a,actors[by]))return;
    const double blocked=std::min(amount,a.barrier);
    a.barrier-=blocked;
    const double loss=std::min(amount-blocked,a.hp);
    a.hp-=loss;a.hurt=now;a.damager=by;
    a.awake=true;a.lastActive=now;
    a.stats.taken+=loss;
    if(player){
        ++g.hits;
        focus=i;focusAt=now;damageDone=int(std::round(loss+blocked));
        g.cue(Hit,a.p-(direction*.4)*a.radius,a.h+.62*a.height,0,damageDone);
    }else if(rival){
        auto& stats=actors[by].stats;
        stats.dealt+=loss;stats.barrierDamage+=blocked;
        if(kin){stats.kinDamage+=loss+blocked;++stats.kinHits;}
        else {++stats.duels;++clashes;}
    }
    a.heard=now;
    a.sound=a.p-direction*1.47;a.heardInside=a.inside;
    if(a.ritual()&&a.item){
        if(a.hp>0.&&!fruit(a.item)){
            a.panicHit=now;
            if(a.wolf()){
                if(a.barrier>0.)return;
                // An exposed throat during the swallow, or a shattered shell.
            }else{
                a.disruption+=loss;
                if(a.disruption+.001<huntResolve(a))return;
            }
        }
        a.commit=-1;a.barrier=a.maxBarrier=a.disruption=0.;
        ++a.stats.interrupted;
        if(player)++interruptions;
        if(rival){
            ++actors[by].stats.wounded;
            if(!fruit(a.item)&&!kin)++actors[by].stats.disruptions;
        }
        a.busy=now+(a.wolf()?38:51);
        a.ritualUntil=now+111;
        a.delayedDrop=now+8;
        huntClip(a,a.wolf()?HRecover:a.type==HJester?HHit:HInterrupted,now,true);
        if(player){messageAt=now;message=i;messageType=4;}
    }
    if(a.hp<=0.){
        a.hp=0.;a.death=now;a.attack=-1;a.v={};
        if(player){++kills;if(a.boss())++mastery;}
        if(rival)++actors[by].stats.kills;
        spill(g,i,true);
        huntClip(a,a.wolf()?HRecover:a.type==HJester?HHit:HInterrupted,now,true);
        huntRing(g,i,HSeverFx,a.p,a.h+a.height*.46,1.65,direction);
        return;
    }
    if(force<=0.)return;
    const ContactResponse contact(force/BeastForce[a.type]);
    const bool guardedNow=now<a.braceUntil;
    if(contact.lock&&!guardedNow){
        if(rival)actors[by].connectAt=now;else if(player)g.connectAt=now;
        if(a.beaming()&&now-a.attackAt<BeamStop)++a.stats.interruptCasts;
        ++a.stats.stuns;
        a.attack=-1;a.ranged=a.windup=false;a.vein=-1;a.impactAt=-1;
        a.ready=std::min(a.ready,now+contact.lock+7);
        a.stunUntil=now+contact.lock;a.braceUntil=a.stunUntil+48;
        a.busy=a.delayedDrop>=0?std::max(a.busy,a.stunUntil):a.stunUntil;
        a.action=HWait;a.v={};a.nav.hold=0.;
        huntClip(a,a.wolf()?HRecover:a.type==HJester?HHit:HInterrupted,now,true);
    }
    if(!guardedNow||now-a.recoilAt>19){
        a.recoilDir=direction;a.recoilAt=now;a.recoilRatio=contact.ratio;
        if(contact.ratio>.49)huntRing(g,i,HImpactFx,a.p,a.h,contact.ratio,direction);
    }
    const double metres=guardedNow?std::min(.1,contact.metres):contact.metres;
    a.push+=direction*(metres*6.3);
    if(a.push.len2()>sq(18.9))a.push=a.push.norm()*18.9;
}
}
