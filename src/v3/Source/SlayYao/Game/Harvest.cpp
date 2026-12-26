#include "Trail.h"
#include "Hollow.h"
#include "Landing.h"
namespace valley {

void Trip::depart(const Basin& scene,uint32_t rng){
    *this=Trip{};
    terrain=&scene;seed=rng?rng:8541;random.state=seed;fieldTrip=true;
    state=Roam;kit.pouch=Sack;
    seedFields();
    p=walkline(-62.);
    V ready=p;
    if(landingSite(*this,p,ready))p=ready;
    h=height(p);safeAt=anchor=p;
    face=aim=trackBearing(p.x);
    bladeArt.clear(*this);
    detect();
}

void Trip::seedFields(){
    nodes.reserve(320);
    add(SealSite,Kind::Altar,Prism,0,580,3.44);
    // Keep a reliable bank for first-time players. The silk can be woven
    // before the valley forks. The fruit and the vein use the existing art.
    auto site=[&](int kind,V p,bool fixed=false){
        double r=fruit(kind)?.204:kind==Thread?0.:kind==Iron?.61:.71;
        int id=add(p,fruit(kind)?Kind::Tree:kind==Thread?Kind::Silk:Kind::Ore,
            kind,fruit(kind)?2:kind==Thread?1:0,kind==Iron?90:kind==Jade?164:0,r);
        nodes[id].anchored=fixed;
    };
    site(Thread,roadSide(-57.95,-1.14));
    site(Scarlet,orchard(),true);
    site(Indigo,roadSide(-47.85,-2.17));
    site(Iron,roadSide(-35.2,-1.25),true);
    site(Thread,roadSide(-31.,1.42));
    // Search for usable patches, not just unoccupied centre points. At
    // least two directions must offer a level, visible, reachable face.
    auto plant=[&](int type,V goal,double search,double edge,double outer){
        const bool tree=fruit(type);
        const double margin=tree?1.16:type==Thread?.37:.83;
        double best=1.e9;V spot{};
        for(int k=0;k<168;++k){
            V q=goal+dir(2.399963*k)*std::sqrt(k/167.)*search;
            if((q-lake::centre).len()<62.||border(q)<14.||crossing(q)||terrain->wet(q)>.015||bankDist(q)<.68)continue;
            // The island has its own pair of orchards and surveyed veins.
            // Neither the road scatter nor a mainland search may add more.
            if((tree||type==Jade)&&lake::island(q)>0.)continue;
            if(lake::shore(q)>0.&&lake::bare(q,1.1))continue;
            if((q-SealSite).len2()<sq(11.)|| (q-anchor).len2()<.01)continue;
            double gap=terrain->roadGap(q);
            if(std::abs(q.x)<63.&&std::abs(q.y)<40.)gap=std::min(gap,trailDist(q));
            if(gap<edge||gap>outer||terrain->cover(q)>.45)continue;
            const double slope=terrain->gradient(q).len();
            if(slope>(tree?.42:type==Thread?.47:.65))continue;
            const double floor=terrain->z(q);
            if(terrain->blocked(q,floor,tree?3.5:1.7,margin,true)||height(q)>floor+.10)continue;
            bool space=true;
            for(const auto& old:nodes){
                if((old.p-q).len2()<sq((old.kind==Kind::Tree||tree?4.3:3.45)+old.rad)){space=false;break;}
            }
            if(!space)continue;
            int approaches=0;
            for(int j=0;j<8;j++){
                V from=q+dir(j*Pi*.25)*1.58;
                const double z=height(from);
                if(std::abs(z-floor)>.66||terrain->blocked(from,z+.08,1.7,.41)||terrain->wet(from)>.1)continue;
                if(terrain->visible(from,z+1.35,q,floor+.78,false))approaches++;
            }
            if(approaches<3)continue;
            double quality=k*.06+slope*2.6-.31*approaches+.29*std::abs(gap-edge-1.4);
            if(quality<best){best=quality;spot=q;}
            if(approaches>=6&&k>12)break;
        }
        if(best>=1.e8)return false;
        site(type,spot);
        return true;
    };
    // One longer way round the first vein rewards following the upper trail.
    // Surveyed shelf along the loop. The tight canopy defeats a generic
    // clearing search at this fork and left some runs with no early jade.
    site(Jade,glade(4.5)+dir(gladeBearing(4.5)).side()*2.01);
    plant(Iron,glade(8.8),9.,1.75,8.);
    plant(Indigo,walkline(11.)+V{0.,3.},10.,1.96,9.);
    plant(Thread,walkline(22.)+V{0.,-2.},9.,1.32,8.);
    // Two independent approaches to the gate, plus slower routes around
    // each side of the mountain and across the far saddle. The centre of
    // the entry lane, the swimming approach and the chimney stay clear.
    site(Jade,{-6.55,113.15});
    site(Jade,{9.5,113.2});
    for(int i:{14,2,5,8})site(Jade,lake::vein(i));
    site(Scarlet,{-13.8,110.6});
    site(Indigo,lake::vein(11));
    site(Scarlet,lake::vein(3));
    site(Indigo,lake::vein(4));
    // A few landmarks consistently have supplies. Exact secondary positions
    // vary each run but stay in their own soil / biome.
    auto cluster=[&](V centre,double spread,std::initializer_list<int> species){
        for(int kind:species)plant(kind,centre+random.disc(spread),17.,kind==Thread?1.8:2.35,18.5);
    };
    for(V q:std::vector<V>{{-149,-40},{-137,29},{-243,168},{-165,186},{-261,-44},{-85,-113},{94,-113},
        {183,61},{153,145},{257,32},{-10,113},{-203,-226},{-249,63},{-124,246},{182,264},{89,327},
        {279,136},{-319,-89},{-309,90},{128,-250},{-83,77},{-26,178},{53,113},{-60,-237}}){
        cluster(q,11.,{Thread,Scarlet,Indigo,Thread});
    }
    for(V q:std::vector<V>{{-122,-128},{-175,-184},{-228,222},{55,241},{6,238},{119,207},
        {-138,121},{85,-172},{42,-238},{141,-127},{-10,-147},{171,86},
        {222,-182},{304,-91},{-13,-267},{-245,-113},{-34,318},{65,57}}){
        cluster(q,11.,{Iron,Iron});
    }
    // The glade and these fifteen districts contain two thirds of the
    // catalysts. Do not advance the run's random stream just to jitter a
    // vein. Retry in the same district if a tree took the original shelf.
    Random seams{(seed^0x358ad161u)|1u};
    constexpr V districts[]={{-131,-129},{-240,-73},{116,-153},{246,-85},
        {-147,42},{-275,137},{-268,-173},{-160,-240},{-53,-153},
        {52,-90},{126,-263},{262,-201},{282,132},{217,239},{-142,305}};
    for(V q:districts){
        if(plant(Jade,q+seams.disc(6.),28.,1.5,40.))continue;
        if(plant(Jade,q,44.,1.,120.))continue;
        plant(Jade,q,68.,.8,1.e6);
    }
    // Satellite finds at intervals along the trail system. The road itself
    // stays clear. Only the fruit on existing trees may grow back.
    for(const auto& road:terrain->roads){
        double toNext=random.range(21.,68.);
        for(size_t k=1;k<road.size();++k){
            const V here=road[k],step=here-road[k-1];
            toNext-=step.len();
            if(toNext>0)continue;
            toNext+=random.range(52.,101.);
            if(here.len2()<sq(72.))continue;
            V shoulder=here+step.norm().side()*random.range(2.3,5.6)*(random.choose(2)?1.:-1.);
            int kind=Iron;
            if(terrain->z(shoulder)>115.)kind=Iron;
            else if(bankDist(shoulder)<16.)kind=random.choose(2)?Thread:Indigo;
            else{
                const int mix[]={Scarlet,Indigo,Iron,Thread,Iron,Scarlet,Thread};
                kind=mix[random.choose(7)];
            }
            plant(kind,shoulder,9.,kind==Thread?1.6:2.05,7.1);
        }
    }
    inside=true;
    site(Jade,{-10.,179.});
    site(Jade,{9.,193.});
    add(lake::centre,Kind::Loose,Prism);
    inside=false;
}

V Trip::dropPoint(V where)const{
    if(!fieldTrip)return clear(where);
    // Never push a broken vein or a player's only bag into a tree, under
    // water or beyond a cliff edge. A local floor is safer than open sky.
    V chosen=p;
    double best=1.e9;
    for(int i=0;i<55;i++){
        V q=limit(where+dir(i*2.39996)*(.29*std::sqrt(double(i))),.65);
        double z=height(q);
        if(inside?!lake::passage(q,.72):(lake::shaft(q,-.34)||terrain->blocked(q,z+.088,1.11,.202)))continue;
        bool clearSpot=true;
        for(const auto& b:nodes)if(local(b)&&b.solid()&&(q-b.p).len2()<sq(b.rad+.16)){clearSpot=false;break;}
        if(!clearSpot)continue;
        double score=(q-where).len()+.38*std::abs(z-h)+1.6*terrain->wet(q)+.46*terrain->cover(q);
        if((q-p).len()<3.&&((!inside&&!terrain->visible(p,h+1.28,q,z+.43,false))||std::abs(z-h)>2.1))score+=16.;
        if(score<best){chosen=q;best=score;}
        if(score<.24)break;
    }
    return chosen;
}

V Trip::rimMark()const{
    // Compare nearby valleys on the actual contour. The paper marker
    // remains inside, but beyond it every outward direction leads home.
    double best=1.e9;V pick{};
    for(int i=0;i<400;i++){
        double a=i*Tau/400.;
        V u=dir(a),q=u*(rim(a)-.92);
        double score=(q-p).len()+terrain->wet(q)*22.+terrain->gradient(q).len()*4.;
        if(terrain->blocked(q,height(q)+.1,1.62,.5))score+=26.;
        if(score<best){best=score;pick=q;}
    }
    return pick;
}
bool Trip::visibleSite(int idx,double high)const{
    const Node& b=nodes[idx];
    if(!local(b))return false;
    const double z=b.kind==Kind::Loose||b.kind==Kind::Chest?height(b.p):h0(b.p);
    V delta=p-b.p;
    // Test the facing surface. Apple branches, unlike the trunk behind
    // them, are reachable. The exposed vein shares the underlying cliff.
    const double inset=std::min(delta.len()*.8,b.kind==Kind::Tree?.59:b.rad*.82);
    const V toward=b.p+delta.norm()*inset;
    if(inside){
        for(int k=1;k<=16;++k){
            double f=k/16.;if(inRock(p+(toward-p)*f,blend(h+1.22,z+high,f),.015))return false;
        }
    }else if(!terrain->visible(p,h+1.22,toward,z+high,false))return false;
    const V line=toward-p;
    if(line.len2()>.01)for(const auto& other:nodes){
        if(!local(other)||&other==&b||!other.solid()||(other.p-p).len2()>sq(line.len()+other.rad))continue;
        double f=clip((other.p-p).dot(line)/line.len2());
        if((p+line*f-other.p).len2()>sq(other.rad*.92))continue;
        if(blend(h+1.22,z+high,f)<h0(other.p)+(other.kind==Kind::Altar?7.:other.kind==Kind::Tree?3.2:1.56))return false;
    }
    return true;
}
}
