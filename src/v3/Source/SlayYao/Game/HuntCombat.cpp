#include "HuntTraits.h"

namespace valley {
namespace {
struct Pattern {
    int first,second,duration,rest;
    double reach,damage,other;
};
// Frames are zero-based 60 Hz samples on the UE readback. The long move
// includes its tell and recovery; turning is committed on the wind-up.
constexpr Pattern regular[]={
    {16,0,36,24,1.73,15,0},{16,0,36,18,1.99,21,0},{16,0,36,16,2.26,28,0},
    {18,0,42,32,2.38,21,0},{35,0,84,9,1.89,32,0},{24,0,61,29,17.5,23,0},
    {30,0,73,31,20.5,26,0},{37,0,84,9,19.2,48,0}
};
constexpr Pattern special[]={
    {55,69,130,5,3.25,19,13},{55,69,130,5,5.30,31,25},{55,69,130,5,5.6,37,33},
    {40,0,64,38,3.02,28,0},{35,57,120,5,1.98,28,33},{78,0,168,2,16.7,18,0},
    {BeamStart,0,BeamRecovery,12,BeamRange,10,0},{107,0,144,4,12.5,68,0}
};
const Pattern& plan(int type,bool heavy){return heavy?special[type]:regular[type];}
int opening(int t,bool heavy){
    if(hound(t))return heavy?HStalk:HBite;
    if(t==HJack)return heavy?HCombo:HSlash;
    if(t==HQueen&&heavy)return HTwirl;
    if(t==HQueen||t==HKing)return HCast;
    if(t==HJester)return heavy?HBow:HAttack;
    return heavy?HWatch:HDash;
}
double slideTime(int t,int start,int end){
    return smooth(start,end,t)-smooth(start,end,t-1.);
}
bool closeFloor(double foot,double other,double tall){
    return other<foot+1.57&&foot<other+tall+.11;
}
}
double huntReach(int type,bool heavy){return plan(type,heavy).reach;}

void Hunt::beginAttack(Trip& g,int i,bool mineral,bool heavy){
    auto& a=actors[i];
    if(a.striking()||g.tick<a.busy||g.tick<a.ready)return;
    if(a.qi<huntFee(a.type,heavy)||(heavy&&g.tick<a.special))return;
    if(mineral){
        if(!validNode(g,a.ore)||!g.nodes[a.ore].intact())return;
        const auto& n=g.nodes[a.ore];
        if((a.p-n.p).len2()>sq(huntVeinRange(a,n)))return;
    }else if(a.foe==-1)return;
    const int now=g.tick;
    const auto& spec=plan(a.type,heavy);
    a.attack=a.type;a.attackAt=now;a.strong=heavy;a.vein=mineral?a.ore:-1;
    a.locked=mineral?-1:a.foe;
    a.phase=0;a.swingHits=0;
    a.impactAt=now+spec.first;a.attackEnd=a.busy=now+spec.duration;
    a.ready=a.attackEnd+spec.rest;
    a.lastStrike=now;a.windup=true;
    a.origin=a.p;a.dest=mineral?a.orePos:a.enemyPos;a.destH=a.enemyH;
    a.ranged=!mineral&&(a.type==HQueen||a.type==HKing||
        (a.type==HJester&&!heavy&&(a.dest-a.p).len2()>sq(2.48)));
    if(a.ranged){
        a.destH=a.aimH;
        const double lead=std::min(.34,(a.dest-a.p).len()*.020);
        if(a.enemyV.len2()<sq(9.))a.dest+=a.enemyV*lead;
    }
    a.veinItem=mineral?g.nodes[a.ore].item:0;
    const V delta=a.dest-a.p;
    a.axis=delta.len2()<.0001?dir(a.face):delta.norm();
    if(!mineral&&a.wolf()&&a.locked==HunterPlayer&&a.route.until>now&&a.route.aimOffset!=0.)
        a.axis=turn(a.axis,a.route.aimOffset);
    a.goalInside=mineral?a.oreInside:a.enemyInside;
    a.brake=std::max(.0,delta.len()-(mineral?g.nodes[a.ore].rad:.31)-a.radius);
    if(!mineral&&a.wolf()&&a.foe>=0&&actors[a.foe].wolf()){
        // The wolf's head travels in the bite pose. Leave the muzzle room
        // when the target is another wolf, especially a stationary eater.
        a.brake=std::max(.0,delta.len()-actors[a.foe].radius-1.48);
    }
    a.v={};a.nav.hold=0.;
    a.qi-=huntFee(a.type,heavy);a.lastSpend=now;
    if(heavy)a.special=now+(a.boss()?329:a.type==HHeart?246:274);
    if(a.beaming()){
        a.beamVictim=-1;a.beamChain=0;a.beamTurn=0.;
        a.beamSlope=clip((a.destH-a.h-a.height*.69)/std::max(.3,delta.len()),-1.,1.);
        ++a.stats.beams;
        ray(g,i,0);
    }
    ++a.stats.strikes;
    huntClip(a,opening(a.type,heavy),now,true);
    noise(g,a.p,a.inside,heavy?30.:21.,i);
    if(heavy&&a.type==HJester)huntRing(g,i,HBowFx,a.dest,a.enemyH+.07,2.18,a.axis);
}
void Hunt::combat(Trip& g,int i){
    auto& a=actors[i];
    const int now=g.tick,t=now-a.attackAt,k=a.type;
    const auto& spec=plan(k,a.strong);
    a.v={};
    if(t>=spec.duration){
        if(!a.swingHits&&!a.ranged)++a.stats.misses;
        a.attack=-1;a.windup=false;a.ranged=false;a.vein=-1;
        huntClip(a,restClip(k),now);
        return;
    }
    if(a.beaming()){
        if(t<BeamStop)ray(g,i,t);
        else a.beamLength=0.;
        return;
    }
    // Update the initial lead only from a fresh percept. The direction
    // locks for the last part of the tell. Nothing homes after that.
    if(a.ranged&&t<spec.first-(a.strong?23:12)&&a.foe==a.locked&&now-a.lastSense<=1){
        a.dest=a.enemyPos;a.destH=a.aimH;
        const double lead=std::min(.43,(a.dest-a.p).len()*.022);
        if(a.enemyV.len2()<sq(9.))a.dest+=a.enemyV*lead;
        if((a.dest-a.p).len2()>.01)a.axis=(a.dest-a.p).norm();
    }
    if(t<spec.first)turnHunter(a,a.axis.angle(),.206);
    double travel=0.;
    if(a.wolf()&&!a.strong){
        travel=(k==HWolf?.53:k==HWind?.62:.72)*slideTime(t,6,17);
    }else if(a.wolf()){
        if(t==33)huntClip(a,HPounce,now,true);
        if(t==79)huntClip(a,HRecover,now,true);
        const double span=k==HWolf?2.49:k==HWind?3.98:4.31;
        travel=span*slideTime(t,42,69);
    }else if(k==HJack){
        travel=(a.strong?.76:.67)*slideTime(t,24,36);
    }else if(k==HHeart){
        const int delay=spec.first-18;
        if(delay>0&&t==delay)huntClip(a,HDash,now,true);
        if(t==delay+42)huntClip(a,HHover,now,true);
        const int u=t-delay;
        // The flying impact is on frame 18, not at the end of the dash.
        const double span=a.strong?3.87:2.96;
        travel=span*(.52*slideTime(u,10,19)+.48*slideTime(u,16,32));
    }
    travel=std::min(travel,std::max(.0,a.brake-(a.p-a.origin).dot(a.axis)));
    if(travel>.00001)ground::push(g,a,a.axis*travel,Step);
    if(t==spec.first||(spec.second&&t==spec.second)){
        const int part=t==spec.first?0:1;
        a.phase=part+1;
        a.windup=!part&&spec.second;
        a.impactAt=a.windup?a.attackAt+spec.second:-1;
        connect(g,i,part);
    }
}

// The thin preview and damage share one clipped segment. Casts can only
// correct towards a refreshed, visible target. There is no through-wall lock.
void Hunt::ray(Trip& g,int i,int t){
    auto& a=actors[i];
    const double z=a.h+a.height*.69;
    if(a.locked==a.foe&&a.foe!=-1&&g.tick==a.lastSense){
        a.dest=a.enemyPos;a.destH=a.aimH;
    }
    const V to=a.dest-a.p;
    const double turnCap=20.*Pi/180.*Step;
    a.beamTurn=to.len2()<.01?0.:clip(wrapped(to.angle()-a.axis.angle()),-turnCap,turnCap);
    a.axis=turn(a.axis,a.beamTurn);turnHunter(a,a.axis.angle(),.20);
    const double pitch=std::atan(a.beamSlope);
    a.beamSlope=std::tan(clip(pitch+clip(std::atan2(a.destH-z,std::max(.3,to.len()))-pitch,
                                    -turnCap,turnCap),-.84,.84));
    a.windup=t<BeamStart;
    const bool pulse=t>=BeamStart&&(t-BeamStart)%17==0;
    if(pulse){++a.phase;a.impactAt=a.phase<5?g.tick+17:-1;}
    // Rendering needs the exact endpoint every frame. In a headless match
    // the same collision query is only needed on damage samples.
    if(g.hunt.external&&!pulse)return;
    auto layerAt=[&](double d){
        const V end=a.p+a.axis*d;
        const bool crossing=(a.p.y<lake::mouth)!=(end.y<lake::mouth);
        if(!crossing||std::abs(a.axis.y)<1.e-8)return a.inside;
        const double m=(lake::mouth-a.p.y)/a.axis.y;
        return std::abs(a.p.x+m*a.axis.x)<3.3&&z+m*a.beamSlope<lake::base+6.?
               end.y>=lake::mouth:a.inside;
    };
    auto clear=[&](double d){
        return ground::projectileClear(g,a.p,z,a.inside,a.p+a.axis*d,z+d*a.beamSlope,layerAt(d));
    };
    double length=BeamRange;
    if(!noPlayer)for(const auto& b:g.bolts)if(b.item==Ward&&b.d.dot(a.axis)<-.1){
        const V d=b.p-a.p;
        const double along=d.dot(a.axis);
        if(along>0.&&along<length&&std::abs(d.dot(a.axis.side()))<b.radius&&
            std::abs(z+along*a.beamSlope-b.z)<1.33)length=along;
    }
    if(!clear(length)){
        double low=0.;
        for(int k=0;k<10;++k){
            const double mid=(low+length)*.5;
            if(clear(mid))low=mid;else length=mid;
        }
        length=low;
    }
    a.beamLength=length;
    if(!pulse)return;
    ++a.stats.shots;++a.stats.beamPulses;
    int best=-1;double hit=length;
    // The visible shaft extends to the terrain. Only the first hostile
    // body receives each pulse, so a single cast has a strict damage cap.
    auto touch=[&](V p,double h,double height,double radius,bool cave,int who){
        const V delta=p-a.p;
        const double d=delta.dot(a.axis);
        if(d<=0.||d>hit||std::abs(delta.dot(a.axis.side()))>BeamRadius+radius||layerAt(d)!=cave)return;
        const double at=z+d*a.beamSlope;
        if(at<h-BeamRadius||at>h+height+BeamRadius||
           !ground::projectileClear(g,a.p+a.axis*d,at,cave,p,h+height*.55,cave))return;
        best=who;hit=d;
    };
    for(int j=0;j<int(actors.size());++j){
        const auto& b=actors[j];
        if(j==i||!b.live()||(b.wolf()==a.wolf()&&!(a.locked==j&&huntRival(a,b))))continue;
        touch(b.p,b.h,b.height,b.radius,b.inside,j);
    }
    const bool player=!noPlayer&&g.onGround()&&!g.windLift&&g.tick-lastRevive>=82;
    if(player&&(g.alive()||g.act==Meditate)&&!(g.alive()&&rolling(g)))
        touch(g.p,g.h,g.duck?1.23:1.78,.34,g.inside,HunterPlayer);
    if(best==-1){a.beamVictim=-1;a.beamChain=0;++a.stats.misses;return;}
    const double pulseDamage=plan(HKing,true).damage;
    ++a.stats.shotHits;++a.stats.beamContacts;++a.swingHits;
    const bool guard=best==HunterPlayer&&g.alive()&&guarded(g)&&dir(g.face).dot(-a.axis)>.29&&g.qi>0.;
    if(best!=a.beamVictim||guard)a.beamChain=0;
    a.beamVictim=best;
    if(!guard)++a.beamChain;
    const bool slow=a.beamChain==3;
    const V impact=a.p+a.axis*hit;
    huntRing(g,i,guard?HParryFx:HShardFx,impact,z+hit*a.beamSlope,.43,a.axis);
    if(best>=0){
        auto& b=actors[best];
        hurt(g,best,pulseDamage,i,a.axis,0.);
        if(slow&&b.live()&&b.barrier<=0.){b.beamSlowUntil=g.tick+33;++a.stats.slows;}
    }else{
        const bool alive=g.alive();
        const double before=alive?g.blood:g.qi;
        g.damage(pulseDamage,true,g.p-a.axis*2.,0.);
        if(slow&&g.alive()){g.beamSlowUntil=g.tick+33;++a.stats.slows;}
        damageAt=g.tick;damageFrom=i;++a.stats.duels;
        a.stats.dealt+=std::max(0.,before-(alive?g.blood:g.qi));
        if(alive&&!g.alive())++a.stats.kills;
    }
}

void Hunt::launch(Trip& g,int i,double power){
    auto& a=actors[i];
    const int type=a.type;
    const int spread=type==HQueen&&a.strong?2:type==HJester?1:0;
    const double up=a.h+a.height*(type==HKing?.69:type==HQueen?.65:.68);
    const double dist=std::max(.2,(a.dest-a.p).len());
    const double slope=clip((a.destH-up)/dist,-1.25,1.25);
    const double speed=type==HQueen?15.8:type==HJester?20.:a.strong?22.:17.4;
    const double r=type==HKing&&a.strong?.254:type==HQueen?.108:.144;
    for(int j=-spread;j<=spread;++j){
        const V axis=turn(a.axis,j*(type==HQueen?.156:.111));
        // Include the first few centimetres from the casting point: a
        // wall tight against the palms must catch the shot as well.
        shots.push_back({a.p,axis,up,slope,speed,huntReach(type,a.strong)+1.15,
            type==HJester?power*.49:power,r,i,a.locked,type,g.tick,a.inside,a.strong});
        ++a.stats.shots;
    }
    huntRing(g,i,HShardFx,a.p+a.axis*.56,up,.52,a.axis);
}

void Hunt::fly(Trip& g){
    // This routine is shared by training and play. A segment is clipped
    // once to the first eligible body, then tested against solid scenery.
    for(int k=int(shots.size())-1;k>=0;--k){
        auto& b=shots[k];
        auto& owner=actors[b.from];
        double travel=std::min(b.speed*Step,b.reach);
        int best=-1;
        auto touch=[&](V p,double z,double height,double r,int who){
            const V d=p-b.p;
            const double along=d.dot(b.dir),side=d.dot(b.dir.side());
            const double disc=sq(r+b.radius)-side*side;
            if(disc<0.)return;
            const double chord=std::sqrt(disc);
            double lo=std::max(0.,along-chord),hi=std::min(travel,along+chord);
            if(lo>hi)return;
            if(std::abs(b.slope)>.00001){
                const double first=(z-b.radius-b.h)/b.slope;
                const double second=(z+height+b.radius-b.h)/b.slope;
                lo=std::max(lo,std::min(first,second));hi=std::min(hi,std::max(first,second));
                if(lo>hi)return;
            }else if(b.h<z-b.radius||b.h>z+height+b.radius)return;
            best=who;travel=lo;
        };
        for(int j=0;j<int(actors.size());++j){
            const auto& victim=actors[j];
            if(j==b.from||!victim.live()||(b.p-victim.p).len2()>sq(2.25))continue;
            if(victim.wolf()==owner.wolf()&&(b.locked!=j||!huntRival(owner,victim)))continue;
            touch(victim.p,victim.h,victim.height,victim.radius,j);
        }
        if(!noPlayer&&g.onGround()&&!g.windLift&&g.tick-lastRevive>=82&&
           (g.alive()||g.act==Meditate))touch(g.p,g.h,g.duck?1.23:1.78,.34,HunterPlayer);
        const V dest=b.p+b.dir*travel;
        const double z=b.h+b.slope*travel;
        bool cave=b.cave;
        if((b.p.y<lake::mouth)!=(dest.y<lake::mouth)&&std::abs(dest.x)<3.3&&z<lake::base+6.)
            cave=dest.y>=lake::mouth;
        bool blocked=!ground::projectileClear(g,b.p,b.h,b.cave,dest,z,cave);
        if(!blocked&&best!=-1){
            const bool layer=best==HunterPlayer?g.inside:actors[best].inside;
            if(layer!=cave){
                const V p=best==HunterPlayer?g.p:actors[best].p;
                blocked=!ground::projectileClear(g,dest,z,cave,p,z,layer);
            }
        }
        if(!blocked&&!noPlayer){
            for(const auto& wave:g.bolts)if(wave.item==Ward&&(dest-wave.p).len2()<sq(wave.radius)&&
                std::abs(wave.z-z)<1.33&&b.dir.dot(wave.d)<-.1){
                blocked=true;huntRing(g,b.from,HParryFx,dest,z,.91,wave.d);break;
            }
        }
        b.p=dest;b.h=z;b.cave=cave;b.reach-=travel;
        if(!blocked&&best<0&&best!=HunterPlayer&&b.reach>.001)continue;
        if(blocked||best==-1){
            ++owner.stats.misses;
            if(blocked)huntRing(g,b.from,HShardFx,dest,z,.23,b.dir);
        }else if(best>=0){
            ++owner.stats.shotHits;
            hurt(g,best,b.power,b.from,b.dir,b.strong?16.:9.);
            huntRing(g,b.from,HShardFx,dest,z,.45,b.dir);
        }else if(g.alive()&&rolling(g)){
            ++g.bladeArt.cleanSteps;g.emit(Deflect,g.tool);
        }else{
            const bool alive=g.alive();
            const double before=alive?g.blood:g.qi;
            const bool guard=alive&&guarded(g)&&dir(g.face).dot(-b.dir)>.29&&g.qi>0.;
            g.damage(b.power,true,g.p-b.dir*2.,b.strong?16.:9.);
            if(guard){
                if(g.tick-g.begin<=14&&shield(g.kit.armed()))++parries;
                huntRing(g,b.from,HParryFx,g.p-b.dir*.5,z,.83,-b.dir);
            }
            damageAt=g.tick;damageFrom=b.from;
            ++owner.stats.duels;++owner.stats.shotHits;
            owner.stats.dealt+=std::max(0.,before-(alive?g.blood:g.qi));
            if(alive&&!g.alive())++owner.stats.kills;
        }
        if(k+1<int(shots.size()))shots[k]=shots.back();
        shots.pop_back();
    }
}

void Hunt::connect(Trip& g,int i,int part){
    auto& a=actors[i];
    const int k=a.type;
    const auto& spec=plan(k,a.strong);
    const double power=part?spec.other:spec.damage;
    const bool bow=a.strong&&k==HJester;
    if(a.ranged){launch(g,i,power);return;}
    const bool ring=bow||(part&&k==HCrownWolf);
    const bool stream=k==HWind&&part;
    const V center=bow?a.dest:a.p;
    const double foot=bow?a.destH:a.h;
    double reach=1.15;
    if(bow)reach=2.18;
    else if(ring)reach=3.17;
    else if(stream)reach=3.8;
    else if(a.wolf())reach=k==HWolf?(part?1.48:1.34):k==HWind?1.60:1.84;
    else if(k==HJack)reach=part?1.47:1.42;
    else if(k==HJester)reach=2.18;
    else reach=k==HHeart?1.08:1.77;
    if(a.vein>=0)reach=std::max(reach,a.radius+1.23);
    const int fx=bow?HBowFx:stream?HWindFx:ring?HBlastFx:a.wolf()?HClawFx:HShardFx;
    huntRing(g,i,fx,center,foot+(ring?.1:a.height*.53),reach,a.axis);
    if(a.vein>=0){
        if(!validNode(g,a.vein))return;
        Node& n=g.nodes[a.vein];
        const bool door=n.kind==Kind::Altar;
        const double groundZ=ground::height(g,n.p,n.inCave,a.type);
        if(!n.intact()||n.item!=a.veinItem||(n.p-a.p).len2()>sq(reach+n.rad+.32)||
           std::abs(a.h-groundZ)>(door?3.4:1.63)||
           !ground::sees(g,a,n.p,groundZ+(door?2.38:.92),n.inCave,false,a.vein))return;
        // A wolf works the same vein or seal at the old rate regardless of bite damage.
        constexpr double wolfMining[]={17.,24.,32.};
        const double work=a.wolf()?wolfMining[k]:power;
        const int value=std::min(n.hp,int(std::round(work*(door?.91:1.17))));
        n.hp-=value;n.last=g.tick;n.lastDamage=value;
        ++a.swingHits;a.stats.mined+=value;
        if(!n.hp){
            ++a.stats.breaks;
            noise(g,n.p,n.inCave,door?82.:n.item==Jade?40.:22.,i);
            if(!door){
                const V drop=n.p+(a.p-n.p).norm()*.47;
                const int type=n.item;
                beastDrop(g,a,drop,type,type==Iron?2:1);
            }else if(!external){
                messageAt=g.tick;message=i;messageType=5;
                g.cue(Broken,SealSite,lake::base+.91,Prism);
            }
        }
        return;
    }
    auto contacts=[&](V p,double h,double tall,double radius,bool cave){
        const V d=p-center;
        if(d.len2()>sq(reach+radius)||!closeFloor(foot,h,tall))return false;
        if(!ring){
            const double front=d.dot(a.axis),side=std::abs(d.dot(a.axis.side()));
            if(stream){
                if(front<-.04||side>radius+.64+.08*front)return false;
            }else if(k==HJack||k==HJester){
                if(front<-.15)return false;
            }else if(front<-.07||side>radius+(a.wolf()?.57:.71)||front<.32*side)return false;
        }
        // Re-evaluate the physical ray at impact, never home towards a
        // target which has already stepped behind a tree or the gate.
        if(bow&&!ground::line(g,a.p,ground::eye(a),a.inside,center,foot+.78,a.goalInside,false))return false;
        return ground::line(g,center,foot+.93,bow?a.goalInside:a.inside,p,h+tall*.54,cave,false);
    };
    // The first contact is the catch. Only the second beat uses the
    // full impulse, so the first cannot knock a stationary victim clear.
    const double ratio=a.wolf()?(a.strong?(part?1.5:.24):.55):
        k==HJack?(part?1.34:a.strong?.44:.82):k==HJester?(bow?1.42:.92):
        k==HHeart?(a.strong?1.94:1.3):.68;
    const double shove=BeastForce[k]*ratio;
    for(int j=0;j<int(actors.size());++j){
        auto& other=actors[j];
        if(j==i||!other.live()||
            (a.wolf()==other.wolf()&&(a.locked!=j||!huntRival(a,other)))||
            !contacts(other.p,other.h,other.height,other.radius,other.inside))continue;
        ++a.swingHits;
        hurt(g,j,power,i,ring?(other.p-center).norm():a.axis,shove);
        if(stream)other.panicUntil=g.tick+61;
    }
    if(noPlayer||!g.onGround()||g.windLift||g.tick-lastRevive<82||
       (!g.alive()&&g.act!=Meditate)||!contacts(g.p,g.h,1.77,.34,g.inside))return;
    if(g.alive()&&rolling(g)){
        ++g.bladeArt.cleanSteps;g.emit(Deflect,g.tool);return;
    }
    const bool blocked=g.alive()&&guarded(g)&&dir(g.face).dot((a.p-g.p).norm())>.29&&g.qi>0;
    ++a.swingHits;
    const bool wasAlive=g.alive();
    const double before=wasAlive?g.blood:g.qi;
    g.damage(power,true,ring?center:a.p,shove);
    if(g.recoilAt==g.tick&&g.recoilRatio>1.)a.connectAt=g.tick;
    if(!wasAlive&&g.state==Ghost){a.notice=-999;a.seen=a.heard=-999;}
    if(blocked){
        if(g.tick-g.begin<=14&&shield(g.kit.armed())){
            ++parries;
            huntRing(g,i,HParryFx,g.p+dir(g.face)*.6,g.h+1.04,.87,dir(g.face));
            a.push=a.push-a.axis*6.32;
        }
    }else if(g.alive()){
        if(stream)g.drain(11.);
    }
    damageAt=g.tick;damageFrom=i;
    a.stats.dealt+=std::max(.0,before-(wasAlive?g.blood:g.qi));++a.stats.duels;
    if(wasAlive&&!g.alive())++a.stats.kills;
}
}

