#include "Hunt.h"
#include "HuntTraits.h"

namespace valley {
void Hunt::populate(Trip& g,const HuntPolicy& wolf,const HuntPolicy& heart){
    *this=Hunt{};
    if(!wolf.valid()||!heart.valid())return;
    wolfNet=&wolf;heartNet=&heart;
    const auto sites=ground::spawn(g,g.seed);
    actors.reserve(sites.size());rings.reserve(128);
    std::vector<int> couriers;
    for(const auto& s:sites){
        const int index=add(g,s.type,s.p,s.inside);
        if(index<0)continue;
        auto& a=actors[index];
        a.nextThink=g.tick+(index*5)%HuntStride;
        a.clipStart=g.tick-a.random.choose(108);
        // Preallocate real, recoverable supplies at birth. Neither changing
        // form nor crossing the shore can re-roll the original haul.
        if(!a.inside&&lake::island(a.home)<=0.){
            if(a.type==HWolf)a.seedItem=Iron;
            if(a.type==HHeart)a.seedItem=Thread;
            if(a.type==HJack)a.bounty=Thread;
            if(a.type==HQueen)couriers.push_back(index);
        }
    }
    // Only two extra crystals per valley. Don't perturb policy sampling.
    Random allot{g.seed^0xd9311a5bu};
    for(int j=0;j<2&&!couriers.empty();++j){
        const int pick=allot.choose(int(couriers.size()));
        actors[couriers[pick]].bounty=Jade;
        couriers[pick]=couriers.back();couriers.pop_back();
    }
}

namespace {
void wander(HuntActor& a,int now){
    if(now<a.roamUntil&&(a.roam-a.p).len2()>sq(.86)&&a.nav.trapped<.65)return;
    const double d=(a.p-a.home).len();
    const double direction=d>24.?(a.home-a.p).angle()+a.random.range(-.71,.71):
        a.face+a.random.range(-1.48,1.48);
    a.roam=limit(a.p+dir(direction)*a.random.range(5.,12.),3.4);
    if(a.inside)a.roam=lake::confine(a.roam);
    a.roamUntil=now+110+a.random.choose(120);
}
int strideClip(const HuntActor& a,bool fast){
    if(!a.wolf()&&a.type!=HJester)return a.item?HCarry:HGlide;
    if(!fast)return HWalk;
    if(a.type==HJester||a.v.len2()>sq(4.33))return HRun;
    return HTrot;
}
}
void Hunt::advance(Trip& g,int i){
    auto& a=actors[i];
    const int now=g.tick;
    const bool changed=a.decision!=a.delivered;
    a.delivered=a.decision;
    if(a.delayedDrop>=0&&now>=a.delayedDrop)spill(g,i,false);
    if(a.commit>=0&&now>=a.commit)digest(g,i);
    const bool sidestep=a.action==HLeft||a.action==HRight;
    if(changed&&a.striking()&&a.canCancel(now)&&(sidestep||a.action==HRetreat)){
        a.qi-=8.;a.lastSpend=now;++a.stats.cancels;
        a.attack=-1;a.windup=a.ranged=false;a.impactAt=-1;a.busy=now;
        // Preserve the original ready time. This buys motion, never extra attacks.
    }
    if(a.striking()){
        combat(g,i);return;
    }
    if(a.ritual()&&!fruit(a.item)){
        if(a.wolf()){
            if(a.clip==HStalk&&now>=a.unlock)huntClip(a,HSwallow,now,true);
            if(a.maxBarrier==0.&&now-a.ritualStart>=62){
                a.maxBarrier=a.barrier=huntResolve(a);++a.stats.guards;
                huntClip(a,HDigest,now,true);
                huntRing(g,i,HGlowFx,a.p,a.h+.67,1.35);
            }
        }else if(now-a.panicHit>107)a.disruption=std::max(0.,a.disruption-Step*25.);
    }
    if(now<a.busy){a.v={};return;}
    if(changed){
        if(sidestep&&a.wolf()&&a.foe!=-1&&a.qi>=6.&&now>=a.sideReady){
            a.qi-=6.;a.lastSpend=now;a.sideUntil=now+18;a.sideReady=now+51;
            ++a.stats.bursts;
        }
        if(a.action==HTake&&a.loot>=0){
            collect(g,i);
            if(a.item){huntClip(a,a.wolf()?HIdle:a.type==HJester?HCrouch:HCarry,now);a.v={};return;}
        }
        if(a.action==HEat&&a.item&&now>=a.ritualUntil){
            beginRitual(g,i);
            return;
        }
        if(a.action==HDrop&&a.item&&a.item!=Prism){
            spill(g,i,false);a.v={};a.busy=now+14;
            huntClip(a,restClip(a.type),now);return;
        }
        if((a.action==HStrike||a.action==HSpecial||a.action==HBreak)&&now>=a.ready){
            beginAttack(g,i,a.action==HBreak,a.action==HSpecial);
            if(a.striking())return;
        }
    }
    V target=a.p;
    bool cave=a.inside,fast=true,watch=false;
    double pace=huntPace(a.type),stop=.09;
    const V toFoe=a.enemyPos-a.p;
    if(a.route.following&&now<a.route.until&&!a.inside){
        target=a.route.goal;
        stop=.48;
    }else switch(a.action){
        case HExplore:
            wander(a,now);
            target=a.roam;pace=a.wolf()?2.72:a.type==HJester?1.54:2.24;
            fast=a.wolf();break;
        case HSeek:
            if(a.loot>=0){target=a.lootPos;cave=a.lootInside;stop=huntPickRange(a)-.56;}break;
        case HToVein:
            if(validNode(g,a.ore)){
                target=a.orePos;cave=a.oreInside;
                stop=g.nodes[a.ore].rad+a.radius+.79;
            }break;
        case HJoin:case HScreen:
            if(a.ally>=0){
                target=a.allyPos;cave=a.allyInside;stop=a.radius+1.06;
                if(a.action==HScreen&&a.foe!=-1){
                    const V across=a.enemyPos-a.allyPos;
                    target+=across.norm()*std::min(2.7,across.len()*.54);
                    stop=.26;watch=true;
                }
            }break;
        case HSwitch:
            if(a.foe!=-1){
                turnHunter(a,toFoe.angle(),.25);a.v={};huntClip(a,restClip(a.type),now);
                return;
            }break;
        case HClose:
            if(a.foe!=-1){
                target=a.enemyPos;cave=a.enemyInside;stop=a.radius+.79;
                // Nose-to-nose rivals can already bite at this separation.
                // Avoid running in place against the resting wolf's shell.
                if(a.wolf()&&a.foe>=0&&actors[a.foe].wolf())
                    stop=std::max(stop,1.53+actors[a.foe].radius);
                watch=true;
            }break;
        case HRetreat:case HLeft:case HRight:
            if(a.foe!=-1){
                V away=-toFoe.norm();
                if(a.action!=HRetreat)away=away.side()*(a.action==HLeft?1.:-1.);
                target=a.p+away*3.35;
                pace*=a.action==HRetreat?.92:now<a.sideUntil?1.37:.78;
                watch=!a.wolf()&&a.type!=HJester;
            }break;
        case HSearch:
            if(a.foe==-1){
                if(a.seen>=a.heard){target=a.trace;cave=a.traceInside;}
                else {target=a.sound;cave=a.heardInside;}
                stop=.54;
            }break;
        default:break;
    }

    const bool moving=(target-a.p).len2()>sq(stop);
    if(moving){
        a.goal=target;a.goalInside=cave;
        if(a.item)pace*=a.wolf()?.83:a.type==HJester?.80:.64;
        if(now<a.panicUntil)pace*=.61;
        if(now<a.beamSlowUntil)pace*=.75;
        const V want=target-a.p;
        turnHunter(a,watch?toFoe.angle():want.angle(),.20);
        if(!watch&&dir(a.face).dot(want.norm())<.14)pace*=.24;
        if(ground::move(g,a,target,cave,pace,Step)){
            if(!watch)turnHunter(a,a.v.angle(),.118);
            huntClip(a,strideClip(a,fast),now);return;
        }
    }
    if(a.foe!=-1)turnHunter(a,toFoe.angle(),.146);
    else if(a.action==HWait&&a.seen<now-65&&a.heard<now-64){
        const int phase=(now+i*43)%(204+13*(i%5));
        if(phase<36){
            const double side=((now+i*43)/(204+13*(i%5))+i)%2?1.:-1.;
            a.face=wrapped(a.face+side*.053*std::sin(Pi*phase/36.));
        }
    }
    a.v={};
    if(a.wolf()&&(a.clip==HRun||a.clip==HTrot)){
        huntClip(a,HStop,now);return;
    }
    if(a.clip==HStop&&a.age(now)<30)return;
    const int idle=a.wolf()||a.type==HJester?HIdle:a.item?HCarry:a.foe==-1?HHover:HWatch;
    huntClip(a,idle,now);
}

void Hunt::separate(Trip& g,int i){
    auto& a=actors[i];
    V apart{};
    auto avoid=[&](V p,double h,double r,bool inside,int identity){
        V d=a.p-p;
        if(a.inside!=inside||(d.len2()>=sq(a.radius+r))||std::abs(h-a.h)>1.34)return;
        const double len=d.len();
        const V unit=len<.0001?dir(double(i+identity+5))*(identity<i?1.:-1.):d/len;
        apart+=unit*std::min(.16,(a.radius+r-len)*(identity<0?.90:.42));
    };
    if(!noPlayer&&g.alive()&&!g.windLift)avoid(g.p,g.h,.34,g.inside,HunterPlayer);
    for(int j=0;j<int(actors.size());++j)if(i!=j){
        const auto& b=actors[j];
        if(!b.live())continue;
        const V d=b.p-a.p;
        if(d.len2()>=sq(2.55))continue;
        double gap=b.radius;
        if(a.wolf()&&b.wolf()){
            // Keep flank-to-flank widths unchanged. The muzzle and chest
            // extend beyond the circular navigation footprint. Project the
            // forebody along the contact normal only, leaving room to pass.
            const V n=d.len2()>.0001?d.norm():V{1.,0.};
            auto fore=[](const HuntActor& body,V toward){
                const double u=std::max(0.,dir(body.face).dot(toward));
                return (body.type==HWolf?.35:.46)*u*u;
            };
            gap+=fore(a,n)+fore(b,-n);
        }
        avoid(b.p,b.h,gap,b.inside,j);
    }
    if(apart.len2()>.000016){
        const V save=a.v;
        ground::push(g,a,apart,Step);
        a.v=save;
    }
}

void Hunt::step(Trip& g){
    g.regrow();
    if(actors.empty())return;
    const int now=g.tick;
    const bool flying=noPlayer&&g.fieldTrip&&(g.state==Sky||g.state==Land);
    if(!external&&!flying&&(!g.onGround()||g.windLift))return;
    if(!external){
        if(!rings.empty())rings.erase(std::remove_if(rings.begin(),rings.end(),
            [now](const HuntRing& f){return now-f.tick>82;}),rings.end());
        if(awakened<0)awakened=now;
    }
    if(!noPlayer&&g.onGround()&&!g.windLift){
        if(g.alive()&&now>noiseAt&&
            (now==g.lastStep||now==g.lastStrike||now==g.lastShot||now==g.scanStart)){
            noiseAt=now;
            const bool loud=now==g.lastStrike||now==g.lastShot||now==g.scanStart;
            noise(g,g.p,g.inside,loud?27.:g.duck?2.:g.slow?5.:g.depth()>.2?17.:11.);
        }
    }
    if(!shots.empty())fly(g);
    if(!external&&!flying)signal(g);
    // Observe everyone before advancing anyone. An actor can never read
    // a movement this tick simply because it has a higher spawn index.
    if(!external)for(int i=0;i<int(actors.size());++i){
        auto& a=actors[i];
        if(!a.live())continue;
        const double d=(g.p-a.p).len2();
        if(d<sq(87.)||now<a.alertUntil||a.item==Prism||a.boss()||now-a.hurt<260||now<a.busy)a.lastActive=now;
        if(d>sq(122.)&&now-a.lastActive>300&&a.awake){
            a.awake=false;a.v={};huntClip(a,restClip(a.type),now);a.brain={};
        }
        if(!a.awake&&now>=a.alertUntil&&d>sq(87.)&&a.item!=Prism&&!a.boss()&&now-a.hurt>=260)continue;
        a.awake=true;
        if(now<a.nextThink)continue;
        a.nextThink=now+HuntStride;
        HuntObs obs;
        observe(g,i,obs);
        const auto* net=a.wolf()?wolfNet:heartNet;
        if(net&&net->valid())order(i,net->pick(obs,a.brain,float(a.random.unit())));
        if(a.route.until>=0)navigate(g,i,obs);
    }

    const int n=int(actors.size());
    const int offset=(now/HuntStride)%n;
    for(int k=0;k<n;++k){
        const int i=(k+offset)%n;
        auto& a=actors[i];
        if(!a.live()||(!external&&!a.awake))continue;
        const V before=a.p;
        a.lastTick=now;
        advance(g,i);
        // Being hit must not prevent an exhausted creature from ever retaliating.
        if(now>=a.busy&&now-a.lastSpend>66&&now-a.lastStrike>66)
            a.qi=std::min(a.maxQi,a.qi+Step*8.);
        if(a.ritual()&&!fruit(a.item)){a.v=a.push={};continue;}
        if(a.push.len2()>.00001){
            const V save=a.v;
            ground::push(g,a,a.push*Step,Step);a.v=save;
            a.push=a.push*.895;
        }
        separate(g,i);
        a.stats.walked+=(a.p-before).len();
        a.lastP=before;
    }
}
}
