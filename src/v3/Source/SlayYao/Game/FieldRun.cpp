#include "Trail.h"
namespace valley {
namespace {
bool handAction(Work work){
    return work==Plucking||work==CraftTime||work==Drinking||work==Swapping||work==Focus||work==Hurt;
}
}

bool Trip::missionMotion()const{
    if(!fieldTrip)return bladeArt.enabled;
    if(!alive()||handAction(act)||swimming())return false;
    if(shield(kit.armed()))return false;
    return bladeArt.busy()||act==Free;
}
bool Trip::willHit(const Node& n,double extra)const{
    const V d=n.p-p;
    double reach=kit.armed()?shield(kit.armed())?1.61:1.75:1.44;
    return local(n)&&n.intact()&&std::abs(h0(n.p)-h)<1.63+n.rad*.6&&d.len2()<sq(reach+n.rad+extra)
        &&d.norm().dot(dir(aim))>.51;
}

// Charge a forged blade using the existing coiled stance. Expenses are
// committed at the tick of infusion. Cancelled wind-ups never refund energy.
void Trip::channelEdge(const Controls& c){
    auto& f=bladeArt;
    f.until=tick+112;
    const int t=kit.armed(),age=f.age(tick);
    if(!t||shield(t)){f.enter(*this,FormSword::Idle);return;}
    if(age==1){charge=0;chargedSwing=-1;}
    if(t==Astra){
        // One light gathers every 0.2 s. After the fifth, guarding
        // continues at a reduced cost until release or exhaustion.
        const double feed=std::min(qi,std::min(75.-charge,1.25));
        if(feed>.0001){drain(feed);charge+=feed;}
        else if(charge>=75.)drain(9.*Step);
        f.heavyPower=clip(charge/75.);
        starCount=int(charge/15.);
        if(starCount==5&&!f.charged){f.charged=true;emit(FullCharge,t);}
        if(age>=12&&(!c.powerHeld||qi<.001)){
            if(!starCount){emit(NoMana);f.enter(*this,FormSword::Idle);return;}
            f.enter(*this,FormSword::Cleave);chargedSwing=f.series;tool=t;f.next=RequestSword::None;
        }
        return;
    }
    const double full=t==Thin?18.:t==Beam?MaxQi:36.;
    const double paid=std::min({full-charge,qi,t==Beam?40.*Step:full/(t==Thin?12.:40.)});
    if(paid>.0001){drain(paid);charge+=paid;}
    else if(t==Heavy)drain(6.*Step);
    f.heavyPower=clip(charge/full);
    if(!f.charged&&charge>=full-.001){emit(FullCharge,t);f.charged=true;}
    const int minFrames=t==Thin||t==Beam?12:10;
    if(age>=minFrames&&(!c.powerHeld||qi<.01||t==Thin)){
        if(charge+.0001<(t==Thin?17.9:8.)){
            emit(NoMana);f.enter(*this,FormSword::Idle);return;
        }
        f.enter(*this,t==Thin?FormSword::Gale:FormSword::Cleave);
        chargedSwing=f.series;intensity=f.heavyPower;tool=t;
        f.next=RequestSword::None;
    }
}

// A node can only be struck once by a swing. Test the live hand-to-tip
// sweep first. At contact, a forgiving close strike handles low veins
// below the animated edge without letting it cut through another wall.
void Trip::tapVein(){
    auto& f=bladeArt;
    if(!f.swing()||!f.inArc(tick))return;
    const int age=f.age(tick),kind=kit.armed();
    if(!kind||shield(kind))return;
    const bool cast=f.series==chargedSwing;
    const bool spin=f.orbit();
    if(f.stream()){
        // The projected edge is the entire payload, including at point
        // blank range. Do not layer a second melee strike onto the wave.
        if(age==f.move().hit&&qi>=StreamFee){
            drain(StreamFee);launchEdge(Shower);lastShot=tick;
        }
        return;
    }
    if(cast&&age==f.move().hit&&(kind==Thin||kind==Beam||kind==Astra)){
        tool=kind;
        launchEdge(kind);
        lastShot=tick;
    }
    double ratio=f.move().multiplier;
    if(cast&&kind==Heavy)ratio*=1.16+1.21*f.heavyPower;
    if(cast&&(kind==Beam||kind==Astra))ratio*=.51;
    const double power=attackPower(kind,ratio);
    if(!hunt.actors.empty()&&hunt.sweep(*this,spin?2.28:twohand(kind)?2.01:1.73,
        spin?-1.:-.085,power,f.entry,true)){
        f.lastSuccess=lastStrike=tick;hitStop=spin?1:f.weighty()?4:2;
    }
    if(f.scored)return;
    int best=-1;
    double rank=1.e8;
    for(int i=0;i<int(nodes.size());++i){
        const auto& b=nodes[i];if(!b.intact())continue;
        const V d=b.p-p;
        if(d.len2()>sq(b.rad+(spin?2.28:2.34)))continue;
        if(spin&&(!f.orbitContact(tick,d.angle()-face)||(b.last>0&&tick-b.last<12)))continue;
        const double z=h0(b.p),front=dir(face).dot(d.norm());
        if(z-h>1.62||h-z>(b.kind==Kind::Altar?3.7:1.9)||(!spin&&front<.02))continue;
        if(!visibleSite(i,1.01))continue;
        bool landed=spin;
        for(int j=0;j<=4&&!landed;j++){
            const double k=j*.25;
            const V hand=f.lastEdge.grip.xy*(1.-k)+f.edge.grip.xy*k;
            const V tip=f.lastEdge.tip.xy*(1.-k)+f.edge.tip.xy*k;
            const double handZ=blend(f.lastEdge.grip.z,f.edge.grip.z,k),tipZ=blend(f.lastEdge.tip.z,f.edge.tip.z,k);
            for(int q=1;q<=12;++q){
                const double a=q/12.;
                const double heightAt=blend(handZ,tipZ,a);
                if(heightAt<z-.1||heightAt>z+(b.kind==Kind::Altar?4.4:1.59))continue;
                if((hand*(1.-a)+tip*a-b.p).len2()<=sq(b.rad+.115)){landed=true;break;}
            }
        }
        if(!landed&&age==f.move().hit&&front>.45&&d.len()<b.rad+1.84)landed=true;
        const double weight=d.len()-b.rad-front*.49;
        if(landed&&weight<rank){best=i;rank=weight;}
    }
    if(best<0)return;
    tool=kind;strike(best,power);
    f.scored=true;f.lastSuccess=lastStrike=tick;hitStop=spin?1:f.weighty()?4:2;
}

void Trip::primary(Controls& c){
    const int item=fieldTrip?kit.armed():int(Thin);
    if(!item||!alive()||act==Drinking||act==Plucking||act==CraftTime||act==Swapping||
       act==Focus||act==Hurt||c.jump||c.dash||c.pick||c.quick>=0||c.consume||c.sense){
        primaryAt=-1;
        if(item)c.press=c.held=c.release=false;
        return;
    }
    if(primaryAt>=0&&primaryItem!=item)primaryAt=-1;
    if(c.press&&primaryAt<0){primaryAt=tick;primaryItem=item;}
    const bool released=c.release||!c.held;
    c.press=c.held=c.release=false;
    if(primaryAt<0)return;
    constexpr int windUp=10;
    const int age=tick-primaryAt;
    if(age==windUp&&released&&continuousBlade(item))c.press=true;
    else if(age>=windUp){
        if(shield(item))c.guard=!released||age==windUp;
        else{c.power|=age==windUp;c.powerHeld|=!released;}
    }else if(released)c.press=true;
    if(released)primaryAt=-1;
}
bool Trip::focusStep(Controls& input){
    if(!alive()||windLift){
        slowPulse=focusFrames=pulsePhase=0;pulseKeys={};return false;
    }
    if(act==Focus){
        ++focusFrames;
        if(input.focus&&qi>.0001){
            primaryAt=-1;
            if(suspended()){
                // The body, projectiles, resource growth, attacks and AI all
                // share tick. Camera control and the expanding scan do not.
                slowPulse=0;pulseKeys={};
                sight=21.+14.*focusTime();
                scanUntil=tick+92;
                drain(focusRate()*Step);
                detect();
                if(qi<=.0001){start(Free);focusFrames=0;freeAt=tick+2;}
                return true;
            }
        }else{
            const bool longLook=focusFrames>FocusAfter;
            if(longLook){
                slowPulse=0;pulseKeys={};
                input.press=input.release=input.held=input.power=input.powerHeld=false;
                input.pick=input.sense=false;input.quick=-1;input.consume=0;
                primaryAt=-1;
            }
            start(Free);focusFrames=0;
        }
    }
    if(slowPulse<=0)return false;
    // Keep edge events delivered between two slow simulation frames,
    // including a press and release that both fit within a single step.
    auto merge=[](Controls& dst,const Controls& src){
        dst.press|=src.press;dst.release|=src.release;dst.sense|=src.sense;
        dst.pick|=src.pick;dst.jump|=src.jump;dst.dash|=src.dash;dst.draw|=src.draw;
        if(src.quick>=0)dst.quick=src.quick;
        if(src.consume)dst.consume=src.consume;
    };
    --slowPulse;
    if(act==Focus){
        input={};input.focus=true;input.aim=aim;input.elevation=elm;
    }
    merge(pulseKeys,input);
    if(++pulsePhase<4&&slowPulse>0)return true;
    pulsePhase=0;merge(input,pulseKeys);pulseKeys={};return false;
}

// The key selects a destination, never a sequence of intermediate weapons.
// Finish committed hits before changing hands. A guard or held channel may
// be put away without firing the release attack or refunding any spirit.
void Trip::switchInput(Controls& c){
    auto& f=bladeArt;
    if(!alive()||windLift||swimming()||act==Hurt||act==Focus||act==Drinking||act==Plucking||act==CraftTime){
        if(act==Swapping)start(Free);
        forgetHand();c.quick=-1;return;
    }
    if(tick>requestExpires)requestedHand=-1;
    if(c.quick>=0&&c.quick<kit.quick()){
        const int current=act==Swapping?task:kit.slot;
        requestedHand=c.quick==current?-1:c.quick;
        requestExpires=tick+SwitchWindow;
    }
    c.quick=-1;
    if(c.dash||c.jump||c.sense||c.consume)forgetHand();
    if(act==Swapping){
        // Exchange models at the lowest point of the existing hand pose.
        if(tick==begin+DrawFrames/2&&task>=0&&task<kit.quick()){
            kit.slot=task;readied=-1;emit(Elect,kit.held());
        }
        if(tick>=end){
            start(Free);
            if(pressInDraw>=0&&requestedHand<0){
                c.press=true;c.release|=tappedInDraw;
                if(kit.armed()&&!tappedInDraw&&c.held){
                    primaryAt=std::max(tick-10,pressInDraw);primaryItem=kit.armed();
                }
            }
            pressInDraw=-1;tappedInDraw=false;
        }else if(requestedHand>=0&&tick<begin+DrawFrames/2){
            task=requestedHand;requestedHand=pressInDraw=-1;tappedInDraw=false;
        }
    }
    if(requestedHand>=0&&requestedHand!=kit.slot&&act!=Swapping&&f.readyJump<0){
        if(f.busy()&&(f.charging()||f.defending()||f.sustained()||
            (f.swing()&&f.age(tick)>f.move().pass&&f.age(tick)>=f.move().link)))
            f.enter(*this,FormSword::Idle);
        if(act==Guarding&&!f.busy())start(Free);
        if(!f.busy()&&act==Free){
            f.next=RequestSword::None;f.chain=0;f.linkUntil=-1;
            queuedPickup=queuedUntil=primaryAt=-1;
            equip(requestedHand);
        }else if(f.swing()){
            f.next=RequestSword::None;
            c.press=c.held=c.power=c.powerHeld=false;primaryAt=-1;
        }
    }
    if(act==Swapping){
        if(c.press){pressInDraw=tick;tappedInDraw=false;}
        if(pressInDraw>=0&&(c.release||!c.held))tappedInDraw=true;
        c.pick=c.press=c.release=c.held=c.power=c.powerHeld=c.guard=false;
    }
}
void Trip::stepFields(const Controls& input,BladeSampler* sampler){
    if(ended())return;
    // The valley is untimed. Only the simulation step advances for
    // animation, abilities and gathering. Extraction requires a crossing.
    if(hitStop>0){
        if(input.quick>=0&&input.quick<kit.quick()&&alive()){
            requestedHand=input.quick==kit.slot?-1:input.quick;requestExpires=tick+SwitchWindow;
        }
        if(bladeArt.sustained()&&(input.release||!input.held))primaryAt=-1;
        --hitStop;return;
    }
    ++tick;
    Controls c=input;
    switchInput(c);
    primary(c);
    aim=c.aim;elm=c.elevation;
    c.training=c.spar=c.lockTarget=false;
    if(state==Ghost){
        body(c);
        if(state==Ghost)motion(c);
        effects();detect();return;
    }
    if(swimming()){
        // A stroke takes both hands. Allow retrieval of floating drops,
        // with no queued weapon swings or dashes on reaching shore.
        if(bladeArt.busy()){V carry=v;bladeArt.clear(*this);v=carry;readied=-1;}
        if(act==Guarding||act==Lunge||act==Cut||act==Roll)start(Free);
        primaryAt=-1;c.press=c.held=c.power=c.powerHeld=c.guard=c.dash=c.jump=false;
        c.crouch=false;c.consume=0;c.quick=-1;
    }
    detect();
    auto& f=bladeArt;
    if(readied!=kit.armed()&&act==Free&&!f.busy()){
        readied=kit.armed();f.next=RequestSword::None;f.chain=0;
        f.drawn=f.pinned=readied&&!shield(readied);
        f.unsheathe=tick;f.until=tick+125;f.readyJump=-200;
    }
    const int held=kit.armed();
    const bool hasSword=held&&!shield(held);
    if(inside&&windLift){
        cavernStep(p,c);detect();return;
    }
    if(c.pick&&nearLift()&&nearby<0&&grounded()&&!f.busy()&&act==Free){
        windLift=true;v={};vz=0;bolts.clear();return;
    }
    if(c.pick&&nearby>=0){
        queuedPickup=nearby;queuedUntil=tick+35;
    }
    if(act==Free&&!f.busy()&&f.readyJump<0){
        if(swimming()||!grounded()||scaling)c.sense=false;
        if(queuedPickup>=0&&queuedUntil>=tick&&queuedPickup==nearby)c.pick=true;
        queuedPickup=queuedUntil=-1;
        if(c.quick>=0||c.consume||c.sense||(c.pick&&nearby>=0)){
            Controls useOnly;
            useOnly.quick=c.quick;useOnly.consume=c.consume;useOnly.pick=c.pick;useOnly.sense=c.sense;
            f.next=RequestSword::None;
            body(useOnly);
            if(act==Focus)c.focus=true;
            c.press=c.power=c.pick=c.jump=c.dash=c.sense=false;c.quick=-1;c.consume=0;
        }else if(c.pick)emit(NeedCloser);
    }
    if(act==Swapping){
        Controls strideKeys;strideKeys.wish=c.wish;strideKeys.aim=aim;
        strideKeys.walk=c.walk;strideKeys.crouch=c.crouch;
        motion(strideKeys);
    }else if(handAction(act)){
        if(tick!=begin){
            Controls jobs;
            jobs.wish=c.wish;jobs.sense=c.sense;jobs.focus=c.focus;
            if(act!=Focus)body(jobs);
        }
        Controls rest;rest.aim=aim;rest.walk=c.walk;
        motion(rest);
    }else if(!hasSword&&!f.busy()&&(act!=Free||((c.press||c.held||c.power)&&tick>=freeAt)||
                   (shield(held)&&(c.guard||c.powerHeld)))){
        // Bare hands and shields retain the original short strike and
        // barrier moves. Guard costs energy even if nothing hits it.
        Controls hand;hand.wish=c.wish;hand.walk=c.walk;hand.aim=aim;
        hand.held=shield(held)&&(c.guard||c.powerHeld);
        if(act==Free&&hand.held&&grounded()){
            if(qi<6.){if(tick-pressedAt>40){emit(NoMana);pressedAt=tick;}}
            else{
                tool=held;face=aim;reflected=false;charge=0;drain(6.);
                start(Guarding,12000);emit(ShieldUp,tool);
            }
        }else{
            hand.press=act==Free&&(c.press||c.held||c.power)&&!hand.held;
            hand.release=!hand.held;
            body(hand);
        }
        motion(hand);
    }else{
        c.draw=c.draw&&hasSword;
        if(!hasSword)c.press=c.power=c.powerHeld=c.guard=false;
        if(c.power&&qi<(held==Thin?18.:held==Astra?15.:held==Shower?StreamFee:held==Wheel?OrbitRate*Step:8.)){c.power=false;emit(NoMana);}
        if(c.guard&&qi<=.2)c.guard=false;
        if(c.dash&&(qi<18.||tick<f.evadeReady)){if(qi<18.)emit(NoMana);c.dash=false;}
        const bool holding=f.defending();
        f.tick(*this,c,sampler);
        if(f.evade()&&f.age(tick)==0)drain(18.);
        if(f.defending()){drain(holding?7.5*Step:4.);tool=held;}
        if(f.swing()||f.charging())tool=held;
    }
    if(alive()&&border(p)<=0.){steppedOut=tick;finish(true);return;}
    effects();
    if(alive()&&tick>spend&&act!=Guarding&&act!=Wind&&act!=Focus&&act!=LongShot&&
       act!=Drinking&&act!=CraftTime&&!scaling&&grounded()&&(incline<.39||c.wish.len2()<.01)){
        const double gain=(duck||c.wish.len2()<.01)?17.:c.walk?12.:4.5;
        qi=std::min(MaxQi,qi+gain*Step);
    }
    detect();
}
}
