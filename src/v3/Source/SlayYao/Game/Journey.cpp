#include "Trail.h"
#include "SlopeStride.h"
#include "Landing.h"
namespace valley {
void Trip::emit(Sig type,int t,int val){cue(type,p,h+.84,t,val);}
void Trip::cue(Sig type,V at,double z,int t,int val){
    log.push_back({tick,type,at,z,t,val,face});
    if(log.size()>1600)log.erase(log.begin(),log.begin()+480);
}
void Trip::start(Work a,int duration,int data){
    begin=tick;end=tick+duration;act=a;task=data;when=tick;
    if(a==Free){charge=0;intensity=0;tool=0;}
}
void Trip::drain(double value){qi=std::max(0.,qi-value);spend=tick+Hz*2;}
void Trip::sky(const Controls& c){
    if(state==Sky){
        face=c.aim;
        v+=(c.wish*23.-v)*.091;
        p=limit(p+v*Step,3.2);h=baseSky+.47*std::sin(tick*.031);
        if(c.dive||c.jump||c.pick){
            state=Land;begin=tick;end=tick+108;dropStart=h;
            anchor=vacant(p,.82,.50);
            v={};
        }
    }else{
        p+= (anchor-p)*.135;
        double f=phase();h=blend(dropStart,height(anchor),ease(f*f*.52+.48*f));
        face=c.aim;
        if(tick>=end){
            state=Roam;p=safeAt=anchor;h=height(p);v={};start(Plucking,21,-1);emit(Landing);
        }
    }
}
double Trip::wadePace(const Controls& c,double water,bool run){
    if(water<=.035){wadeTired=false;return 1.;}
    double drag=smooth(.035,.20,water);
    double deep=smooth(.15,.83,water);
    const double factor=1.-drag*(.18+.22*deep);
    if(c.walk||c.wish.len2()<.01)wadeTired=false;
    if(!run)return factor;
    if(qi<.25)wadeTired=true;
    if(wadeTired&&qi<18.)return factor*(1.64/5.22);
    if(v.len2()<.025)return factor;
    wadeTired=false;
    drain((4.5+4.*deep)*drag*Step);
    return factor;
}
void Trip::motion(const Controls& c){
    V old=p;const double oldFoot=h;
    const bool soul=state==Ghost;
    bool stable=grounded();
    duck=!soul&&c.crouch&&act!=Roll&&act!=Lunge&&act!=Spinning;
    slow=c.walk;
    double speed=soul?(slow?12.:18.):duck?1.2:slow?1.64:5.17;
    if(soul&&qi<=.01)speed=12.;
    if(act==Wind||act==Guarding||act==LongShot||(!fieldTrip&&act==Swapping)||act==Cut||act==EmitWard)speed*=.46;
    if(act==Cut&&twohand(tool))speed*=.3;
    if(act==Hurt||act==Spinning||act==Riposte)speed*=.22;
    if(act==Roll||act==Lunge)speed=0;
    bool still=act==Drinking||act==CraftTime||act==Meditate||act==Plucking||act==Focus;
    V request=still?V{}:c.wish;
    if(!soul&&c.jump&&stable&&act==Free){
        vz=5.62;h+=.025;scaling=false;stable=false;emit(Jump);
    }else if(!soul&&c.dash&&stable&&act==Free){
        if(qi>=18.){
            drain(18.);dirMove=c.wish.len2()>.05?c.wish:dir(c.aim);
            start(Roll,23);emit(Dash);request={};
        }else emit(NoMana);
    }
    const bool charging=act==Guarding||act==Wind||act==LongShot||act==Cast||act==Focus;
    bool locked=act==Lunge||act==Spinning||act==Roll||act==Cut||act==Riposte||act==EmitWard;
    double wantedFace=charging||c.aiming?c.aim:act==Roll?dirMove.angle():request.len2()>.01?request.angle():face;
    if(!locked||act==Roll){
        const double turnStep=wrapped(wantedFace-face)*(act==Roll?.31:charging?.23:.161);
        face+=locked||charging?turnStep:clip(turnStep,-.155,.155);
    }
    if(face>Pi||face<-Pi)face=wrapped(face);
    double water=this->depth();
    if(act==Roll||act==Lunge){
        v=dirMove*((act==Roll?18.:23.)*(1.-.58*smooth(.51,1.,phase())));
    }else{
        V g=supportGrade(*this,p,.65);
        if(!soul){
            speed*=wadePace(c,water,stable&&!slow&&!duck&&request.len2()>.02&&(act==Free||act==Swapping));
            // Stride speed follows the surface. Preserve energy for uphill
            // effort, and allow a fast line down exposed slopes.
            const double grade=clip(g.dot(request),-2.1,3.);
            speed*=blend(1.,.91,smooth(.19,1.07,grade))/std::sqrt(1.+sq(grade)*(grade<0.?.28:.80));
        }else if(request.len2()>.01&&!slow&&qi>0)drain(14.*Step);
        V desired=request*speed;
        if(fieldTrip&&act==Cut&&shield(tool)){
            // Weight over the front foot, then settle. The contact lands
            // at the end of the advance rather than after the backswing.
            const double t=tick-when;
            desired=desired*.38+dir(face)*(4.95*bell((t+4.)/4.6)-.92*bell((t-5.)/4.6));
        }else if(act==Cut||act==Riposte)desired+=dir(face)*(twohand(tool)?3.:1.5)*bell((tick-when)/6.);
        if(act==Hurt)desired+=dirMove*(1.-phase())*5.;
        const double rate=still?.86:!stable&&!soul?.061:request.len2()>.01?.18:.24;
        v+=(desired-v)*rate;
        if(request.len2()<.01&&v.len2()<.000144)v={};
    }
    traverse(p+v*Step,c,stable);
    if(act==Lunge&&(p-old).len2()<.001){impact(-1,1.);start(Free);}
    double moved=(p-old).len();
    if(scaling||stable&&grounded())moved=std::hypot(moved,.78*std::min(.13,std::abs(h-oldFoot)));
    distance+=moved;stride+=moved;
    if(grounded()&&stable&&!soul&&act!=Roll&&act!=Lunge&&moved>.002){
        // One unit is one footfall. Fractional progress survives speed changes,
        // including deceleration, climbing and moving through shallow water.
        const double length=(duck?.59:blend(.844,1.54,smooth(1.65,5.07,moved*Hz)));
        const double was=walked;
        walked+=advanceFeet(*this,moved,length);
        if(std::floor(walked)>std::floor(was)&&tick-lastLanding>8){
            lastStep=tick;emit(Foot,crossing(p)?3:this->depth()>.055?2:duck?0:1);
        }
    }
    if(grounded()&&!soul&&terrain->gradient(p).len()<.49&&water<.6&&!scaling)safeAt=p;
}
void Trip::body(const Controls& c){
    if(state==Ghost){
        if(act==Meditate&&(c.wish.len2()>.01||c.sense)){start(Free);return;}
        if(act==Free&&c.sense&&c.wish.len2()<.02)meditate();
        if(act==Meditate){
            qi=std::min(MaxQi,qi+MaxQi*.05*Step);
            if(qi>=MaxQi-.0001){
                if(fieldTrip){V stand;if(landingSite(*this,p,stand))p=stand;else p=safeAt;}
                else p=vacant(p,.51,.63);
                h=height(p);blood=MaxBlood;qi=MaxQi;state=Roam;
                if(fieldTrip){v={};vz=0;bladeArt.clear(*this);}
                ++meditations;start(Free);emit(Reborn);
            }
        }
        return;
    }
    if(act==Drinking&&c.wish.len2()>.1&&tick-begin>5){start(Free);}
    // Remember one deliberate late click, never auto-repeat a heavy weapon. A
    // pickup only survives recovery if the same drop stays within reach.
    const bool recovering=act==Cut||act==Spinning||act==Lunge||act==Riposte||act==Swapping||act==EmitWard;
    if(recovering&&end-tick>=0){
        if(c.press&&end-tick<=9){queuedUntil=end+2;queuedPickup=-1;}
        if(c.pick&&nearby>=0&&end-tick<=18){queuedUntil=end+2;queuedPickup=nearby;}
    }
    if(act==Free){
        const bool buffered=tick<=queuedUntil;
        const int bufferedTarget=queuedPickup;
        queuedUntil=queuedPickup=-1;
        if(c.quick>=0){equip(c.quick);return;}
        if(c.consume){use(c.consume);return;}
        if((c.pick||(buffered&&!c.press&&nearby==bufferedTarget))&&nearby>=0&&eligible(nearby)&&grounded()){
            auto& selected=nodes[nearby];face=(selected.p-p).angle();
            start(Plucking,selected.kind==Kind::Chest?29:14,nearby);return;
        }
        if(c.sense){
            if(qi<12.)emit(NoMana);else{
                start(Focus,fieldTrip?0:340);sight=fieldTrip?21.:14.;
                if(fieldTrip){focusFrames=pulsePhase=0;slowPulse=PulseFrames;v={};primaryAt=-1;}
                drain(12);scanStart=tick;scanUntil=tick+(fieldTrip?92:144);emit(Scan);
            }
            return;
        }
        if((c.press||(buffered&&bufferedTarget<0))&&tick>=freeAt){
            start(Cast,11);tool=kit.armed();face=aim;hold=tick;
            reflected=false;fromHit=false;
            if(!tool||c.release||!c.held)blade();
            return;
        }
    }
    if(act==Free)return;
    if(act==Focus){
        if(c.focus&&tick<end&&qi>.01){
            sight=std::min(82.,14.+since()*14);
            scanUntil=tick+144;drain((5.+.18*sight)*Step);
        }else start(Free);
        return;
    }
    if(act==Cast){
        if(c.release||!c.held){blade();return;}
        if(tick>=end){
            if(!tool||qi<9.){if(tool)emit(NoMana);blade();return;}
            if(shield(tool)){
                start(Guarding,12000);drain(6.);emit(ShieldUp,tool);
            }else{
                start(Wind,360);charge=0;drain(5);
            }
        }
        return;
    }
    if(act==Wind){
        double limit=tool==Thin||tool==Shower?15.:tool==Beam?90.:tool==Wheel?61.:58.;
        if(charge<limit){
            double dc=std::min({qi,(tool==Thin||tool==Shower?49.:33.)*Step,limit-charge});
            charge+=dc;drain(dc);
            if(charge>=limit-.01)emit(FullCharge,tool);
        }
        if(tool==Shower&&charge>=limit-.01){
            launchEdge(tool);freeAt=tick+7;lastShot=tick;
            start(LongShot,3000,0);charge=15;return;
        }
        if(c.release||!c.held||qi<.01||tick>=end){
            if(charge<3.)blade();
            else if(tool==Thin&&charge<14.9){
                double pay=15.-charge;
                if(qi<pay){emit(NoMana);blade();}
                else{drain(pay);charge=15.;charged();}
            }else charged();
        }return;
    }
    if(act==LongShot){
        if(!c.held||c.release||tick>=end||qi<.1){start(Free);freeAt=tick+9;return;}
        if(tick-lastShot>=15){
            if(qi<12){emit(NoMana);start(Free);return;}
            drain(12.);launchEdge(tool);lastShot=tick;
        }return;
    }
    if(act==Guarding){
        drain(8.5*Step);charge=clip(since()/.71);
        if(!c.held||c.release||tick>=end||qi<.01){
            if(tool==Counter&&reflected){start(Riposte,44);when=tick+10;intensity=1;return;}
            if(tool==Drive&&qi>=18.&&charge>=.38){
                drain(18.);dirMove=dir(face);intensity=charge;start(Lunge,int(17+18*charge));emit(Dash,tool);return;
            }
            if(tool==Ward&&qi>=14.&&charge>=.26){
                drain(14.);start(EmitWard,27);when=tick+5;return;
            }
            start(Free);freeAt=tick+5;
        }return;
    }
    if(act==Cut&&tick==when){
        if(task==1){launchEdge(tool);}
        else impact(-1,1.);
    }else if(act==EmitWard&&tick==when){shoot(Ward,63.);}
    else if(act==Lunge&&((tick-begin)%6==1))impact(-1,.83+intensity*.49);
    else if(act==Spinning&&(tick-begin)%16==6)impact(-1,1.+intensity*.41);
    else if(act==Riposte&&tick==when){
        impact(-1,3.65);shoot(Counter,141.);
    }
    if(tick<end||act==Free)return;
    int data=task;
    switch(act){
        case Swapping:if(data>=0&&data<kit.quick()){kit.slot=data;emit(Elect,kit.held());}break;
        case CraftTime:{
            int result=canMake(data,true);
            if(result==Forged){++creations;emit(Forged,forgeList[data].result);}
            else emit(Sig(result));break;}
        case Plucking:if(data>=0&&!gather(data)&&!eligible(data))emit(NeedCloser);break;
        case Drinking:if(kit.take(data)){
            if(data==Scarlet)blood=std::min(MaxBlood,blood+80.);
            else qi=std::min(MaxQi,qi+70.);
            ++meals;emit(Consumed,data);
        }break;
        default:break;
    }
    start(Free);
}
void Trip::checkLanding(double before){
    // A measured vertical drop survives changes of weapon, air strikes
    // and the one extra jump. Starting a new ledge or climbing arrests it.
    if(!alive()||windLift||scaling){falling=false;return;}
    if(!grounded()||vz<-.001){
        fallApex=std::max(falling?fallApex:before,h);falling=true;return;
    }
    if(!falling)return;
    falling=false;
    const double drop=fallApex-h;
    if(drop<=4.5||(inside&&nearLift()))return;
    const double loss=std::pow(drop-4.5,1.34)*5.8*(1.-.60*smooth(.12,.80,depth()));
    fallLoss=int(std::round(std::min(loss,MaxBlood)));
    if(fallLoss>0){lastFall=tick;damage(double(fallLoss),false);}
}
void Trip::run(const Controls& c,BladeSampler* sampler){
    if(ended())return;
    if(fieldTrip){
        const double before=h;
        const int stamp=tick;
        const State previous=state;
        Controls input=c;
        if(focusStep(input))return;
        stepFields(input,sampler);
        checkLanding(before);
        if(previous==Ghost&&alive())hunt.lastRevive=tick;
        if(tick!=stamp&&onGround()){
            if(!hunt.actors.empty())hunt.step(*this);
            else regrow();
        }
        return;
    }
    const bool fencing=bladeArt.enabled&&alive();
    // Hold the simulation clock during contact. Keep the buffered keys
    // until the first playable step after the freeze.
    if(fencing&&hitStop>0){--hitStop;return;}
    ++tick;
    aim=c.aim;elm=c.elevation;
    if(state==Sky||state==Land){sky(c);return;}
    if(hitStop>0){--hitStop;return;}
    if(fencing){
        Controls input=c;primary(input);bladeArt.tick(*this,input,sampler);
    }else{
        detect();
        body(c);
        motion(c);
        if(ended())return;
        effects();
    }
    if(alive()&&tick>spend&&act!=Guarding&&act!=CraftTime&&act!=Wind&&act!=Focus&&act!=LongShot&&
          !scaling&&grounded()){
        // A ridge and an easy trail both give the climber a chance to recover.
        const double recovery=(duck||c.wish.len2()<.01)?17.:c.walk?12.:4.5;
        if(incline<.39||c.wish.len2()<.01)qi=std::min(MaxQi,qi+recovery*Step);
    }
    if(!fencing&&practice&&tick%90==0)for(auto& node:nodes){
        if(node.kind==Kind::Stake&&node.hp<=0&&tick-node.last>96)node.hp=node.max;
    }
}
}
