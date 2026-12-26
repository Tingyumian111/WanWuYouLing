#include "Trail.h"

namespace valley {
int Trip::add(V at,Kind k,int type,int amount,int life,double radius){
    Node entry{at,k,type,amount,life,life,radius};entry.inCave=inside;
    // The pickup and drop cycle is unbounded on a leisurely outing. Keep
    // fixed resource indices stable and reuse only exhausted mobile drops.
    if(fieldTrip&&(k==Kind::Loose||k==Kind::Chest)){
        for(int i=int(nodes.size())-1;i>=0;--i){
            Node& past=nodes[i];
            if(past.kind!=Kind::Loose&&past.kind!=Kind::Chest)break;
            if(past.stock==0&&queuedPickup!=i&&!(act==Plucking&&task==i)){past=entry;return i;}
        }
    }
    nodes.push_back(entry);return int(nodes.size())-1;
}
void Trip::slide(V& q,double foot)const{
    if(!inside)terrain->slide(q,foot,.31);
    for(auto& a:nodes){
        if(!local(a)||!a.solid()||(a.p-q).len2()>sq(a.rad+.34))continue;
        if(a.kind==Kind::Ore&&!fieldTrip&&foot>h0(a.p)+a.rad*1.68+.35)continue;
        if(fieldTrip&&!inside&&a.kind==Kind::Altar&&q.y<a.p.y&&std::abs(q.x)<2.98){
            q.y=a.p.y-a.rad-.34;continue;
        }
        V d=q-a.p;q=a.p+(d.len()<.001?V{0,1}:d.norm())*(a.rad+.34);
    }
}
V Trip::clear(V at)const{
    V q=limit(at,.91);
    for(int i=0;i<4;i++){slide(q,height(q));q=limit(q,.91);}
    return q;
}
V Trip::vacant(V wanted,double distanceFrom,double limitGrad)const{
    V q=clear(wanted);
    for(int k=0;k<270;k++){
        V a=limit(wanted+dir(k*2.39996)*(.51*std::sqrt(k)),1.);
        if(terrain->wet(a)>.025||terrain->gradient(a).len()>limitGrad)continue;
        if(terrain->blocked(a,h0(a),1.6,distanceFrom,true))continue;
        bool free=true;
        for(auto& b:nodes)if(b.shown()&&(a-b.p).len2()<sq(b.rad+distanceFrom)){free=false;break;}
        if(free)return a;
    }
    return q;
}
void Trip::stock(){
    add({0,0},Kind::Altar,Prism,0,2760,2.93);
    if(practice){
        for(auto q:std::vector<V>{{-5.,-1.},{-.4,6.2},{5.,4.4},{0.,-6.7}}){
            V spot=vacant(p+q,1.38,.44);
            add(spot,Kind::Stake,Iron,0,420,.52);
        }
        add(vacant(p+V{2,1.4},1.21),Kind::Ore,Jade,0,190,.78);
        return;
    }
    auto put=[&](int type,V spot,double adjust=0){
        Kind which=type==Thread?Kind::Silk:fruit(type)?Kind::Tree:Kind::Ore;
        double r=which==Kind::Tree?.24:which==Kind::Silk?.0:type==Jade?.87:.68;
        V a=vacant(spot+random.disc(adjust),r+1.28,.48);
        if(terrain->wet(a)>.13||crossing(a)||a.len()<12.||terrain->blocked(a,h0(a),2.,r+.45))return;
        int hp=which!=Kind::Ore?0:type==Jade?186:96;
        add(a,which,type,which==Kind::Tree?2:which==Kind::Silk?1:0,hp,r);
    };
    // The southern trail is the recommended first landing. The shortcut to the quarry
    // has enough gear for a first craft; the other groves support alternative routes.
    put(Thread,{-159,-33.6});put(Indigo,{-154,-29});put(Scarlet,{-152,-36});put(Iron,{-148,-27});
    put(Iron,{-138,-29});put(Thread,{-145,-23});
    for(auto hub:std::vector<V>{{-237,-5},{-191,145},{-74,108},{-71,-89},{82,15},{-8,158},{-227,-171},{187,-34},{188,215},{76,-124},{23,-234},{-62,-14},{-174,212},{-122,-128},{-18,43},{-245,-254},{212,-178},{14,-84},{-14,233}}){
        put(Scarlet,hub,11.);put(Indigo,hub,11.);
        put(Thread,hub,13.);put(Iron,hub,13.);
    }
    for(auto hub:std::vector<V>{{18,-129},{-41,-168},{69,-135},{-106,-231},{74,233},{205,-146},{202,175},{88,25},{-77,58}}){
        for(int n=0;n<5;n++)put(n<3?Iron:Jade,hub,19.);
    }
    for(auto hub:std::vector<V>{{129,51},{-219,249},{-38,-132},{-96,-39},{232,10},{37,-26},{-171,-118},{-91,154},{15,-269},{91,-178}})put(Jade,hub,9.);
    for(auto hub:std::vector<V>{{-163,168},{-215,127},{-249,119},{-111,-46},{-243,-141},{284,154},{33,213},{157,-18},{-49,-154}}){
        for(int i=0;i<4;i++)put(i<2?Thread:i==2?Scarlet:Indigo,hub,28.);
    }
    for(int i=0;i<25;i++){
        V q{random.range(-291,292),random.range(-289,284)};
        if(q.len()>65&&std::abs(q.y-riverY(q.x))>width(q.x)+7)
            put(random.choose(2)?Thread:Iron,q);
    }
}
void Trip::restart(const Basin& map,uint32_t key,bool training){
    *this=Trip{};
    terrain=&map;seed=key?key:8541;random.state=seed;
    practice=training;
    p=practice?V{-12.,-8.}:V{-162.,-31.};
    stock();anchor=vacant(p,.78,.41);safeAt=p=anchor;
    face=aim=(-p).angle();
    if(practice){
        state=Roam;h=height(p);kit.pouch=Satchel;
        kit.give(Thin);kit.give(Heavy);kit.give(Guard);kit.give(Scarlet,4);kit.give(Indigo,4);
        kit.give(Iron,4);kit.give(Jade,4);kit.give(Thread,4);
    }else{
        state=Sky;h=baseSky=128.;
    }
    detect();
}
int Trip::nearest(int type,Kind k)const{
    int idx=-1;double score=1.e9;
    for(int i=0;i<int(nodes.size());i++){
        auto& a=nodes[i];if(a.kind!=k||(type&&type!=a.item)||(!a.harvest()&&!a.intact()))continue;
        double q=(a.p-p).len2();if(q<score){score=q;idx=i;}
    }return idx;
}
int Trip::relicSource()const{
    if(prize()||nodes.empty())return -1;
    if(fieldTrip){
        int relic=nearest(Astra,Kind::Loose);if(relic>=0)return relic;
        for(int i=1;i<int(nodes.size());++i)if(nodes[i].harvest()&&(nodes[i].item==Prism||nodes[i].contents.amount(Prism)))
            return local(nodes[i])?i:0;
    }
    if(nodes.front().intact())return 0;
    int index=nearest(Prism,Kind::Loose);
    if(index>=0)return index;
    for(int i=1;i<int(nodes.size());++i){
        const Node& b=nodes[i];
        if(b.kind==Kind::Chest&&b.stock&&b.contents.amount(Prism))return i;
    }
    return -1;
}
int Trip::focusTarget(double bearing)const{
    if(!suspended())return -1;
    int nearest=-1;
    double best=.255;
    for(int i=1;i<int(nodes.size());++i){
        const auto& n=nodes[i];
        if(!local(n)||(!n.harvest()&&!n.intact())||n.remember<tick)continue;
        const V d=n.p-p;
        if(d.len2()<sq(2.7)||d.len2()+sq(h0(n.p)-h)>sq(sight))continue;
        const double value=std::abs(wrapped(d.angle()-bearing))+.06*d.len()/sight;
        if(value<best){nearest=i;best=value;}
    }
    return nearest;
}
void Trip::detect(){
    nearby=pointed=-1;if(!alive())return;
    double nearestPick=1.e9,nearestHit=1.e9;
    for(int i=0;i<int(nodes.size());++i){
        auto& node=nodes[i];if(!node.shown()||!local(node))continue;
        V d=node.p-p;double dist2=d.len2();
        if((act==Focus||tick==scanStart||tick%6==0||tick==1)&&tick<scanUntil&&dist2<sq(sight)
           &&(!fieldTrip||dist2+sq(h0(node.p)-h)<=sq(sight)))node.remember=scanUntil;
        if(dist2>sq(11.+node.rad))continue;
        double len=d.len();double front=dir(aim).dot(d.norm());
        if(node.harvest()&&eligible(i)){
            double score=len-node.rad-.47*front-(node.kind==Kind::Chest&&!kit.pouch?4.:node.lost?3.1:0.);
            // Keep a full stack from permanently hiding a different item at
            // the same spot. If none fits, leave the closest one selected
            // so the player can still see what to make room for.
            if(fieldTrip&&kit.count()==kit.quick()+kit.stores()){
                const bool tie=node.item==Thread&&!kit.pouch&&!kit.amount(Thread);
                if(!tie){
                    Kit probe=kit;
                    bool fits=false;
                    if(node.kind==Kind::Chest){
                        fits=node.contents.pouch&&probe.give(node.contents.pouch)==0;
                        for(auto& cell:node.contents.slots)if(!fits&&cell.item)fits=probe.give(cell.item)==0;
                    }else fits=probe.give(node.item)==0;
                    if(!fits)score+=12.;
                }
            }
            if(score<nearestPick){nearby=i;nearestPick=score;}
        }
        if(node.intact()&&front>.53&&std::abs(h0(node.p)-h)<3.3&&
              (fieldTrip?visibleSite(i,.93):terrain->visible(p,h+1.22,node.p,h0(node.p)+.79,false))){
            double score=len-node.rad-front*2.7;
            if(score<nearestHit){pointed=i;nearestHit=score;}
        }
    }
}
double Trip::view(V eye,double up,V dest,double top)const{
    // Camera sweep only checks hard objects. Shrubs remain as actual foreground cover.
    V line=dest-eye;
    int steps=std::max(1,int(std::ceil(line.len()/.135)));
    double before=0;
    std::array<const Node*,40> close{};int count=0;
    for(auto& b:nodes)if(local(b)&&b.solid()&&(b.p-eye).len2()<=sq(line.len()+b.rad+.16)&&count<40)close[count++]=&b;
    for(int i=1;i<=steps;i++){
        double f=double(i)/steps;
        V at=eye+line*f;double z=blend(up,top,f);
        if(inRock(at,z,.22))return before;
        if(!inside&&terrain->blocked(at,z-.15,.22,.16))return before;
        for(int j=0;j<count;j++){
            const auto& a=*close[j];
            if((at-a.p).len2()<sq(a.rad+.13)&&z<h0(a.p)+(a.kind==Kind::Tree?3.7:2.19*a.rad+.48))return before;
        }
        before=f;
    }return 1.;
}
}
