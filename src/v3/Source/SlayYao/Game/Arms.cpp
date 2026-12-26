#include "HuntTraits.h"
namespace valley {
Style style(int t){
    switch(t){
        case Thin:return {1.24,.124,.17,.181,2.38};
        case Shower:return {1.43,.105,.16,.16,2.38};
        case Astra:return {2.14,.166,.202,.223,2.64};
        case Beam:return {1.68,.192,.213,.252,2.56};
        case Heavy:return {1.83,.253,.246,.365,2.79};
        case Wheel:return {2.03,.23,.24,.31,2.79};
        case Guard:return {.95,.14,.14,.264,1.92};
        case Counter:case Drive:case Ward:return {1.28,.154,.14,.22,2.02};
        default:return {1.,.128,.15,.222,1.44};
    }
}
void Trip::blade(){
    const auto spec=style(tool);
    const int wait=std::max(3,int(spec.ready*Hz)-std::min(6,tick-hold));
    charge=intensity=0.;++combo;
    if(fieldTrip&&shield(tool)){
        start(Cut,32);when=tick+12;emit(Swing,tool);return;
    }
    start(Cut,wait+int((spec.arc+spec.cool)*Hz));
    when=tick+wait+int(spec.arc*.44*Hz);
    emit(Swing,tool);
}
void Trip::charged(){
    auto spec=style(tool);face=aim;
    if(tool==Wheel){
        intensity=clip(charge/61);start(Spinning,int(27+46*intensity));emit(Swing,tool);
        return;
    }
    if(tool==Heavy){
        intensity=clip(charge/58);start(Cut,49,2);when=tick+12;
        emit(Swing,tool,2);++combo;
    }else{
        intensity=tool==Beam?clip(charge/90.):1.;
        start(Cut,int(21+spec.arc*Hz),1);when=tick+8;emit(Swing,tool,1);++combo;
    }
}
// Snapshot the power of the blade on release. A swap while the wave is
// travelling cannot alter its payload. Charge and travel are separate costs.
void Trip::launchEdge(int item){
    double ratio=0.;
    switch(item){
        case Thin:ratio=5./3.;break;
        case Shower:ratio=1.12;break;
        case Astra:ratio=1.90;break; // per ray
        case Beam:{
            const double fill=clip(charge/MaxQi);
            ratio=.48+fill*(11.35-3.33*fill);
            break;
        }
        default:return;
    }
    shoot(item,attackPower(item,ratio));
}
void Trip::shoot(int which,double energy){
    if(which==Astra){
        // Five independent edges diverge with distance. A point-blank
        // strike concentrates their impact on the same boulder.
        const int count=std::clamp(starCount,1,5);
        for(int k=0;k<count;k++){
            V ray=dir(face+(k-(count-1)*.5)*.076);
            bolts.push_back({p+ray*.72,ray,h+1.19,clip(std::tan(elm),-.62,.7),energy,.0,.48,Astra,k});
        }
        emit(Fire,which,int(energy*count));return;
    }
    bool wall=which==Ward;
    V d=dir(face);
    double r=wall?1.44:which==Beam?.38+1.02*std::sqrt(clip(intensity)):.42;
    double slope=clip(std::tan(elm),-.62,.7);
    bolts.push_back({p+d*.72,d,h+1.19,slope,energy,.0,r,which});
    if(which==Beam&&fieldTrip)bolts.back().maxTravel=beamRange(intensity*MaxQi);
    emit(Fire,which,int(energy));
}
void Trip::impact(int source,double technique){
    const auto move=style(tool);
    const bool spin=act==Spinning,slash=act==Riposte;
    const bool bash=fieldTrip&&shield(tool)&&act==Cut;
    const double reach=bash?1.11:move.reach+(spin?.54:slash?.71:act==Lunge?.43:.0);
    if(act==Cut&&task==2)technique*=1.38+2.12*intensity;
    const double damageValue=attackPower(tool,technique);
    const int oldSize=int(nodes.size());
    bool struck=fieldTrip&&!hunt.actors.empty()&&hunt.sweep(*this,reach,spin?-1.:bash?.62:shield(tool)?.24:.08,
        damageValue,act==Lunge?begin:tick);
    for(int i=0;i<oldSize;i++){
        const auto& a=nodes[i];
        if(!a.intact()||i==source)continue;
        V target=a.p-p;
        double dist=target.len();
        double front=target.norm().dot(dir(face));
        if(dist>reach+a.rad||(!spin&&front<(bash?.62:shield(tool)?.24:.08))||std::abs(h0(a.p)-h)>a.rad+1.75)continue;
        if(fieldTrip?!visibleSite(i,.93):!terrain->visible(p,h+.94,a.p,h0(a.p)+1.03,false))continue;
        if(act==Lunge&&tick-a.last<20&&a.last>0)continue;
        strike(i,damageValue);struck=true;
    }
    if(struck){hitStop=bash?4:twohand(tool)?4:2;lastStrike=tick;}
}
void Trip::strike(int i,double damageValue){
    auto& a=nodes[i];if(!a.intact())return;
    int count=int(std::round(damageValue*(a.kind==Kind::Ore&&twohand(tool)?1.49:1.)));
    count=std::min(a.hp,std::max(1,count));
    a.hp-=count;a.lastDamage=count;a.last=tick;++hits;
    double radius=a.kind==Kind::Altar?2.66:a.rad*.6;
    cue(Hit,a.p+(p-a.p).norm()*radius,h0(a.p)+1.13,a.item,count);
    if(!a.hp){dismantle(i);return;}
    if(a.kind==Kind::Altar&&!fieldTrip){
        int tier=(a.max-a.hp)/std::max(1,a.max/6);
        if((warn<0&&ripple<0&&tick-defend>90)||tier>ladder){
            if(warn<0&&ripple<0){warn=tick;cue(Warning,a.p,h0(a.p)+.7,Prism);}
            ladder=tier;
        }
    }
}
void Trip::dismantle(int i){
    const Node broken=nodes[i];
    cue(Broken,broken.p,h0(broken.p)+.78,broken.item);
    if(broken.kind==Kind::Stake)return;
    if(fieldTrip)hunt.noise(*this,broken.p,inside,broken.kind==Kind::Altar?82.:broken.item==Jade?40.:22.);
    ++digs;
    if(broken.kind==Kind::Altar){
        warn=-1;ripple=-1;
        if(!fieldTrip)add(dropPoint(broken.p),Kind::Loose,Prism);
        return;
    }
    int quantity=broken.item==Iron?2:1;
    V at=dropPoint(broken.p+(p-broken.p).norm()*(fieldTrip?.53:.32));
    add(at,Kind::Loose,broken.item,quantity);
}
void Trip::damage(double amount,bool impactHit,V origin,double impulse){
    if(!onGround())return;
    if(state==Ghost){
        qi=std::max(0.,qi-amount);stunUntil=tick+21;start(Free);
        emit(PulseHurt,0,int(amount));hurtTick=tick;
        return;
    }
    if(impactHit&&rolling(*this)){emit(Deflect,tool);return;}
    const bool starWard=fieldTrip&&bladeArt.charging()&&kit.armed()==Astra;
    bool block=impactHit&&guarded(*this)&&dir(face).dot((origin-p).norm())>.29&&qi>0;
    if(block){
        drain(5.);reflected=true;emit(Deflect,tool);
        amount*=starWard?.25:fieldTrip?(shield(tool)?.055:.36):.09;
    }
    if(!block){
        queuedUntil=queuedPickup=-1;
        emit(PulseHurt,0,int(std::round(amount)));hurtTick=tick;
    }
    if(fieldTrip&&impactHit&&impulse>=0.){
        // A hit can move the body without cancelling the player's swing.
        // A beam tick has no impulse and may never renew a hard stagger.
        const ContactResponse contact(impulse/(std::max(1.,strength)*(block?1.7:1.)));
        const bool protectedNow=tick<braceUntil;
        const int hard=protectedNow?0:contact.lock;
        if(contact.metres>0.){
            const V away=(p-origin).norm();
            const double travel=protectedNow?std::min(.1,contact.metres):contact.metres;
            recoilVelocity+=away*(travel*6.3);
            if(recoilVelocity.len2()>sq(18.9))recoilVelocity=recoilVelocity.norm()*18.9;
            if(!protectedNow||tick-recoilAt>19){
                recoilAt=tick;recoilRatio=contact.ratio;recoilDir=away;
                if(!block&&contact.ratio>.49)huntRing(*this,HunterPlayer,HImpactFx,p,h,contact.ratio,away);
            }
        }
        if(hard){
            braceUntil=tick+hard+48;
            bladeArt.clear(*this);chargedSwing=readied=primaryAt=-1;
            dirMove={};v={};start(Hurt,hard);freeAt=end;
        }else if(!block&&(act==Plucking||act==CraftTime||act==Drinking||act==Focus)){
            start(Free);
        }
    }else if(!block){
        if(fieldTrip){bladeArt.clear(*this);chargedSwing=readied=-1;}
        dirMove=impactHit?(p-origin).norm():V{};start(Hurt,impactHit?23:15);
        freeAt=tick+17;
    }
    blood=std::max(0.,blood-amount);
    if(blood<=0)lose();
}
void Trip::rebound(int source){
    const auto& center=nodes[source];
    warn=-1;ripple=tick;defend=tick;cue(Thunder,center.p,h0(center.p)+.33,Prism);
}
void Trip::effects(){
    // The stone's recoil is a terrain hazard, with an audible and visible tell.
    // An expanding front can cross each player once. No unseen hits after it fades.
    const bool intact=!fieldTrip&&!nodes.empty()&&nodes[0].intact();
    const V origin=sealSpot();
    const double span=(p-origin).len();
    if(intact&&warn>=0&&tick-warn>67)rebound(0);
    if(intact&&warn<0&&ripple<0&&nodes[0].hp<nodes[0].max&&
          tick-defend>202&&tick-nodes[0].last<365&&span<35.){
        warn=tick;cue(Warning,origin,h0(origin)+.61,Prism);
    }
    if(ripple>=0){
        double radius=double(tick-ripple)*.48;
        for(auto& b:bolts)if(b.item==Ward&&std::abs((b.p-origin).len()-radius)<1.42&&
                (b.p-p).dot((origin-p).norm())>0){
            ripple=-1;emit(Deflect,Ward);break;
        }
        if(ripple>=0&&radius>=span&&radius<=34.){
            if(h-height(p)<.73)damage(68.);
            else emit(Deflect);
            ripple=-1;
        }else if(radius>34.)ripple=-1;
    }
    for(int k=int(bolts.size())-1;k>=0;k--){
        auto& b=bolts[k];
        const bool wall=b.item==Ward;
        double step=Step*(wall?13.:b.item==Beam?43.:35.);
        const V from=b.p;
        b.travel+=step;b.p+=b.d*step;
        b.z=wall?height(b.p)+1.08:b.z+b.vz*step;
        b.damage-=step*(wall?.41:.93);
        bool gone=border(b.p)<0||b.travel>= (wall?29.:b.maxTravel)||b.damage<=0
             ||inRock(b.p,b.z,.06)||(!inside&&terrain->blocked(b.p,b.z,.09,.09));
        if(!gone)for(int i=0;i<int(nodes.size());i++){
            const auto& a=nodes[i];
            if(!local(a)||(!a.intact()&&a.kind!=Kind::Tree))continue;
            if((a.p-b.p).len2()>sq(a.rad+b.radius))continue;
            double above=b.z-h0(a.p);
            if(above<-.03||above>(a.kind==Kind::Altar?7.:a.kind==Kind::Tree?3.4:2.1)+b.radius)continue;
            if(a.intact())strike(i,b.damage);
            gone=true;break;
        }
        if(!gone&&fieldTrip&&!hunt.actors.empty())gone=hunt.shoot(*this,b,from);
        if(gone){bolts[k]=bolts.back();bolts.pop_back();}
    }
}
}
