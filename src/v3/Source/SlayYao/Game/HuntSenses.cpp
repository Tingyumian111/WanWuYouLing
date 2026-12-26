#include "HuntTraits.h"

namespace valley {
namespace {
bool accepts(int need,int t){
    if(need==Nothing||t==Nothing)return false;
    if(need==t)return true;
    if(need==Iron)return weapon(t)&&t!=Astra;
    if(need==Thread)return bag(t)||shield(t);
    if(need==Jade)return t==Satchel||(t>=Shower&&t<=Ward);
    return false;
}
bool canLook(const HuntActor& a,V d,double distance){
    const double n=d.len2();
    if(n>distance*distance)return false;
    if(n<sq(3.25))return true;
    const double c=dir(a.face).dot(d);
    return c>=0.||c*c<n*(a.wolf()?.1764:.1024);
}
float fraction(double v){return float(clip(v,-1.,1.));}
void relative(float* x,V d,V front,double range){
    const V n=d.norm();
    x[0]=1.f;x[1]=fraction(n.dot(front));x[2]=fraction(n.dot(front.side()));
    x[3]=fraction(d.len()/range);
}
bool interested(const HuntActor& a,int what){
    if(what==Scarlet)return a.hp<a.maxHp-.5;
    if(what==Indigo)return a.qi<a.maxQi-12.;
    return accepts(huntNeed(a),what);
}
}
int huntNeed(int type){
    switch(type){
        case HWolf:case HQueen:return Jade;
        case HHeart:return Iron;
        case HJack:return Thread;
        case HKing:case HWind:return Prism;
        default:return Nothing;
    }
}
int huntNeed(const HuntActor& a){
    if((a.type==HWind||a.type==HKing)&&!a.sealed)return Jade;
    return huntNeed(a.type);
}
bool huntWants(const HuntActor& a,int item){
    return !a.item&&item&&interested(a,item);
}
double huntPickRange(const HuntActor& a){return a.radius+1.35;}
double huntVeinRange(const HuntActor& a,const Node& b){
    // Spells are an anti-personnel weapon. A vein must be worked up close.
    return b.rad+(a.wolf()?a.radius+1.11:1.74);
}

void Hunt::noise(const Trip& g,V p,bool inside,double range,int source){
    if(actors.empty()||range<=0.)return;
    const auto own=source>=0?int(actors[source].wolf()):-1;
    for(int j=0;j<int(actors.size());++j){
        auto& a=actors[j];
        if(j==source||!a.live())continue;
        V heardAt=p;
        const bool cross=a.inside!=inside;
        if(cross){
            // A rumble escapes by the broken door. Never disclose a position
            // through the roof, including the concealed summit entrance.
            if(range<38.||g.nodes.empty()||g.nodes[0].kind!=Kind::Altar||g.nodes[0].intact())continue;
            heardAt=SealSite;
            if((p-heardAt).len()+(a.p-heardAt).len()>range)continue;
        }else if((p-a.p).len2()>sq(range))continue;
        if(range>=35.||source>=0)
            a.alertUntil=std::max(a.alertUntil,g.tick+(range>=80.?1320:range>=35.?655:300));
        if(own==int(a.wolf())&&g.tick-a.heard<105&&range<35.)continue;
        // Hearing provides a single imprecise bearing. It does not keep a
        // reference to the emitter or make it targetable through cover.
        const double miss=std::min(3.,.096*(heardAt-a.p).len());
        a.heard=g.tick;a.sound=cross?V{0.,a.inside?lake::mouth+1.:SealSite.y-1.}:heardAt+a.random.disc(miss);
        a.heardInside=a.inside;
    }
}

// One local frame for both the training DLL and the shipping game. Records
// expire. The actuator never dereferences an invisible target to steer.
void Hunt::observe(const Trip& g,int i,HuntObs& out){
    out={};
    float* x=out.x;float* mask=out.mask;
    mask[HWait]=1.f;
    auto& a=actors[i];
    a.lastSense=g.tick;
    if(!a.live())return;
    const V front=dir(a.face);
    const int now=g.tick,need=huntNeed(a);
    const double vision=a.boss()?35.:a.wolf()?30.:28.;
    const bool busy=now<a.busy;
    x[0]=fraction(a.hp/a.maxHp);x[1]=fraction(a.qi/a.maxQi);
    x[2]=fraction(a.v.len()/7.);x[3]=fraction((now-a.hurt)/180.);
    x[4]=float(busy);x[5]=fraction(std::max(0,a.busy-now)/144.);
    x[6]=fraction(std::max(0,a.ready-now)/90.);
    x[7]=fraction(std::max(0,a.special-now)/420.);
    x[8]=float(a.item!=0);x[9]=float(fruit(a.item));x[10]=float(a.item==Prism);
    x[11]=float(need==Prism);
    x[12+a.type]=1.f;
    a.loot=a.ore=a.foe=-1;
    a.oreItem=a.lootItem=0;
    double bestLoot=1.e7,bestOre=1.e7;
    if(!a.item)for(int k=0;k<int(g.nodes.size());++k){
        const auto& n=g.nodes[k];
        const bool rock=n.kind==Kind::Ore||n.kind==Kind::Altar;
        if(rock?!n.intact():!n.harvest())continue;
        const int what=huntGoods(n);
        if(!what||!interested(a,what))continue;
        const V d=n.p-a.p;
        if(!canLook(a,d,rock?vision+4.:vision))continue;
        if(n.kind==Kind::Altar&&a.inside)continue;
        const double rank=d.len2()*(what==Prism?.056:fruit(what)?(a.hp<a.maxHp*.42?.43:1.85):1.);
        if(rank>=(rock?bestOre:bestLoot))continue;
        const double z=ground::height(g,n.p,n.inCave,a.type)+(rock?(n.kind==Kind::Altar?2.38:.92):n.kind==Kind::Tree?1.34:.47);
        if(!ground::sees(g,a,n.p,z,n.inCave,true,k))continue;
        if(rock){bestOre=rank;a.ore=k;a.oreItem=what;a.oreInside=n.inCave;a.orePos=n.p;}
        else {bestLoot=rank;a.loot=k;a.lootItem=what;a.lootInside=n.inCave;a.lootPos=n.p;}
    }
    bool canPick=false,canBreak=false;
    if(a.loot>=0){
        const auto& n=g.nodes[a.loot];
        const V d=n.p-a.p;
        canPick=d.len2()<=sq(huntPickRange(a)+n.rad);
        relative(x+20,d,front,vision);x[24]=float(canPick);x[25]=float(a.lootItem==Scarlet);
        x[26]=float(a.lootItem==Indigo);x[27]=float(a.lootItem==Prism);
        x[28]=float(!fruit(a.lootItem));x[29]=float(n.lost);
    }
    if(a.ore>=0){
        const auto& n=g.nodes[a.ore];
        const V d=n.p-a.p;
        canBreak=d.len2()<=sq(huntVeinRange(a,n));
        relative(x+30,d,front,vision+4.);x[34]=float(canBreak);x[35]=fraction(double(n.hp)/std::max(n.max,1));
        x[36]=float(n.kind==Kind::Altar);x[37]=float(n.item==Jade);
        x[38]=float(n.last>0&&now-n.last<120);x[39]=float(need==n.item);
    }
    a.ally=a.second=-1;
    struct Seen {
        double rank=1.e8;
        V p{},velocity{};
        int who=-1;
        bool inside=false;
        double h=0,tall=0;
        float detail[16]{};
    };
    Seen first,otherFoe,friends[2];
    auto consider=[&](int other,V p,double h,double tall,double r,bool cave,V v,double hp,double yaw,
                      bool attacking,bool eating,bool carrying,bool danger,bool shadow){
        const V delta=p-a.p;
        const double range=shadow?vision*.33:vision;
        if(!canLook(a,delta,range))return;
        const double d=std::max(.02,delta.len()-r);
        const bool kin=other>=0&&actors[other].wolf()==a.wolf();
        // Only a rare challenger covets another's stone. The holder can
        // retaliate against its attacker, never pre-emptively clear allies.
        const bool reprisal=other==a.damager&&now-a.hurt<4*Hz;
        const bool rival=kin&&huntRival(a,actors[other])&&
            (reprisal||(a.contestsKin&&actors[other].item==Prism));
        const double priority=d*(carrying?.58:1.)*((other==a.damager&&now-a.hurt<240)?.57:1.)
            *((other==a.prefer&&now<a.preferUntil)?.036:1.)+(rival?150.:0.);
        if(!ground::sees(g,a,p,h+tall*.62,cave,true))return;
        Seen visible;
        visible.rank=priority;visible.p=p;visible.h=h;visible.who=other;
        visible.inside=cave;visible.velocity=v;visible.tall=tall;
        auto* o=visible.detail;
        relative(o,delta,front,vision);
        o[4]=fraction((h-a.h)/4.);o[5]=fraction(v.dot(front)/7.);
        o[6]=fraction(v.dot(front.side())/7.);o[7]=fraction(dir(yaw).dot(-delta.norm()));
        o[8]=fraction(std::ceil(clip(hp)*4.)*.25);
        o[9]=float(attacking);o[10]=float(eating);o[11]=float(carrying);
        if(kin&&!rival){
            const auto& b=actors[other];
            o[12]=float(now-b.hurt<105);o[13]=fraction(b.barrier/175.);
            o[14]=float(huntEligible(b));o[15]=float(b.boss());
            visible.rank=d*(eating?.6:1.)*(carrying?.27:1.);
            if(visible.rank<friends[0].rank){friends[1]=friends[0];friends[0]=visible;}
            else if(visible.rank<friends[1].rank)friends[1]=visible;
            return;
        }
        o[12]=float(d<=huntReach(a.type));o[13]=float(d<=huntReach(a.type,true));
        o[14]=float(danger);o[15]=fraction(r);
        if(priority<first.rank){otherFoe=first;first=visible;}
        else if(priority<otherFoe.rank)otherFoe=visible;
    };
    // Shared percepts (position, motion, silhouette, injury and wind-up)
    // describe all opponents, including the human avatar.
    if(!noPlayer&&g.onGround()&&!g.windLift&&
       (g.alive()||(g.act==Meditate&&g.qi>1.&&now-g.begin>30))){
        const bool soul=!g.alive();
        const bool crouch=(g.p-a.p).len2()>sq(7.)&&g.hidden();
        consider(HunterPlayer,g.p,g.h,g.duck?1.23:1.78,.34,g.inside,g.v,
            soul?g.qi/MaxQi:g.blood/MaxBlood,g.face,g.bladeArt.swing()||g.bladeArt.charging()||g.act==Cut,
            soul||g.act==Drinking||g.act==CraftTime,g.prize(),g.kit.armed()!=0,soul||crouch);
    }
    for(int j=0;j<int(actors.size());++j){
        const auto& b=actors[j];
        if(i==j||!b.live()||(b.p-a.p).len2()>sq(vision))continue;
        consider(j,b.p,b.h,b.height,b.radius,b.inside,b.v,b.hp/b.maxHp,b.face,b.striking(),b.ritual(),
                 b.item==Prism||b.trophy==Prism,b.boss(),false);
    }
    if(friends[0].who>=0){
        a.ally=friends[0].who;a.allyPos=friends[0].p;a.allyInside=friends[0].inside;
        for(int k=0;k<2;++k)std::copy_n(friends[k].detail,16,x+88+16*k);
    }
    if(first.who!=-1){
        std::copy_n(first.detail,16,x+40);
        a.foe=first.who;a.enemyPos=first.p;a.enemyInside=first.inside;
        a.enemyH=first.h;a.aimH=first.h+.55*first.tall;a.enemyV=first.velocity;
        // No intentional intra-family fire while any outsider is visible.
        if(otherFoe.who!=-1&&otherFoe.rank<150.){
            a.second=otherFoe.who;a.alternate=otherFoe.p;a.alternateH=otherFoe.h;
            a.alternateInside=otherFoe.inside;
            std::copy_n(otherFoe.detail,16,x+120);
        }
        a.seen=now;a.trace=a.enemyPos;a.traceInside=a.enemyInside;a.threat=a.foe;
        if(a.foe==HunterPlayer)a.notice=now;
    }
    // Breaking the seal exposes the sound of wind in the gallery. Give a
    // direction to the next audible bend, never the position of the relic
    // or the hidden shaft. Investigating the cue is still a policy action.
    if(need==Prism&&!a.item&&a.foe==-1&&a.loot<0&&!g.nodes.empty()&&
       g.nodes[0].kind==Kind::Altar&&!g.nodes[0].intact()&&now-a.seen>74&&now-a.heard>43){
        const bool entrance=!a.inside&&a.p.y<128.&&(a.p-SealSite).len2()<sq(30.)&&
            ground::sees(g,a,SealSite,lake::base+2.,false,true,0);
        if(entrance||(a.inside&&a.p.y<170.)){
            const double y=entrance?132.:std::min(174.,a.p.y+8.);
            a.sound={lake::offset(y),y};a.heardInside=true;a.heard=now;
        }
    }
    bool trace=a.seen>=a.heard;
    const int elapsed=now-std::max(a.seen,a.heard);
    const bool track=elapsed<360&&a.foe==-1;
    const V remembered=(trace?a.trace:a.sound)-a.p;
    if(track){
        relative(x+56,remembered,front,45.);
        x[60]=fraction(elapsed/360.);x[61]=float(trace);
    }
    x[62]=float(now-a.heard<75);x[63]=float(now-a.hurt<64);
    x[64]=float(a.inside);x[65]=float(a.sealed!=0);
    x[66]=fraction(a.nav.wet);x[67]=fraction(a.nav.trapped);
    x[68]=float(a.item==Scarlet);x[69]=float(a.item==Indigo);
    x[70]=fraction(a.action/13.);x[71]=fraction(std::max(0,a.ritualUntil-now)/150.);
    double least=1.2;
    for(const auto& shot:shots){
        if(shot.from==i||shot.from<0||shot.from>=int(actors.size()))continue;
        const auto& caster=actors[shot.from];
        if(caster.wolf()==a.wolf()&&!(shot.locked==i&&huntRival(a,caster)))continue;
        const V delta=shot.p-a.p;
        const double distance=-delta.dot(shot.dir),eta=distance/shot.speed;
        if(eta<0.||eta>=least||distance>shot.reach||!canLook(a,delta,vision)
           ||std::abs(delta.dot(shot.dir.side()))>2.7||
           !ground::sees(g,a,shot.p,shot.h,shot.cave,true))continue;
        least=eta;
        relative(x+136,delta,front,vision);
        x[140]=fraction(delta.dot(shot.dir.side())/2.7);x[141]=fraction(eta);
        x[142]=float(shot.strong);x[143]=fraction((shot.h+shot.slope*distance-a.h)/3.);
    }
    x[144]=fraction(a.barrier/175.);
    x[145]=a.ritual()?fraction(double(now-a.ritualStart)/std::max(1,a.ritualDuration)):0.f;
    x[146]=fraction(a.disruption/80.);
    x[147]=float(huntEligible(a));
    x[148]=float(a.type==HQueen||a.type==HKing||a.type==HJester);
    x[149]=float(a.trophy==Prism);
    x[150]=float(a.preferUntil>now&&a.foe!=-1&&a.foe==a.prefer);
    x[151]=float(a.foe==HunterPlayer);
    if(a.foe>=0){
        const auto& foe=actors[a.foe];
        x[152]=float(huntRival(a,foe));x[153]=fraction(foe.barrier/175.);
        x[154]=foe.ritual()?fraction(double(now-foe.ritualStart)/std::max(1,foe.ritualDuration)):0.f;
        x[155]=float(foe.windup&&foe.ranged);x[156]=float(foe.windup&&foe.strong);
        x[157]=foe.windup?fraction(double(foe.impactAt-now)/95.):0.f;
        x[158]=float(foe.type==HQueen||foe.type==HKing||foe.type==HJester);
        x[159]=fraction(foe.disruption/80.);
    }
    // Only the observed target's pose and public, visible beam count.
    // Never expose its aim point, private memory or a ray behind a rock.
    if(a.foe>=0){
        const auto& caster=actors[a.foe];
        if(caster.beaming()&&now-caster.attackAt<BeamStop){
            const V rel=a.p-caster.p;
            x[160]=1.f;
            x[161]=fraction(rel.dot(caster.axis.side())/3.);
            x[162]=fraction((now-caster.attackAt-BeamStart)/72.);
            x[163]=fraction(caster.beamTurn/(20.*Pi/180.*Step));
            x[164]=fraction((caster.h+caster.height*.69+caster.beamSlope*rel.dot(caster.axis)
                            -a.h-a.height*.5)/2.);
        }
    }
    x[165]=float(now<a.beamSlowUntil);
    x[166]=float(a.wolf()&&now>=a.sideReady&&a.qi>=6.);
    x[167]=float(a.canCancel(now));
    if(busy){
        if(a.canCancel(now)&&a.foe!=-1){
            ground::sense(g,a,x+72);
            mask[HLeft]=mask[HRight]=mask[HRetreat]=1.f;
        }
        return;
    }
    ground::sense(g,a,x+72);
    mask[HExplore]=1.f;
    mask[HSeek]=float(a.loot>=0);
    mask[HTake]=float(canPick);
    mask[HToVein]=float(a.ore>=0);
    mask[HBreak]=float(canBreak&&now>=a.ready&&a.qi>=huntFee(a.type,false));
    mask[HEat]=float(a.item&&now>=a.ritualUntil);
    mask[HClose]=float(a.foe!=-1);
    mask[HStrike]=float(a.foe!=-1&&now>=a.ready&&x[52]>.5f&&a.qi>=huntFee(a.type,false));
    mask[HRetreat]=mask[HLeft]=mask[HRight]=float(a.foe!=-1);
    mask[HSearch]=float(track&&remembered.len2()>.84);
    mask[HJoin]=float(a.ally>=0&&(a.allyPos-a.p).len2()>sq(1.88));
    mask[HScreen]=float(a.ally>=0&&a.foe!=-1&&a.allyInside==a.enemyInside);
    mask[HSwitch]=float(a.second!=-1&&now>=a.preferUntil);
    mask[HDrop]=float(a.item&&a.item!=Prism&&now-a.takenAt>=54);
    mask[HSpecial]=float(a.foe!=-1&&now>=a.ready&&now>=a.special&&x[53]>.5f&&a.qi>=huntFee(a.type,true));
}

void Hunt::order(int i,int choice){
    auto& a=actors[i];
    a.lastAction=a.action;
    a.action=choice>=0&&choice<HuntActions?choice:HWait;
    if(a.action==HSwitch&&a.second!=-1){
        a.prefer=a.foe=a.second;a.preferUntil=a.lastSense+103;
        a.enemyPos=a.trace=a.alternate;a.enemyInside=a.traceInside=a.alternateInside;
        a.enemyH=a.alternateH;a.threat=a.foe;
    }
    a.decision=a.lastSense;
}
}
