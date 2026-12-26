#include "Trail.h"
#include "SlopeStride.h"
#include "StepCurves.h"
namespace valley {
double stepSpan(double speed,bool duck,double sideways){
    const double extension=smooth(1.75,5.22,speed);
    double step=duck?.586:blend(.795,1.64,extension);
    // Shorten at walking starts, when side-stepping, and on difficult slopes.
    return step*(.688+.312*smooth(.08,1.49,speed))*(1.-.19*sideways);
}
void Swordplay::locomotion(Trip& g,const Controls& c){
    const int t=g.tick,a=age(t);
    const V start=g.p;
    const double speed0=g.v.len(),depth=g.depth(),oldHeight=g.h;
    const bool wasGround=g.grounded()&&g.vz>=-.001;
    bool stable=wasGround;
    if(wasGround){groundTick=t;airSpent=false;secondStep=false;leafUsed=false;}
    if(readyJump==t){
        g.vz=5.63;g.h+=.019;g.scaling=false;stable=false;groundTick=-100;
        sinceTakeoff=t;g.emit(Jump);readyJump=-100;
    }
    const bool aimAtPost=lock&&target(g);
    const bool facing=aimAtPost||defending()||charging()||stream();
    const bool advancing=c.wish.len2()>.02;
    g.duck=c.crouch&&stable&&!busy()&&readyJump<0;
    g.slow=c.walk;
    double speed=g.duck?1.16:c.walk?1.64:5.22;
    V request=c.wish;
    if(facing){
        desiredYaw=aimAtPost?(g.nodes[postIndex].p-g.p).angle():c.aim;
        speed=std::min(speed,defending()?1.66:charging()?0.:3.59);
    }else if(advancing&&!swing()&&!evade()&&!hurt())desiredYaw=c.wish.angle();
    else if(!swing())desiredYaw=g.face;
    const double yawDiff=wrapped(desiredYaw-g.face);
    double maxTurn=stable?.188:.094;
    if(swing())maxTurn=a<move().load?.294:a<move().hit?.119:.011;
    else if(aimAtPost)maxTurn=.215;
    else if(charging()||defending())maxTurn=.174;
    const double turnAmt=clip(yawDiff*(swing()?.424:.228),-maxTurn,maxTurn);
    g.face=wrapped(g.face+turnAmt);
    if(!facing&&!swing()&&!evade()&&advancing){
        const double d=wrapped(c.wish.angle()-g.face);
        // Load the supporting leg and plant a pivot before accelerating in reverse.
        if(stable)speed*=1.-.924*smooth(.71,2.5,std::abs(d));
        request=dir(g.face+d*(stable?.61:.91))*std::min(1.,c.wish.len());
    }
    double waterFactor=g.wadePace(c,depth,stable&&advancing&&!g.duck&&!c.walk&&!busy()&&!facing);
    speed*=waterFactor;
    V gradeAt=supportGrade(g,start,.65);
    const double grade=clip(gradeAt.dot(request),-2.1,3.);
    speed*=blend(1.,.91,smooth(.19,1.07,grade))/std::sqrt(1.+sq(grade)*(grade<0.?.28:.80));
    if(sustained())speed*=orbit()?.38:.24;
    else if(swing())speed*=smooth(move().pass+1.,move().total,a)*.83;
    if(evade()||hurt())speed=0.;
    const V wish=request*speed;
    if(charging()&&stable){
        g.v=g.v*.45;
    }else if(evade()){
        double d=ease((a+1.)/20.)-ease(double(a)/20.);
        g.v=dodgeAxis*(move().reach*Hz*d*waterFactor*(stable?1.:.85));
        if(!stable&&a<7)g.vz=std::max(-.5,g.vz);
    }else if(hurt()){
        g.v=g.dirMove*(3.08*sq(1.-clip(a/15.)));
    }else if(sustained()){
        // No per-loop root displacement. Allow deliberate steering without
        // driving a stationary player into the target or through the gate.
        g.v+=(wish-g.v)*.23;
    }else if(swing()){
        // Match the source root track, bounded by the actual swept collision.
        // The second half of the turn continues the first, including its velocity.
        const auto& m=move();
        auto sampleDelta=[&](const auto& keys,int i){
            auto at=[&](double t){
                constexpr int last=int(sizeof(keys)/sizeof(keys[0]))-1;
                const double q=clip(clipTime(t),0.,double(last));
                const int k=std::min(int(q),last-1);
                return blend(keys[k],keys[k+1],q-k);
            };
            return at(i+1.)-at(i);
        };
        double delta=0.;
        switch(form){
            case FormSword::Hew:delta=sampleDelta(advance::Chop,a);break;
            case FormSword::Crush:delta=sampleDelta(advance::Overhead,a);break;
            case FormSword::Gale:delta=sampleDelta(advance::Slash,a+12);break;
            case FormSword::Downstroke:case FormSword::Reversal:delta=sampleDelta(advance::Slash,a);break;
            case FormSword::Cross:case FormSword::Backhand:delta=sampleDelta(advance::Return,a);break;
            case FormSword::Point:case FormSword::Sweep:delta=sampleDelta(advance::Turn,a+(form==FormSword::Point?0:31));break;
            case FormSword::Chase:case FormSword::SlipCut:delta=sampleDelta(advance::Rush,a)*.80;break;
            case FormSword::Cleave:case FormSword::Plunge:case FormSword::Rising:
                delta=sampleDelta(advance::Overhead,a+(form==FormSword::Rising?7:20));break;
            case FormSword::SkyCut:delta=sampleDelta(advance::Slash,a+3)*.35;break;
            default:break;
        }
        V carry{};
        if(form!=FormSword::Sweep&&a<4)carry=g.v*.46;
        if(!stable&&form==FormSword::SkyCut)carry=g.v*.916+request*.18;
        const V motion=carry+dir(g.face)*(delta*Hz*waterFactor*(stable?1.:.46));
        const double leave=smooth(m.pass+1.,m.pass+12.,a);
        g.v=motion*(1.-leave)+(g.v+(wish-g.v)*.27)*leave;
        if(form==FormSword::Plunge&&!stable){
            if(a<4)g.vz=std::min(.52,std::max(.04,g.vz));
            else if(a<=m.hit+2)g.vz=-clip((g.h-g.height(g.p))*Hz/std::max(1,m.hit-a+1),1.,10.6);
        }
        if(form==FormSword::SkyCut&&!stable&&a<5)g.vz=std::max(g.vz,-.41);
    }else{
        const double change=!stable?.057:!advancing?(speed0>2.?.174:.233):g.duck?.187:c.walk?.226:.16;
        g.v+=(wish-g.v)*change;
        if(!advancing&&g.v.len2()<.00018)g.v={};
    }
    // The watershed owns rock support, energy, the
    // irregular boundary and gravity. Advance that solver once per tick.
    // Do not integrate gravity in the sweep subdivisions.
    const V plan=g.v*Step;
    const int slices=std::max(1,int(std::ceil(plan.len()/.065)));
    V dest=start;
    for(int i=0;i<slices;++i){
        V attempt=dest+plan/double(slices);
        if(slices>1)g.slide(attempt,oldHeight);
        if(target(g)){
            const V centre=g.nodes[postIndex].p,delta=attempt-centre;
            if(delta.len2()<sq(TrainingClearance))
                attempt=centre+(delta.len2()<.0001?-dir(g.face):delta.norm())*TrainingClearance;
        }
        dest=attempt;
    }
    const bool displaced=g.fieldTrip&&g.recoilVelocity.len2()>1.e-5;
    g.traverse(dest,c,stable);
    // The wall runner may release the lip within 9 mm of the surface.
    // Seat the soles on that last sliver, preserving the vertical speed
    // limit and keeping steep rock walls out of the correction.
    if(g.scaling){
        const double gap=g.height(g.p)-g.h;
        if(gap>0.&&gap<=.0091)g.h+=gap;
    }
    if(!g.scaling&&!displaced){
        const V resolved=(g.p-start)*double(Hz);
        if(stable||evade()||swing()||hurt())g.v=resolved;
        if(g.v.len2()>plan.len2()*Hz*Hz)g.v=g.v.norm()*(plan.len()*Hz);
    }
    if(g.grounded()&&g.vz>=-.001)groundTick=t;
    double moved=(g.p-start).len();
    if(g.scaling||(stable&&g.grounded()))moved=std::hypot(moved,.78*std::min(.13,std::abs(g.h-oldHeight)));
    const double speedNow=moved*Hz;
    g.distance+=moved;g.stride+=moved;
    accel=blend(accel,clip((speedNow-lastSpeed)*Hz,-15.,15.),.231);
    lastSpeed=speedNow;
    if(speedNow>.08)strideDir=g.v.norm();
    const double sideways=std::abs(dir(g.face).side().dot(strideDir));
    if(!g.swimming()&&g.grounded()&&stable&&!evade()&&!hurt()&&(!swing()||a>move().pass)&&moved>.00081){
        const double length=stepSpan(speedNow,g.duck,sideways);
        const double phase=g.walked;
        g.walked+=advanceFeet(g,moved,length);
        if(std::floor(g.walked)>std::floor(phase)&&t-g.lastLanding>8&&t-g.lastStep>7){
            g.lastStep=t;g.emit(Foot,crossing(g.p)?3:depth>.055?2:g.duck?0:1);
        }
    }
    if(g.grounded()&&gradeAt.len()<.49&&depth<.6&&!g.scaling)g.safeAt=g.p;
}
}
