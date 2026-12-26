#include "Trail.h"
#include "Contacts.h"
namespace valley {
namespace {
// Restrict only motion pointing out of the watershed. Tangential movement and
// downhill escape stay possible at every point of the irregular rim.
V alongEdge(V from,V to){
    constexpr double outside=.46;
    double near=border(from);
    if(near>3.)return to;
    V normal{border(from+V{.13,0})-border(from-V{.13,0}),border(from+V{0,.13})-border(from-V{0,.13})};
    normal=normal.norm();
    double out=std::min(0.,(to-from).dot(normal));
    return limit(to-normal*(out*smooth(2.8,outside,near)),outside);
}
}
double Trip::height(V at)const{
    // The absolute surface under a point remains available in Basin::floor.
    // The player's shoes have width. A point can fall between stones where
    // the torso cannot fit, even when starting on a perfectly walkable ledge.
    if(inside&&at.y>=lake::mouth)return lake::bed(at);
    double bed=terrain->floor(at);
    if(!terrain->preparing){
        const double toe=rockFloor(*terrain,at,.136);
        if(toe>bed+.065)bed=toe-.065;
        const double grad=terrain->gradient(at,.38).len();
        if(grad>.58){
            const double support=terrain->z(at)+.162*(std::hypot(1.,std::min(2.6,grad))-1.)*smooth(.58,1.42,grad);
            bed=std::max(bed,support);
        }
    }
    const double wet=terrain->wet(at);
    const double floatDepth=lake::shore(at)>0.?1.32:.82;
    return wet>floatDepth?std::max(bed,lake::level(at)-floatDepth):bed;
}
void Trip::traverse(V next,const Controls& c,bool stable){
    const V old=p;
    const double feet=h;
    const bool wasScaling=scaling;
    const bool soul=state==Ghost;
    const V commanded=v;
    const bool forced=fieldTrip&&!soul&&recoilVelocity.len2()>1.e-5;
    if(fieldTrip&&!soul){
        if(tick<beamSlowUntil&&act!=Roll&&!bladeArt.evade())next=p+(next-p)*.75;
        if(recoilVelocity.len2()>1.e-5){
            // Sweep the external impulse before the regular rock / door and
            // ground solver. Never mix it back into the locomotion velocity.
            const V delta=recoilVelocity*Step;
            const int steps=std::max(1,int(std::ceil(delta.len()/.061)));
            for(int k=0;k<steps;++k){
                V test=next+delta/double(steps);
                slide(test,h);next=test;
            }
            recoilVelocity=recoilVelocity*.895;
        }else recoilVelocity={};
    }
    const bool canPush=act==Free&&c.wish.len2()>.04&&!duck;
    // In an expedition, crossing the actual drawn contour commits the
    // extraction. Do not test an input vector: a trunk may still stop us.
    auto constrain=[&](V q){return fieldTrip&&alive()?limit(q,-1.):alongEdge(p,q);};
    next=constrain(next);
    if(fieldTrip||bladeArt.enabled){
        if(!inside&&lake::shaft(next,.17)){
            inside=true;bolts.clear();scaling=false;windLift=false;
        }
        if(!inside&&(!fieldTrip||!nodes[0].intact())&&p.y<=lake::mouth&&next.y>=lake::mouth&&
            std::abs(next.x)<2.34&&h<lake::base+3.5){
            inside=true;bolts.clear();
            if(hasMark&&(mark-lake::gate).len()<2.)mark=lake::centre;
        }
        if(inside){cavernStep(next,c);if(forced)v=commanded;return;}
    }
    if(soul){p=next;h=height(p);vz=0;scaling=false;incline=0;return;}
    slide(next,h);
    next=constrain(next);
    V delta=next-p,along=delta.norm();
    const double horizontal=delta.len();
    const bool moving=horizontal>.0002;
    // A shoulder correction can send the previous velocity a few centimetres
    // backwards. Do not drop a committed wall run solely because of that.
    const bool holding=canPush&&wasScaling&&climbHeading.dot(c.wish)>.76&&!c.walk;
    const bool push=canPush&&moving&&(along.dot(c.wish)>.69||holding);
    const bool run=push&&!c.walk;
    const double bed=height(p);
    const double stepHeight=height(next);
    const double front=moving?height(next+along*.247):stepHeight;
    const double beside=moving?rockFloor(*terrain,next,.202):-1.e6;
    const double nearTop=std::max(front,beside);
    const double forwardGrade=(front-bed)/(.247+horizontal);
    const double slope=moving?(stepHeight-bed)/horizontal:0.;
    // The first part of the stride responds to the actual contact face.
    // A hand-height ledge stops an ordinary walk. Running carries the body
    // up it at a finite vertical speed. Letting go releases it to gravity.
    const bool pressing=push&&(!wasScaling||climbHeading.dot(c.wish)>.27);
    const bool ledge=nearTop>feet+.37&&front>feet+.26;
    const bool steep=forwardGrade>.94&&front-bed>.289;
    const bool highStep=stepHeight>feet+.275;
    const bool committed=wasScaling&&pressing;
    const bool scrambleNow=run&&(ledge||steep||highStep||committed);
    const double gauge=std::max(.0,blend(clip(forwardGrade,-.15,3.),clip(slope,-.15,3.),.36));
    const double gradeCost=2.41*smooth(.56,1.19,gauge);
    const bool tired=(qi<(wasScaling?.40:3.5)||tick<breathAt);
    const bool fatigueBlock=tired&&(scrambleNow||gauge>.65)&&stepHeight>=feet-.019;
    const bool wall=(highStep||ledge||(steep&&stepHeight>feet+.01))&&(!run||tired);
    const bool catchable=stable||(vz>=-3.2&&bed>=feet-1.1);
    bool lift=false;
    const double verticalLimit=(run?5.26:2.87)*Step;
    if((wall||fatigueBlock||(!stable&&!catchable&&highStep))&&moving){
        // Keep the free axis at an obstacle. Refuse to snap to the top even
        // when a jump runs into a tall boulder from the side.
        auto level=[&](V at){return height(at);};
        const V x{.23,0},y{0,.23};
        V centre=next+along*.13;
        V up=V{level(centre+x)-level(centre-x),level(centre+y)-level(centre-y)}.norm();
        V attempt=delta-up*std::max(0.,delta.dot(up));
        const double liftMax=stable?std::min(verticalLimit,.48*attempt.len()):.013;
        if(attempt.len2()<.035*delta.len2()||level(p+attempt)>feet+liftMax||attempt.dot(delta)<=0.||
           (up.dot(delta)<.025*horizontal&&front>feet+.37))attempt={};
        next=p+attempt;
        if(fatigueBlock&&c.wish.len2()>.1&&tick>=breathAt&&qi<3.5){
            breathAt=tick+Hz;emit(NoMana);
        }
    }else if(scrambleNow&&catchable){
        // The toe probe leads the hips a little. Stop outside the wall until
        // feet clear its lip, then spend the remainder of the step moving in.
        if(!wasScaling){climbStart=feet;climbTop=feet;climbHeading=c.wish.norm();}
        // On a continuous slope both samples see the same gradient. Keep
        // the soles at the current contact instead of levitating by a whole
        // probe-length. Abrupt ledges still need the forward check.
        const bool ramp=stepHeight>=bed&&stepHeight-bed<verticalLimit+.021&&
            std::abs(forwardGrade-slope)<.61&&front-bed<.86;
        const double look=ramp?stepHeight:std::max(stepHeight,front-.105);
        climbTop=std::max(climbTop,look);
        const bool holdLip=holding&&climbTop>feet+.006&&bed<feet+.02&&
            (front>feet-.22||rockFloor(*terrain,p+c.wish*.31,.148)>feet-.24);
        const double desired=holdLip?climbTop:look;
        if(ramp&&!holdLip)climbHeading=c.wish.norm();
        if(desired>feet+.006||committed&&bed<feet-.047&&front>feet-.24){
            lift=true;
            h=clip(desired,feet-.035,feet+verticalLimit);
            if(stepHeight>h+.009||(!ramp&&front>h+.19))next=p;
            if(!ramp&&beside>h+.38&&front>h+.22)next=p;
            if(holdLip&&h+.02<climbTop&&front<h+.035)next=p;
            vz=0;
            scramble=clip((h-climbStart)/std::max(.24,climbTop-climbStart));
        }
    }else if(stable&&stepHeight>feet+verticalLimit&&moving){
        // Smooth step up on a loose stone, without teleporting the capsule.
        lift=true;h=feet+verticalLimit;vz=0;
        if(!wasScaling){climbStart=feet;climbHeading=along;}
        climbTop=stepHeight;next=p;scramble=clip((h-climbStart)/std::max(.14,climbTop-climbStart));
    }
    scaling=lift;
    if(!lift)scramble=0;
    // Test the whole shoulder, including during a jump and on release. The
    // ray straight ahead can miss the lip when the body grazes it at an angle.
    const double floorLimit=lift?h+.009:feet+verticalLimit+.008;
    const double checkFrom=(lift?h:feet+std::min(-.05,vz*Step-.04));
    auto clearBody=[&](V where){
        if(height(where)>floorLimit)return false;
        return !terrain->blocked(where,checkFrom+.51,1.066,.157);
    };
    if((moving||wasScaling||!stable)&&!clearBody(next)){
        V freeAtStart=p;
        if(clearBody(p)){
            V lo=p,hi=next;
            for(int i=0;i<5;++i){
                V mid=(lo+hi)*.5;
                if(clearBody(mid))lo=mid;else hi=mid;
            }
            // Move round a corner, never let the side test pin a wall runner.
            freeAtStart=lo;
            if((next-lo).len2()>.00001&&push){
                double best=(lo-p).dot(delta);
                for(double k:{.31,-.31,.65,-.65,1.08,-1.08,1.36,-1.36}){
                    V slideTo=p+turn(delta,k)*std::cos(k);
                    if((slideTo-p).dot(delta)>best&&clearBody(slideTo)){
                        freeAtStart=slideTo;break;
                    }
                }
            }
        }else{
            // A descending player can meet a wider part of the same rock.
            // Resolve the minimum penetration horizontally, not by lifting
            // to the roof of the cliff. The centre always has to remain free.
            bool found=false;
            const V away=-climbHeading;
            for(double d:{.025,.055,.094,.153,.226,.31}){
                for(int i=0;i<12;++i){
                    V here=next+dir(away.angle()+Tau*i/12.)*d;
                    if(clearBody(here)){freeAtStart=here;found=true;break;}
                }
                if(found)break;
            }
        }
        next=constrain(freeAtStart);
    }
    p=next;
    const double ground=height(p);
    if(!lift){
        if(!stable||ground<h-.205||vz>0){
            vz-=16.5*Step;h+=vz*Step;
            if(h<=ground){
                h=ground;
                const double landingVz=-vz;vz=0;
                if(landingVz>2.9){
                    lastLanding=lastStep=tick;emit(Landing,0,int(landingVz+.5));
                }
            }
        }else{h=ground;vz=0;}
    }
    const double rise=h-feet;
    const double travelled=(p-old).len();
    const double effort=scrambleNow&&lift?std::max(gradeCost,1.93):gradeCost;
    if(run&&effort>0.&&rise>.0001&&(stable||lift)&&vz<=0){
        double chargeQi=std::min(qi,effort*rise);
        drain(chargeQi);spentOnSlope=tick;
        climbMetres+=rise;climbCost+=chargeQi;
        if(qi<.39)breathAt=tick+Hz;
    }
    const double ratio=lift?clip(rise/std::max(.02,travelled),-3.,3.):
         (stable&&travelled>.0001?clip(rise/travelled,-3.,3.):0.);
    incline=blend(incline,ratio,.167);
    if(stable&&act!=Roll&&act!=Lunge){
        v=forced?commanded:(p-old)*double(Hz);
        // Keep the forward effort during a short vertical step. With no
        // horizontal advance a velocity-derived controller would stick here.
        if(scaling&&push&&v.dot(c.wish)<.51)v=c.wish*(run?2.61:1.);
    }
}
}
