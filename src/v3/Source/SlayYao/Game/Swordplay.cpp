#include "Swordplay.h"
#include "Trail.h"

namespace valley {
using FormId=FormSword;
using InputId=RequestSword;
bool Swordplay::target(const Trip& g)const{
    return training&&postIndex>=0&&postIndex<int(g.nodes.size())&&g.nodes[postIndex].kind==Kind::Stake;
}
void Swordplay::trainingPost(Trip& g,bool on){
    // The optional post is separate from quest objects. Reuse its one slot.
    lock=false;returnFire=false;sentryAt=-1;sentryStrike=-200;stunUntil=0;
    if(target(g)){
        auto& former=g.nodes[postIndex];former=Node{};former.stock=0;
        if(g.pointed==postIndex)g.pointed=-1;
    }
    training=false;
    if(!on)return;
    V where;bool valid=false;
    for(int k=0;k<48&&!valid;++k){
        double a=g.aim+(k%2?-1.:1.)*(k/2%8)*.136;
        double d=k<16?1.61:k<32?2.17:1.17;
        where=g.p+dir(a)*d;
        if(border(where)<1.31||crossing(where))continue;
        if(g.terrain->blocked(where,g.height(where),1.74,.44)||g.terrain->wet(where)>.27)continue;
        if(std::abs(g.height(where)-g.h)>.44||g.terrain->gradient(where).len()>.43)continue;
        if(!g.terrain->visible(g.p,g.h+.92,where,g.height(where)+.93,false))continue;
        valid=true;
    }
    if(!valid){g.emit(Blocked);return;}
    if(postIndex<0||postIndex>=int(g.nodes.size()))postIndex=g.add(where,Kind::Stake,Thread,0,320,.258);
    else g.nodes[postIndex]=Node{where,Kind::Stake,Thread,0,320,320,.258};
    training=true;lock=true;focusYaw=(where-g.p).angle();sentryAim=(g.p-where).norm();
    until=g.tick+132;g.emit(Chime);
}
void Swordplay::clear(Trip& g){
    trainingPost(g,false);
    const int slot=postIndex;*this=Swordplay{};enabled=true;postIndex=slot;
    desiredYaw=g.face;strideDir=dir(g.face);g.start(Free);g.v={};g.vz=0.;
    g.scaling=false;g.incline=0.;g.scramble=0.;g.climbStart=g.climbTop=g.h;
    g.hitStop=0;g.duck=false;g.lastLanding=-300;g.walked=.41;g.lastStep=g.tick;
    g.aim=g.face;g.pointed=-1;
}
double Swordplay::warn(const Trip& g)const{
    if(!returnFire||sentryAt<0||g.tick<stunUntil||!target(g))return 0.;
    return clip(1.-(sentryAt-g.tick)/38.)*smooth(15.,0.,double(g.tick-sentryAt));
}
void Swordplay::enter(Trip& g,FormId m){
    const int t=g.tick;
    from=pose;form=m;entry=t;scored=false;
    const int arm=g.kit.armed();
    swift=g.fieldTrip&&(arm==Thin||arm==Shower)&&
        (m==FormId::Downstroke||m==FormId::Backhand||m==FormId::Chase||m==FormId::SlipCut);
    const auto& f=move();
    if(m==FormId::Idle){g.start(Free);return;}
    if(!drawn&&!evade()&&!hurt()){
        drawn=true;unsheathe=t;g.emit(Elect,Thin);
    }
    if(swing()){
        ++series;
        g.start(Cut,f.total);g.when=t+f.hit;g.tool=g.fieldTrip?g.kit.armed():int(Thin);
        linkUntil=t+f.link+11;
        if(form==FormId::Downstroke||form==FormId::Hew)chain=1;
        else if(form==FormId::Backhand)chain=2;
        else if(form==FormId::Point)chain=3;
        else chain=0;
        if(m==FormId::SkyCut||m==FormId::Plunge)airSpent=true;
        if(m==FormId::Reversal)counterUntil=-100;
    }else if(charging()){
        charged=false;heavyPower=0.;g.start(Wind,f.total);g.tool=g.fieldTrip?g.kit.armed():int(Thin);
    }else if(defending()){
        guardAt=t;g.start(Guarding,f.total);g.tool=Thin;g.emit(ShieldUp,Thin);
    }else if(evade()){
        evadeReady=t+30;chain=0;g.start(Roll,f.total);g.emit(Dash);evaded=t;
        if(!g.grounded())secondStep=true;
    }else if(hurt()){
        g.start(Hurt,f.total);chain=0;g.emit(PulseHurt);
    }
    if(!defending())until=t+f.total+105;
    else until=t+108;
    desiredYaw=orbit()?g.face:lock&&target(g)?(g.nodes[postIndex].p-g.p).angle():g.aim;
}
void Swordplay::tick(Trip& g,const Controls& c,BladeSampler* sampler){
    const int t=g.tick;
    const bool ground=g.grounded()&&g.vz>=-.001;
    if(c.training)trainingPost(g,!target(g));
    if(c.spar){
        if(!target(g))trainingPost(g,true);
        if(target(g)){
            returnFire=!returnFire;sentryAt=returnFire?t+82:-1;sentryStrike=-200;
            if(returnFire){lock=true;g.emit(Chime);}
        }
    }
    if(c.lockTarget&&target(g))lock=!lock;
    if(target(g)){
        V to=g.nodes[postIndex].p-g.p;
        if(to.len2()>sq(8.1)||!g.terrain->visible(g.p,g.h+1.1,g.nodes[postIndex].p,g.height(g.nodes[postIndex].p)+1.,false))lock=false;
        if(lock)focusYaw=to.angle();
    }else lock=false;
    if(c.draw&&!busy()){
        pinned=!drawn;
        if(!pinned)lock=false;
        drawn=pinned;until=t+109;unsheathe=t;g.emit(Elect,Thin);
    }
    int a=age(t);
    // These are live held attacks. Releasing, being interrupted, or losing
    // the weapon ends contact immediately, including on a loop boundary.
    const int arm=g.fieldTrip?g.kit.armed():Nothing;
    const bool holding=c.powerHeld&&continuousBlade(arm);
    if(sustained()){
        const bool renew=a>=move().total;
        const bool active=holding&&arm==(stream()?Shower:Wheel);
        const bool empty=orbit()?g.qi<=0.:(renew&&g.qi<StreamFee);
        if(!active||empty){
            if(active&&empty)g.emit(NoMana);
            enter(g,FormId::Idle);
        }else if(renew){
            enter(g,orbit()?FormId::Orbit:form==FormId::StreamOut?FormId::StreamBack:FormId::StreamOut);
        }
        a=age(t);
    }
    // A continuous spinning finish contains two sweeps. Begin a fresh
    // contact interval halfway through without restarting the animation.
    if(form==FormId::Point&&a>=31){enter(g,FormId::Sweep);a=0;}
    if(busy()&&!defending()&&!charging()&&a>=move().total)enter(g,FormId::Idle);
    if(!busy()&&t>linkUntil)chain=0;
    if(drawn&&!busy()&&!pinned&&!lock&&t>until)drawn=false;
    // If a heavy attack was explicitly queued during recovery, keep the
    // request alive while the key is physically down. Consume it once.
    if(next==InputId::Heavy&&c.powerHeld)bufferEnd=t+5;
    if(t>bufferEnd)next=InputId::None;
    auto queue=[&](InputId kind,int keep){
        next=kind;bufferEnd=t+keep;
    };
    // Accept one late follow-up. Dodges have priority over a buffered strike.
    if(c.press)queue(InputId::Light,23);
    if(c.power)queue(InputId::Heavy,20);
    if(next==InputId::Heavy&&continuousBlade(arm)&&!holding)next=InputId::None;
    if(c.jump)queue(InputId::Leap,8);
    if(c.dash)queue(InputId::Evade,10);
    a=age(t);
    const bool retract=swing()&&form!=FormId::Point&&a>=move().pass+1;
    const bool mobile=!busy()||charging()||defending()||retract||(evade()&&a>=16)||(hurt()&&a>=19);
    const bool canLink=!busy()||defending()||(swing()&&a>=move().link)||(evade()&&a>=13);
    if(next==InputId::Evade&&mobile&&t>=evadeReady&&(ground||!secondStep)){
        dodgeAxis=c.wish.len2()>.015?c.wish.norm():-dir(lock?focusYaw:g.face);
        next=InputId::None;readyJump=-200;enter(g,FormId::Evade);
    }else if(next==InputId::Leap&&mobile&&readyJump<0&&(ground||t-groundTick<=5)){
        next=InputId::None;readyJump=t+3;chain=0;
        if(busy())enter(g,FormId::Idle);
    }else if(next==InputId::Leap&&mobile&&!ground&&!leafUsed&&readyJump<0&&t-groundTick>5&&
             t-sinceTakeoff>=6&&g.h-g.height(g.p)>.12){
        // A separate press once clear of the ground exchanges the two feet.
        // The second arc restores one aerial strike. It cannot refresh dash
        // or be repeated until the player has actually landed.
        next=InputId::None;chain=0;leafUsed=true;leafAt=t;airSpent=false;
        if(busy())enter(g,FormId::Idle);
        // The exchange changes which foot will take the landing. Advance
        // by one footfall without a sound or a distance impulse.
        g.walked+=1.;
        g.vz=4.72;
        g.cue(Jump,g.p,g.h+.117,Thread,2);
    }else if(charging()&&g.fieldTrip){
        g.channelEdge(c);
    }else if(charging()){
        heavyPower=smooth(6.,37.,a);
        until=t+116;
        if(heavyPower>.999&&!charged){charged=true;g.emit(FullCharge,Thin);}
        if(!c.powerHeld||a>=move().total-1){
            enter(g,a<10?(chain==1||chain==3?FormId::Cross:FormId::Rising):FormId::Cleave);
            next=InputId::None;
        }
    }else if(canLink&&readyJump<0&&(next==InputId::Light||next==InputId::Heavy)&&
            (ground||!airSpent)){
        const bool strong=next==InputId::Heavy;
        next=InputId::None;
        FormId style=FormId::Downstroke;
        const bool great=g.fieldTrip&&greatBlade(g.kit.armed());
        if(!ground)style=(strong||great)?FormId::Plunge:FormId::SkyCut;
        else if(strong&&holding){
            if(g.qi<(arm==Shower?StreamFee:OrbitRate*Step)){g.emit(NoMana);style=FormId::Idle;}
            else{
                g.charge=g.intensity=heavyPower=0.;g.chargedSwing=-1;charged=false;
                style=arm==Shower?FormId::StreamOut:FormId::Orbit;
            }
        }else if(t<=counterUntil)style=FormId::Reversal;
        else if(strong&&(c.powerHeld||g.fieldTrip))style=FormId::Coil;
        else if(strong)style=chain==1||chain==3?FormId::Cross:FormId::Rising;
        else if(great)style=(chain==1&&t<=linkUntil)?FormId::Crush:FormId::Hew;
        else if(evade()||t-evaded<34)style=FormId::SlipCut;
        else if(t<=linkUntil&&(chain==1||chain==2))style=chain==1?FormId::Backhand:FormId::Point;
        else if(g.v.len()>3.39&&!lock)style=FormId::Chase;
        enter(g,style);
    }else if(c.guard&&ground&&mobile&&!defending()&&readyJump<0){
        enter(g,FormId::Guarding);
    }else if(defending()){
        until=t+109;
        if((!c.guard&&a>=7)||!ground)enter(g,FormId::Idle);
    }
    if(lock&&!drawn&&!busy()){drawn=true;unsheathe=t;}
    if(!busy()&&drawn&&t>until&&!pinned&&!lock)drawn=false;
    if(orbit())g.drain(OrbitRate*Step);
    if(swing()&&age(t)==move().load-2)g.emit(Swing,weighty()?Heavy:Thin,int(form));
    locomotion(g,c);
    pose=sample(g,age(t));
    if(!busy()&&drawn){
        pose.z+=.01*std::sin(t*.051);
        if(g.duck){pose.z-=.041;pose.x+=.161;pose.el+=13.;pose.lx+=.053;}
    }
    lastEdge=edge;
    if(sampler&&(!g.fieldTrip||swing()))edge=sampler->measureBlade(g);
    else edge=swordLine(pose,g.p,g.h,g.face,g.fieldTrip&&greatBlade(g.kit.armed())?HeavyTip:Tip);
    if(t-unsheathe<=0)lastEdge=edge;
    if(g.fieldTrip)g.tapVein();
    else resolve(g);
}
namespace {
BladePoint lerpPoint(BladePoint a,BladePoint b,double u){return {a.xy+(b.xy-a.xy)*u,blend(a.z,b.z,u)};}
}
void Swordplay::resolve(Trip& g){
    const int t=g.tick;
    if(!target(g))return;
    Node& post=g.nodes[postIndex];
    V to=post.p-g.p;
    const double ground=g.height(post.p),d=to.len();
    g.pointed=postIndex;
    if(!post.hp){
        if(t-post.last>73&&d>post.rad+.335){
            post.hp=post.max;post.lastDamage=0;stunUntil=t+29;sentryAt=t+113;
            g.cue(Chime,post.p,ground+1.,Thread);
        }
        return;
    }
    if(!scored&&inArc(t)&&d<2.48&&g.terrain->visible(g.p,g.h+1.1,post.p,ground+1.,false)){
        // Sweep through last tick's arc at four intermediate moments. Tests
        // are against a vertical capsule, not a cone in front of the player.
        for(int part=0;part<=4&&!scored;++part){
            const double u=part*.25;
            BladeLine segment{lerpPoint(lastEdge.grip,edge.grip,u),lerpPoint(lastEdge.tip,edge.tip,u)};
            // Interpolate the blade's axis on its sphere. A simple tip chord
            // cuts through the inside of a fast slash and loses reach.
            V delta=segment.tip.xy-segment.grip.xy;
            double dz=segment.tip.z-segment.grip.z;
            const double radius=std::sqrt(delta.len2()+dz*dz);
            if(radius<.35)continue;
            const double scale=Tip/radius;
            segment.tip={segment.grip.xy+delta*scale,segment.grip.z+dz*scale};
            for(int j=0;j<=16;++j){
                auto p=lerpPoint(segment.grip,segment.tip,.069+.931*j/16.);
                const double offset=p.z-clip(p.z,ground+.29,ground+1.58);
                if((p.xy-post.p).len2()+offset*offset>sq(post.rad+.067))continue;
                int value=int(g.attackPower(Thin,move().multiplier*(form==FormId::Cleave?1.+.94*heavyPower:1.)));
                post.lastDamage=std::min(post.hp,value);post.hp-=post.lastDamage;post.last=t;
                ++g.hits;lastSuccess=g.lastStrike=t;scored=true;
                g.hitStop=value>48?4:2;
                g.cue(Hit,p.xy,p.z,Thin,post.lastDamage);
                if(!post.hp)g.cue(Broken,post.p,ground+1.,Thread);
                if(form==FormId::Reversal){stunUntil=t+43;sentryAt=t+124;}
                break;
            }
        }
    }
    if(!post.hp||!returnFire||t<stunUntil)return;
    if(d>3.9){
        sentryAt=t+87;return;
    }
    if(sentryAt<0)sentryAt=t+87;
    if(sentryAt-t>=16&&t-sentryStrike>25){
        sentryAim=(-to).norm();
        sentryReach=clip(d,.86,2.14);
    }
    if(t==sentryAt-38)g.cue(Warning,post.p,ground+1.36,Thread);
    if(t!=sentryAt)return;
    sentryStrike=t;
    const bool aimed=dir(g.face).dot(to.norm())>.29;
    const bool inRange=d<2.14&&(-to).norm().dot(sentryAim)>.56&&g.h-ground<.81;
    bool slipped=t-evaded>=1&&t-evaded<=14;
    bool parried=defending()&&aimed&&t-guardAt<10;
    perfect=false;
    if((inRange&&parried)||(slipped&&d<2.48&&t-evaded<=9)){
        perfect=true;flash=t;counterUntil=t+38;stunUntil=t+33;
        if(parried)++cleanBlocks;else ++cleanSteps;
        g.hitStop=4;g.emit(Deflect,Thin,1);
    }else if(inRange&&defending()&&aimed){
        flash=t;g.hitStop=2;g.emit(Deflect,Thin,0);
    }else if(inRange&&!slipped){
        g.dirMove=(-to).norm();next=InputId::None;readyJump=-200;
        ++received;sting=t;enter(g,FormId::Recoil);g.hitStop=2;
    }else g.cue(Swing,post.p,ground+1.,Thin);
    sentryAt=t+126;
}
}
