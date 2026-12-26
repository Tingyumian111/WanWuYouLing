#include "Trail.h"

namespace valley {
int Kit::amount(int t)const{
    if(t<=Nothing||t>=Goods)return 0;
    int n=pouch==t;
    for(const auto& cell:slots)if(cell.item==t)n+=cell.n;
    return n;
}
int Kit::total()const{
    int n=pouch?1:0;for(auto& slotData:slots)n+=slotData.n;return n;
}
int Kit::count()const{
    int n=0;for(auto& current:slots)n+=current.item>0;return n;
}
bool Kit::valid()const{
    if(pouch&&!bag(pouch))return false;
    if(slot<0||slot>=quick())return false;
    for(int i=0;i<12;i++){
        const auto& s=slots[i];
        if(!open(i)&&s.item)return false;
        if(s.item<0||s.item>=Goods||s.n<0||s.n>stack(s.item)||bool(s.n)!=bool(s.item))return false;
    }
    return true;
}
int Kit::give(int t,int n,bool equip){
    // Return the number left in the world. Giving a better pouch never discards equipment.
    if(t<=0||t>=Goods||n<=0)return n;
    if(bag(t)&&t>pouch){
        int old=pouch;pouch=t;n--;
        if(old)give(old);
    }
    if(n&&stack(t)>1)for(int i=0;i<12;i++)if(open(i)&&slots[i].item==t){
        auto& s=slots[i];int countNow=std::min(n,stack(t)-s.n);
        s.n+=countNow;n-=countNow;
        if(!n)return 0;
    }
    auto free=[&](int i){
        if(n<=0||slots[i].item||!open(i))return;
        int c=std::min(n,stack(t));slots[i]={t,c};n-=c;
        if(equip&&weapon(t)){
            if(i>=3)std::swap(slots[slot],slots[i]);
            else slot=i;
        }
    };
    if(weapon(t))for(int i=0;i<quick();i++)free(i);
    for(int i=3;i<3+stores();i++)free(i);
    for(int i=0;i<quick();i++)free(i);
    return n;
}
bool Kit::take(int t,int specific){
    auto pull=[&](int k){
        if(!open(k)||slots[k].item!=t||!t)return false;
        if(--slots[k].n==0)slots[k]={};
        return true;
    };
    if(specific>=0)return pull(specific);
    if(pull(slot))return true;
    for(int i=11;i>=0;i--)if(pull(i))return true;
    return false;
}
bool Trip::eligible(int n)const{
    if(!alive()||n<0||n>=int(nodes.size()))return false;
    const Node& u=nodes[n];
    double r=u.rad+2.47;
    if(fieldTrip){
        const double z=u.kind==Kind::Chest||u.kind==Kind::Loose?height(u.p):h0(u.p);
        return u.harvest()&&(u.p-p).len2()<=sq(r+(u.kind==Kind::Tree?.59:.0))
            &&std::abs(z-h)<2.36&&visibleSite(n,u.kind==Kind::Tree?1.32:.55);
    }
    if(!u.harvest()||(u.p-p).len2()>r*r||std::abs(h0(u.p)-h)>2.7)return false;
    return terrain->visible(p,h+1.29,u.p,h0(u.p)+.54,false);
}
int Trip::supplies(int t)const{
    int count=kit.amount(t);
    for(int k=0;k<int(nodes.size());++k){
        auto& u=nodes[k];
        if(u.kind==Kind::Loose&&u.item==t&&eligible(k))count+=u.stock;
    }
    return count;
}
int Trip::canMake(int id,bool apply){
    // Check and commit the very same transaction, including paired ingredients, changed
    // hands and nearby loose items. Ground stacks never get consumed on a failed craft.
    if(id<0||id>=Recipes||!alive())return NoRecipe;
    const Craft def=forgeList[id];
    if(bag(def.result)&&((def.result==Sack&&kit.pouch)||(def.result==Satchel&&kit.pouch!=Sack)))return NoRecipe;
    Kit temp=kit;
    int picked[7]={-1,-1,-1,-1,-1,-1,-1};
    const Ingredients cost(def);
    for(int j=0;j<7;j++){
        int t=cost.items[j];if(!t||t==Sack||temp.take(t))continue;
        for(int k=0;k<int(nodes.size());k++){
            auto& u=nodes[k];
            if(u.kind!=Kind::Loose||u.item!=t||!eligible(k))continue;
            int used=int(std::count(picked,picked+j,k));
            if(used>=u.stock)continue;
            picked[j]=k;break;
        }
        if(picked[j]==-1)return NoRecipe;
    }
    if(bag(def.result))temp.pouch=def.result;
    else if(temp.give(def.result,1,true))return NoSpace;
    if(fieldTrip&&qi+.00001<forgeQi(def.result))return NoMana;
    if(apply){
        if(fieldTrip&&forgeQi(def.result)>0)drain(forgeQi(def.result));
        kit=temp;for(int k:picked)if(k>=0)--nodes[k].stock;
    }
    return Forged;
}
bool Trip::craft(int id){
    if(act!=Free||!alive()||!grounded()||swimming())return false;
    int result=canMake(id);
    if(result!=Forged){emit(Sig(result));return false;}
    start(CraftTime,fieldTrip?forgeFrames(forgeList[id].result):(forgeList[id].jade?72:43),id);return true;
}
// The first empty fruit socket starts the clock. Removing the second
// fruit cannot postpone it. Trees and scattered fruit are distinct nodes.
void Trip::pluck(Node& tree){
    if(tree.kind!=Kind::Tree||tree.stock>=2||tree.sprout>=0)return;
    tree.sprout=tick+FruitTicks;
    if(nextFruit<0||tree.sprout<nextFruit)nextFruit=tree.sprout;
}
void Trip::regrow(){
    if(nextFruit<0||tick<nextFruit)return;
    nextFruit=-1;
    for(auto& tree:nodes){
        if(tree.kind!=Kind::Tree||tree.sprout<0)continue;
        while(tree.stock<2&&tick>=tree.sprout){
            ++tree.stock;
            tree.sprout+=FruitTicks;
        }
        if(tree.stock>=2)tree.sprout=-1;
        else if(nextFruit<0||tree.sprout<nextFruit)nextFruit=tree.sprout;
    }
}
bool Trip::gather(int i){
    if(!eligible(i))return false;
    Node& u=nodes[i];
    if(u.kind==Kind::Chest){
        int before=kit.total();
        auto& from=u.contents;
        if(from.pouch&&!kit.give(from.pouch))from.pouch=0;
        for(auto& cell:from.slots)if(cell.item){
            cell.n=kit.give(cell.item,cell.n,weapon(cell.item)&&!kit.armed());
            if(!cell.n)cell={};
        }
        if(!from.total()){u.stock=0;u.contents={};}
        if(before==kit.total()){emit(Full);return false;}
        emit(Back,0,kit.total()-before);return true;
    }
    int stock=u.kind==Kind::Tree?1:u.stock;
    // The first thread can be tied straight around a full hand, without
    // destroying that item and without auto-using anything from the pack.
    if(fieldTrip&&u.item==Thread&&!kit.pouch&&kit.count()&&kit.amount(Thread)==0){
        --u.stock;u.last=tick;kit.pouch=Sack;++creations;++gathered;emit(Forged,Sack);return true;
    }
    // Unbagged fruit goes into the hand. Once a bag is woven food prefers store slots.
    int moved=stock-kit.give(u.item,stock,weapon(u.item)&&!kit.armed());
    if(!moved){emit(Full,u.item);return false;}
    u.stock-=moved;u.last=tick;pluck(u);gathered+=moved;lastFind=tick;emit(Take,u.item,moved);
    return true;
}
bool Trip::use(int t){
    if(act!=Free||!alive()||!fruit(t)||!grounded())return false;
    if(!kit.amount(t)){emit(NoRecipe,t);return false;}
    if((t==Scarlet&&blood>=MaxBlood)||(t==Indigo&&qi>=MaxQi)){if(!fieldTrip)emit(Still,t);return false;}
    start(Drinking,45,t);return true;
}
bool Trip::exchange(int i,int j){
    if(!alive()||act!=Free||!kit.open(i)||!kit.open(j)||i==j)return false;
    std::swap(kit.slots[i],kit.slots[j]);
    if(i==kit.slot||j==kit.slot){forgetHand();start(Swapping,fieldTrip?DrawFrames:30,kit.slot);}
    return true;
}
bool Trip::equip(int k){
    if(!alive()||act!=Free||!kit.open(k))return false;
    int t=kit.slots[k].item;
    if(fruit(t)&&(!fieldTrip||k>=3))return use(t);
    if(k>=3)return exchange(k,kit.slot);
    if(kit.slot==k)return false;
    forgetHand();start(Swapping,fieldTrip?DrawFrames:30,k);return true;
}
bool Trip::toss(int k){
    if(!alive()||act!=Free||!kit.open(k)||!kit.slots[k].item)return false;
    int t=kit.slots[k].item;
    if(!kit.take(t,k))return false;
    add(dropPoint(p+dir(face)*1.1),Kind::Loose,t);emit(Drop,t,1);
    return true;
}
bool Trip::summon(int t){
    if(!practice||!alive()||!weapon(t))return false;
    kit.pouch=Satchel;kit.slots[kit.slot]={t,1};qi=MaxQi;blood=MaxBlood;
    start(Swapping,24,kit.slot);bolts.clear();emit(Applied,t);
    return true;
}
int Trip::lastLost()const{
    int id=nearest(0,Kind::Chest);
    if(id>=0)return id;
    double best=1.e20;
    for(int i=0;i<int(nodes.size());++i){
        const Node& b=nodes[i];
        if(b.lost&&b.harvest()&&(b.p-p).len2()<best){best=(b.p-p).len2();id=i;}
    }
    return id;
}
void Trip::lose(){
    recoilVelocity={};braceUntil=beamSlowUntil=0;recoilAt=-999;
    ++falls;
    if(fieldTrip){
        // The marker leads to the empty bag. Each occupied slot also
        // lands as a real, individually recoverable stack in this layer.
        if(kit.pouch){
            int bagId=add(dropPoint(p),Kind::Chest,0);
            nodes[bagId].contents.pouch=kit.pouch;nodes[bagId].lost=true;
        }
        int part=0;
        for(const auto& cell:kit.slots)if(cell.item){
            double a=face+part*2.39996323;
            V pos=dropPoint(p+dir(a)*(.78+.21*std::sqrt(double(part++))));
            if((p-pos).len()>2.29||std::abs(height(pos)-h)>1.65||
                (inside?!lake::passage(pos,.32):!terrain->visible(p,h+1.22,pos,height(pos)+.52,false)))
                pos=dropPoint(p+dir(a+.8)*.46);
            int itemId=add(pos,Kind::Loose,cell.item,cell.n);
            if(!eligible(itemId))nodes[itemId].p=p;
            nodes[itemId].lost=true;
        }
        primaryAt=-1;falling=false;forgetHand();
    }else if(kit.total()){
        int n=add(dropPoint(p),Kind::Chest,0);nodes[n].contents=kit;
    }
    if(fieldTrip){
        bladeArt.clear(*this);queuedUntil=queuedPickup=-1;chargedSwing=-1;
        binding=readied=-1;focusFrames=slowPulse=pulsePhase=0;pulseKeys={};scanStart=-999;sight=0;scaling=false;
    }
    kit={};qi*=.5;blood=0;
    state=Ghost;act=Free;duck=false;h=height(p);v={};vz=0;charge=0;tool=0;
    scanUntil=-1;spend=0;emit(Down);
}
bool Trip::meditate(){
    if(state!=Ghost||act!=Free||tick<stunUntil)return false;
    start(Meditate,1201);return true;
}
void Trip::finish(bool success){
    if(ended()||(fieldTrip&&(!success||!alive()||border(p)>0.)))return;
    state=success?Out:TooLate;act=Free;emit(Return,0,success?kit.total():0);
}
}
