#include "HuntTerrain.h"
#include "Trail.h"
#include "HuntTraits.h"
#include "Hollow.h"
#include "Contacts.h"

namespace valley::ground {
namespace {
bool floating(int t){return t>=HHeart&&t<=HKing;}
// Same near-interval as Basin::visible, with a cheaper broad phase. Avoid
// re-casting a vertical ray through all rock meshes at each sight sample.
// Settled props store a conservative horizontal extent and top; a body ray
// only needs to intersect their actual solid between the two endpoints.
bool outsideRay(const Basin& w,V a,double za,V b,double zb,bool foliage){
    const V d=b-a;
    const int n=int(std::ceil(d.len()/.24));
    const double step=1./std::max(1,n);
    for(int i=1;i<n;++i){
        const double t=i*step;
        const V p=a+d*t;
        const double z=blend(za,zb,t);
        if(w.z(p)>z)return false;
        if(w.index(p-V{.025,.025})!=w.index(p+V{.025,.025})){
            if(w.floor(p)>z||w.blocked(p,z,.035,.025,foliage&&i>4))return false;
            continue;
        }
        bool cast=false;
        for(int k:w.cells[w.index(p)]){
            const Prop& o=w.prop[k];
            if(o.kind==Form::Hedge){
                if(foliage&&i>4&&z<o.z+o.sz*.87&&(o.pos-p).len2()<sq(o.sx*.56+.025))return false;
                continue;
            }
            if(o.kind!=Form::Fir&&o.kind!=Form::Elm){
                if(z>o.z+o.high||(o.pos-p).len2()>sq(o.radius+.025))continue;
                if(!cast&&rockFloor(w,p)>z)return false;
                cast=true;
            }
            if(propBlocked(w,o,p,z,.035,.025))return false;
        }
    }
    return true;
}
bool shut(const Trip& g){
    return !g.nodes.empty()&&g.nodes.front().kind==Kind::Altar&&g.nodes.front().intact();
}
bool nearby(const Node& n,bool cave){return n.solid()&&(n.kind==Kind::Altar||n.inCave==cave);}
bool rimClear(V p,double r){return p.len2()<sq(339.)||border(p)>.38+r;}
bool throat(V p){return p.y>124.&&p.y<131.&&std::abs(p.x)<2.55;}
double draft(int t){
    if(floating(t))return 0.;
    return t==HWolf?.49:t==HWind?.62:t==HCrownWolf?.76:.94;
}
struct StepAt {V p;double z,wet;bool cave;};
StepAt surface(const Trip& g,V p,bool cave,int t){
    if(cave)return {p,lake::bed(p),0.,true};
    const Basin& w=*g.terrain;
    double z=w.floor(p),d=w.wet(p);
    if(d>0.){
        const double water=w.z(p)+d;
        d=std::max(0.,water-z);z=std::max(z,water-draft(t));
    }
    return {p,z,d,false};
}
bool galleryClear(V p,double radius){
    if(!lake::passage(p,radius+.10))return false;
    if(lake::passage(p,2.25*radius+.20))return true;
    // Near a sloping wall a horizontal radius at the centre underestimates
    // shoulder width. Check the leading/trailing arcs of the footprint too.
    for(double s:{-.95,-.78,-.48,.48,.78,.95}){
        const double y=p.y+s*radius;
        if(y<lake::mouth)continue;
        if(std::abs(p.x-lake::offset(y))+.09+radius*std::sqrt(1.-s*s)>lake::half(y))return false;
    }
    return true;
}
// The top of the mountain and the gallery share XY but never a floor. Do
// not use Trip::height here; the player's layer is independent of this body.
bool fits(const Trip& g,const HuntActor& a,StepAt q){
    const double r=a.radius;
    if(q.cave){
        if(!galleryClear(q.p,r)||q.z+a.height+.08>lake::ceiling(q.p))return false;
    }else{
        if(!rimClear(q.p,r)||lake::shaft(q.p,-r-.24)||lake::aperture(q.p))return false;
        const Basin& w=*g.terrain;
        if(!throat(q.p)&&q.wet<.15&&w.gradient(q.p,.38).len2()>sq(floating(a.type)?1.86:1.52))return false;
        const double ankle=floating(a.type)?.22:.15;
        if(w.blocked(q.p,q.z+ankle,std::max(.5,a.height-ankle),r))return false;
    }
    for(const auto& n:g.nodes)
        if(nearby(n,q.cave)&&(n.p-q.p).len2()<sq(n.rad+r))return false;
    return true;
}
// Only the low mouth changes layers. This check runs on each short sweep,
// including externally applied knockback and forward attack motion.
bool nextLayer(const Trip& g,V old,double z,bool cave,V p,double radius,bool& result){
    result=cave;
    if((cave&&p.y<lake::mouth)||(!cave&&old.y<=lake::mouth&&p.y>=lake::mouth&&p.y>old.y&&
            std::abs(p.x)<2.8&&z<lake::base+3.5)){
        if(shut(g)||std::abs(p.x)>std::min(2.34,2.9-radius))return false;
        result=!cave;
    }
    return true;
}
bool stepTo(const Trip& g,const HuntActor& a,V p,StepAt& q){
    bool cave;
    if(!nextLayer(g,a.p,a.h,a.inside,p,a.radius,cave))return false;
    q=surface(g,p,cave,a.type);
    const double ds=(p-a.p).len();
    const double rise=q.z-a.h;
    if(std::abs(rise)>(floating(a.type)?.105+1.65*ds:.075+1.34*ds))return false;
    return fits(g,a,q);
}
void setPose(HuntActor& a,StepAt q){
    a.p=q.p;a.h=q.z;a.inside=q.cave;a.nav.wet=q.wet;
}
bool travel(const Trip& g,HuntActor& a,V delta,double dt){
    const V start=a.p;
    const double z=a.h;
    const int steps=std::max(1,int(std::ceil(delta.len()/.16)));
    for(int j=1;j<=steps;++j){
        StepAt q;
        if(!stepTo(g,a,start+delta*(double(j)/steps),q))break;
        setPose(a,q);
    }
    const V advance=a.p-start;
    const double d=advance.len();
    a.v=advance/std::max(1.e-6,dt);
    const double grade=d>.00001?clip((a.h-z)/d,-1.5,1.5):0.;
    a.nav.slope=blend(a.nav.slope,grade,clip(dt*13.));
    return d>.00001;
}
}
double height(const Trip& g,V p,bool inside,int type){return surface(g,p,inside,type).z;}
double eye(const HuntActor& a){
    return a.h+a.height*(a.type<=HCrownWolf?.72:floating(a.type)?.73:.86);
}
bool place(const Trip& g,HuntActor& a,V at,bool inside,double spread){
    if(!g.terrain)return false;
    const int count=spread<=0.?0:std::clamp(int(spread*spread*6.),8,192);
    for(int i=0;i<=count;++i){
        const V p=i?at+dir(i*2.399963)*std::sqrt(double(i)/count)*spread:at;
        auto q=surface(g,p,inside,a.type);
        if(!fits(g,a,q))continue;
        if(i>0&&a.live()&&(a.p-at).len2()<.001&&
            (std::abs(q.z-a.h)>.78||!line(g,a.p,a.h+.72,a.inside,p,q.z+.72,inside,false)))continue;
        a.nav={};a.nav.pivot=p;a.v={};setPose(a,q);return true;
    }
    return false;
}

bool line(const Trip& g,V a,double eyeZ,bool caveA,V b,double targetZ,bool caveB,bool foliage,int ignoreNode){
    if(ignoreNode>=0&&ignoreNode<int(g.nodes.size())){
        const auto& n=g.nodes[ignoreNode];
        // Aim at the exposed face of a vein or fruit tree, including those
        // attached to the static cliff and oak on the beginner trail.
        if(n.solid()&&(n.p-b).len2()<.01){
            const double inset=std::min((a-b).len()*.8,n.kind==Kind::Tree?.59:n.rad*.82);
            b+=(a-b).norm()*inset;
        }
    }
    // A player descending the hidden shaft is not visible in the chamber
    // until below the ceiling, even if XY coincides with an observer.
    if((caveA&&eyeZ>lake::ceiling(a))||(caveB&&targetZ>lake::ceiling(b)))return false;
    const V span=b-a;
    const double len=span.len();
    double crossing=0.;
    if(caveA!=caveB){
        if(shut(g)||std::abs(span.y)<.0001||(caveA?b.y:a.y)>lake::mouth)return false;
        crossing=(lake::mouth-a.y)/span.y;
        const V aperture=a+span*crossing;
        const double z=blend(eyeZ,targetZ,crossing);
        if(crossing<0.||crossing>1.||std::abs(aperture.x)>2.77||
            z<lake::base||z>lake::ceiling(aperture))return false;
    }
    const Basin& w=*g.terrain;
    if(!caveA&&!caveB){
        if(!outsideRay(w,a,eyeZ,b,targetZ,foliage))return false;
    }else{
        const int steps=int(std::ceil(len/.22));
        for(int i=1;i<steps;++i){
            const double t=double(i)/steps,z=blend(eyeZ,targetZ,t);
            const V p=a+span*t;
            if(caveA==caveB||(t<crossing?caveA:caveB)){
                if(!lake::passage(p,.04)||z<lake::bed(p)||z>lake::ceiling(p))return false;
            }else if(w.floor(p)>z||w.blocked(p,z,.04,.036,foliage&&i>4))return false;
        }
    }
    if(len<.001)return true;
    for(int i=0;i<int(g.nodes.size());++i){
        const auto& n=g.nodes[i];
        if(i==ignoreNode||!n.solid()||(n.p-a).len2()>sq(len+n.rad))continue;
        const double t=clip((n.p-a).dot(span)/(len*len));
        const bool cave=caveA==caveB?caveA:t<crossing?caveA:caveB;
        if(n.kind!=Kind::Altar&&n.inCave!=cave)continue;
        if((a+span*t-n.p).len2()>sq(n.rad*.96))continue;
        const double base=n.inCave?lake::bed(n.p):w.z(n.p);
        const double tall=n.kind==Kind::Altar?7.:n.kind==Kind::Tree?3.2:1.56;
        if(blend(eyeZ,targetZ,t)<base+tall)return false;
    }
    return true;
}
bool projectileClear(const Trip& g,V a,double az,bool ac,V b,double bz,bool bc){
    if(!g.terrain)return false;
    const Basin& w=*g.terrain;
    constexpr double r=.055;
    const V d=b-a;
    const double d2=d.len2(),dz=bz-az;
    double portal=0.;
    if(ac!=bc){
        // Only an open, low arch joins the two layers. A shot overhead
        // must never use the hole in the summit to change layer.
        if(shut(g)||std::abs(d.y)<1.e-9||(ac?b.y:a.y)>lake::mouth)return false;
        portal=(lake::mouth-a.y)/d.y;
        const V mouth=a+d*portal;
        const double z=az+dz*portal;
        if(portal<0.||portal>1.||std::abs(mouth.x)>2.77-r||
           z<lake::base+r||z>lake::ceiling(mouth)-r)return false;
    }
    // Clip against each dynamic trunk / vein cylinder just once per
    // segment, including vertical shots and a grazing hit on the top rim.
    const double reach=std::sqrt(d2)+r;
    for(const auto& n:g.nodes){
        const V c=n.p-a;
        if(c.len2()>sq(reach+n.rad)||!n.solid())continue;
        double lo=0.,hi=1.;
        if(n.kind!=Kind::Altar){
            if(ac==bc&&n.inCave!=ac)continue;
            if(ac!=bc){if(n.inCave==ac)hi=portal;else lo=portal;}
        }
        const double t=d2>1.e-14?clip(c.dot(d)/d2,lo,hi):lo;
        if((c-d*t).len2()>sq(n.rad+r))continue;
        const double base=n.inCave?lake::bed(n.p):w.z(n.p);
        const double top=base+(n.kind==Kind::Altar?7.:n.kind==Kind::Tree?3.2:1.56);
        if(std::abs(dz)>1.e-9){
            const double bottomT=(base-r-az)/dz,topT=(top+r-az)/dz;
            lo=std::max(lo,std::min(bottomT,topT));
            hi=std::min(hi,std::max(bottomT,topT));
            if(lo>hi)continue;
            if((c-d*clip(t,lo,hi)).len2()<=sq(n.rad+r))return false;
        }else if(az>=base-r&&az<=top+r)return false;
    }
    // Sight rays intentionally skip their endpoints. A projectile may
    // travel less than one sight sample in a frame, so include both ends.
    // Test against the actual wood/rock meshes, never a foliage proxy.
    const int steps=std::max(1,int(std::ceil(std::sqrt(d2+dz*dz)/.085)));
    for(int i=0;i<=steps;++i){
        const double t=double(i)/steps,z=az+dz*t;
        const V p=a+d*t;
        if((ac==bc||t<portal)?ac:bc){
            if(!lake::passage(p,r)||z<lake::bed(p)+r||z>lake::ceiling(p)-r)return false;
        }else if(z<w.z(p)+r||w.blocked(p,z-r,2.*r,r,false))return false;
    }
    return true;
}
bool sees(const Trip& g,const HuntActor& a,V p,double z,bool inside,bool foliage,int ignoreNode){
    return line(g,a.p,eye(a),a.inside,p,z,inside,foliage,ignoreNode);
}

namespace {
// Cheap look-ahead for steering and the policy. Broad phase discs are drawn
// from nearby bins only. This is a probe, not collision authority: travel()
// above always checks the actual meshes, even when turning away from a wall.
struct Disc {V offset;double radius2;};
struct Fan {
    const Trip& g;const HuntActor& a;
    Disc obs[96];int count=0;
    Fan(const Trip& game,const HuntActor& actor,double reach,const V* goal=nullptr)
        :g(game),a(actor){
        auto add=[&](V offset,double rad){
            if(count<96&&offset.len2()<sq(reach+rad))obs[count++]={offset,rad*rad};
        };
        for(const auto& n:g.nodes){
            if(!nearby(n,a.inside)||(goal&&(n.p-*goal).len2()<sq(.16)))continue;
            add(n.p-a.p,n.rad+a.radius);
        }
        if(a.inside)return;
        const Basin& w=*g.terrain;
        const V pad{reach+a.radius,reach+a.radius};
        const int lo=w.index(a.p-pad),hi=w.index(a.p+pad);
        for(int y=lo/Basin::Bins;y<=hi/Basin::Bins;++y)
            for(int x=lo%Basin::Bins;x<=hi%Basin::Bins;++x)
                for(int i:w.cells[x+y*Basin::Bins]){
                    const auto& o=w.prop[i];
                    if(o.kind==Form::Hedge||o.high<.15||o.z+o.high<a.h-reach-.1)continue;
                    double r=o.radius;
                    if(o.kind==Form::Crag||o.kind==Form::Stone)r*=.74;
                    else if(o.kind==Form::Timber)r*=.42;
                    else if(o.kind==Form::Stump)r*=.63;
                    add(o.pos-a.p,a.radius+r);
                }
    }
    double free(V d,double reach,double* grade=nullptr)const{
        double best=reach;
        for(int i=0;i<count;++i){
            const Disc& o=obs[i];
            const double along=d.dot(o.offset);
            if(along<=0.)continue;
            const double side2=o.offset.len2()-along*along;
            if(side2>=o.radius2)continue;
            best=std::min(best,std::max(0.,along-std::sqrt(o.radius2-side2)));
        }
        const Basin& w=*g.terrain;
        bool cave=a.inside;V q=a.p;
        double h=cave?lake::bed(q):w.z(q);
        const double start=h;
        double done=0.;
        for(double s:{.43,1.05,1.87,2.82,3.86,5.}){
            s=std::min(s,best);if(s<=done+.0001)break;
            const V p=a.p+d*s;
            bool in;
            if(!nextLayer(g,q,h,cave,p,a.radius,in))break;
            if(in?!lake::passage(p,a.radius+.10):!rimClear(p,a.radius)||lake::shaft(p,-a.radius-.30))break;
            const double v=in?lake::bed(p):w.z(p);
            if(std::abs(v-h)>(s-done)*(floating(a.type)?1.52:1.29)+.095)break;
            done=s;h=v;cave=in;q=p;
        }
        if(grade)*grade=!cave&&w.wet(q)>.16?-1.:clip((h-start)/std::max(.25,done),-.75,.75);
        return done;
    }
};
// The gallery curves under a second surface. A steering horizon along the
// curved portion keeps the requested route in the passage, not in the rock.
V aim(const Trip& g,const HuntActor& a,V goal,bool inside){
    const V p=a.p;
    if(a.inside){
        const V to=inside?goal:lake::gate;
        if(p.y>172.&&to.y>172.)return to;
        if(std::abs(to.y-p.y)<=3.2)return to;
        const double y=p.y+std::copysign(3.1,to.y-p.y);
        return {lake::offset(y),y};
    }
    V to=goal;
    if(inside){
        if(std::abs(p.x)>2.1||p.y<114.||p.y>lake::mouth)to={0.,120.};
        else to=shut(g)?lake::gate:V{0.,131.};
    }
    // Skirt the exposed basalt core for long surface trips between veins.
    // This contains no query for food, enemies or hidden destinations.
    const V r=p-lake::centre,t=to-lake::centre,s=to-p;
    if(r.len2()>sq(51.)&&t.len2()>sq(55.)&&s.len2()>sq(16.)&&r.dot(s)<sq(22.)){
        const double u=clip(-r.dot(s)/s.len2());
        if((r+s*u).len2()<sq(70.)){
            const double angle=std::atan2(r.side().dot(t),r.dot(t));
            const double step=std::min(std::abs(angle),.25+std::acos(clip(78./r.len())));
            const V bend=lake::centre+turn(r.norm(),std::copysign(step,angle))*84.;
            to+=(bend-to)*smooth(.09,.35,std::abs(angle));
        }
    }
    return to;
}
void steer(const Trip& g,HuntActor& a,V goal,V d,double dist,double blockedStep){
    const bool failed=blockedStep>0.;
    auto& n=a.nav;
    const double span=std::min(2.80,dist);
    Fan fan(g,a,span,&goal);
    const double clear=fan.free(d,span);
    if(!failed&&clear>=span-.01){
        n.steer=d;n.side=0.;n.hold=.145;return;
    }
    const double side=n.side==0.?1.:n.side;
    V next=d;
    double best=-10.,choice=0.;
    for(double angle:{.48,-.48,.96,-.96,1.41,-1.41,1.86,-1.86,2.38,-2.38,2.92}){
        const V v=turn(d,side*angle);
        const double space=fan.free(v,span);
        const double score=space/std::max(.2,span)+.65*d.dot(v)+
            (angle>0.&&n.side!=0.?.49:0.)+.12*n.steer.dot(v);
        if(score<=best)continue;
        if(failed){
            StepAt q;
            if(!stepTo(g,a,a.p+v*blockedStep,q))continue;
        }
        next=v;best=score;choice=angle;
        if(space>=span-.01&&angle>0.&&angle<=.96)break;
    }
    n.steer=next;n.hold=failed?.22:.165;
    n.side=choice<0.?-side:side;
}
// A pocket among overlapping roots can defeat a reactive fan. Only if a
// persistent goal fails to make headway, search a 9 m square around this
// body. This is a local detour through known ground, never a search for a
// goal. No global navmesh or unfinished terrain state is shared across runs.
constexpr int Width=13,Mid=Width/2;
constexpr double Pitch=.75;
V waypoint(V centre,int cell){
    return centre+V{double(cell%Width-Mid),double(cell/Width-Mid)}*Pitch;
}
void recover(const Trip& g,HuntActor& a,V goal){
    auto& n=a.nav;
    n.attempted=0.;n.pivot=a.p;n.turns=0;
    if(a.inside||throat(a.p))return;
    constexpr int size=Width*Width;
    struct Cell {int parent=-1,steps=0;double z=0.;};
    const Fan fan(g,a,Pitch*Mid*1.42);
    auto open=[&](V p){
        if(!rimClear(p,a.radius)||lake::shaft(p,-a.radius-.3)||lake::aperture(p))return false;
        for(int i=0;i<fan.count;++i){
            const Disc& o=fan.obs[i];
            if((o.offset-(p-a.p)).len2()<o.radius2)return false;
        }
        return true;
    };
    Cell cells[size];
    int queue[size];
    const int origin=Mid*Width+Mid;
    queue[0]=origin;cells[origin]={origin,0,g.terrain->z(a.p)};
    int head=0,tail=1,best=origin;
    double score=(a.p-goal).len()-.3;
    while(head<tail){
        const int here=queue[head++];
        const Cell& from=cells[here];
        if(from.steps>=int(n.around.size()))continue;
        for(int i:{1,-1,Width,-Width,Width+1,Width-1,-Width+1,-Width-1}){
            const int next=here+i;
            if(next<0||next>=size||std::abs(next%Width-here%Width)>1||cells[next].parent!=-1)continue;
            const V p=waypoint(a.p,next);
            if(!open(p)){cells[next].parent=-2;continue;}
            const double z=g.terrain->z(p);
            if(std::abs(z-from.z)>Pitch*1.29)continue;
            if(std::abs(i)>1&&std::abs(i)!=Width&&!open((p+waypoint(a.p,here))*.5))continue;
            queue[tail++]=next;
            cells[next]={here,from.steps+1,z};
            const double rank=(goal-p).len()+.14*(from.steps+1);
            if(rank<score){best=next;score=rank;}
        }
    }
    for(int i=best;i!=origin;i=cells[i].parent)n.around[n.turns++]=uint8_t(i);
}
}
void sense(const Trip& g,const HuntActor& a,float* out16){
    const Fan fan(g,a,5.);
    V d=dir(a.face);
    for(int k=0;k<8;++k){
        double grade=0.;
        out16[2*k]=float(fan.free(d,5.,&grade)*.2);
        out16[2*k+1]=float(grade);
        d=(d+d.side())*.7071067811865475;
    }
}
bool move(const Trip& g,HuntActor& a,V target,bool targetInside,double speed,double dt){
    const V goal=aim(g,a,target,targetInside);
    const V diff=goal-a.p;
    const double dist=diff.len();
    auto& n=a.nav;
    if(dt<=0.||speed<=0.||dist<.005){a.v={};n.hold=0.;return false;}
    const V d=diff/dist;
    if((target-n.goal).len2()>sq(2.2)||targetInside!=n.caveGoal){
        n.hold=n.side=n.trapped=n.attempted=0.;n.pivot=a.p;n.turns=0;
    }
    n.goal=target;n.caveGoal=targetInside;
    n.hold-=dt;
    const double pace=floating(a.type)?1.:1.-.45*smooth(.04,draft(a.type)+.07,n.wet);
    const double grade=1./std::sqrt(1.+n.slope*n.slope);
    const double step=std::min(speed*dt*pace*grade,dist);
    if(n.turns==0){
        n.attempted+=step;
        if((a.p-n.pivot).dot(d)>.66){n.pivot=a.p;n.attempted=0.;}
        if(n.attempted>3.&&dist>2.)recover(g,a,goal);
    }
    while(n.turns>0){
        const V delta=waypoint(n.pivot,n.around[n.turns-1])-a.p;
        if(delta.len2()<sq(.12)){--n.turns;continue;}
        n.steer=delta.norm();n.hold=n.side=0.;
        if(travel(g,a,n.steer*std::min(delta.len(),step),dt)){
            n.trapped=clip(n.trapped-2.*dt);
            return true;
        }
        n.turns=0;
    }
    if(n.hold<=0.||dist<speed*dt*1.5)steer(g,a,goal,d,dist,0.);
    bool moved=travel(g,a,n.steer*step,dt);
    const bool atGate=!a.inside&&shut(g)&&(a.p-lake::gate).len2()<sq(3.55+a.radius)
        &&(goal-lake::gate).len2()<1.;
    if(!moved&&dist>=1.8&&!atGate){
        steer(g,a,goal,d,dist,step/std::ceil(step/.16));
        moved=travel(g,a,n.steer*step,dt);
    }
    n.trapped=clip(n.trapped+dt*(moved&&a.v.dot(d)>.12*speed?-2.:1.6));
    return moved;
}
bool push(const Trip& g,HuntActor& a,V delta,double dt){
    if(dt<=0.||delta.len2()<1.e-14){a.v={};return false;}
    a.nav.hold=a.nav.side=a.nav.attempted=0.;a.nav.turns=0;
    return travel(g,a,delta,dt);
}
namespace {
// The same route can be replayed by seed without disturbing Trip::random
// (resource placement, inventory and the player's other random draws).
struct Habitat {
    const Trip& g;
    Random rng;
    std::vector<HuntSite> sites;
    explicit Habitat(const Trip& trip,uint32_t seed):g(trip),rng{(seed^0x57819c29u)|1u}{sites.reserve(34);}
    int anchor(V near,int item,double radius)const{
        int at=-1;double best=sq(radius);
        for(int i=1;i<int(g.nodes.size());++i){
            const Node& n=g.nodes[i];
            if(n.inCave||!n.shown()||n.item!=item)continue;
            const double d=(near-n.p).len2();
            if(d<best){at=i;best=d;}
        }
        return at;
    }
    enum class Area { Trail,Gate,Prospect,Valley };
    bool accepts(int type,V p,int start,int focus,Area area,int attempt,int companion=-1){
        const bool first=area==Area::Trail,island=area==Area::Gate,prospect=area==Area::Prospect;
        const bool elite=type==HWind||type==HKing;
        if(island!=(lake::island(p)>0.))return false;
        const Basin& w=*g.terrain;
        const V ore=roadSide(-35.2,-1.25);
        if(border(p)<24.||(p-walkline(-62.)).len2()<sq(33.)||
            (p-ore).len2()<sq(type==HHeart?42.:21.)||(p-lake::centre).len2()<sq(61.))return false;
        if(first&&type==HWolf&&(p-glade(4.5)).len2()<sq(48.))return false;
        for(int i=0;i<int(sites.size());++i){
            const double gap=i<start?(elite?31.:attempt<64?26.:16.):attempt<64?10.5:7.;
            if((sites[i].p-p).len2()<sq(gap))return false;
        }
        const double grade=attempt<64?.49:prospect&&attempt>=144?.94:.70;
        if(w.wet(p)>.025||w.gradient(p).len2()>sq(grade)||w.cover(p)>.65)return false;
        // Both families must fit and see the same opportunities if their
        // starting sides are exchanged. Wolves are wider, cards taller.
        HuntActor a;
        assignTraits(a,island?(elite?HWind:HWolf):type);
        const double tall=island?huntTraits[elite?HKing:HQueen].tall:a.height;
        if(!place(g,a,p)||a.h>w.z(p)+.11||w.blocked(p,a.h+.12,tall,a.radius+.12))return false;
        for(const Node& n:g.nodes){
            if(n.inCave||!n.shown())continue;
            // Loose silk has no solid trunk. A tuft behind the narrow
            // south shelf must not invalidate the whole spawn corridor.
            const double pad=island&&n.kind==Kind::Silk?.96:1.65;
            if((p-n.p).len2()<sq(n.rad+a.radius+pad))return false;
        }
        if(first&&(p-ore).len2()<sq(34.)&&sees(g,a,ore,w.z(ore)+1.2,false,true,4))return false;
        auto open=[&](V point,double z,int node){
            return sees(g,a,point,z,false,true,node)&&
                (!island||line(g,p,a.h+tall*.73,false,point,z,false,true,node));
        };
        if(elite&&((p-lake::gate).len2()>sq(27.)||!open(lake::gate,lake::base+2.,0)))return false;
        if(companion>=0){
            const auto& other=sites[companion];
            const double h=height(g,other.p,false,other.type);
            if((p-other.p).len2()>sq(17.))return false;
            for(int t:{HWind,HKing}){
                const double lead=huntTraits[t].tall,wing=huntTraits[t==HWind?HWolf:HJack].tall;
                const double gaze=t==HWind?.72:.73;
                if(!line(g,p,a.h+wing*gaze,false,other.p,h+lead*.62,false,true)||
                   !line(g,other.p,h+lead*gaze,false,p,a.h+wing*.62,false,true))return false;
            }
        }
        if(focus>=0&&(island||prospect||attempt<48)){
            const Node& n=g.nodes[focus];
            if(!open(n.p,w.z(n.p)+(n.kind==Kind::Ore?.92:.61),focus))return false;
            if(prospect){
                // A solitary hunter needs a way through its local patch,
                // not just a glimpse between trunks across an impassable cut.
                const V d=(n.p-p).norm();
                for(double t=(n.p-p).len()-1.86;t>.52;t-=.75){
                    const V q=p+d*t;
                    if(w.gradient(q).len2()>sq(1.15)||w.blocked(q,w.z(q)+.1,a.height,a.radius+.04))return false;
                }
            }
        }
        const Fan fan(g,a,3.);
        int exits=0;
        for(int k=0;k<8;++k)exits+=fan.free(dir(k*Pi*.25),3.)>2.;
        if(exits<3)return false;
        sites.push_back({type,p,false});
        return true;
    }
    void guard(int type,double side,int companion=-1){
        // North and south are swapped per seed. Keep each pair within
        // unaided sight of its own vein, with no permanent squad link.
        const int focus=anchor({side*8.,113.},Jade,4.);
        const int start=companion<0?int(sites.size()):companion;
        if(companion>=int(sites.size()))return;
        for(int i=0;i<320;++i){
            V p;
            if(companion<0){
                p=side>0.?V{rng.range(16.7,18.8),rng.range(108.,111.9)}:
                          V{rng.range(-18.5,-14.4),rng.range(114.4,118.4)};
            }else{
                const double lateral=rng.range(-7.5,6.);
                if(i<48&&std::abs(lateral)<2.1)continue;
                p=sites[companion].p+V{side*rng.range(9.,15.5),lateral};
            }
            if(accepts(type,p,start,focus,Area::Gate,i,companion))return;
        }
    }
    void flank(int type,double side,int leads){
        // Enter from the dry shoulders of the valley. The newcomers have
        // to hear the fight or find it themselves. Keep the swim lane clear.
        for(int i=0;i<360;++i){
            const double angle=rng.range(-.6,.27);
            const V off=dir(angle)*rng.range(37.,i<128?45.:53.);
            const V p=lake::gate+V{side*off.x,off.y};
            if(accepts(type,p,leads,-1,Area::Gate,i))return;
        }
    }
    void group(V hint,int item,std::initializer_list<int> types,bool first=false){
        const bool prospect=item==Jade&&!first&&types.size()==1;
        const auto area=first?Area::Trail:prospect?Area::Prospect:Area::Valley;
        const int index=anchor(hint,item,first?13.:49.);
        const V centre=index>=0?g.nodes[index].p:hint;
        const int start=int(sites.size());
        double angle=rng.range(-Pi,Pi);
        for(int type:types){
            // A resource near a cove can put almost the whole ring in
            // water. Only then try the wider original valley, retaining
            // dry feet, visible exits and the minimum separation.
            for(int i=0;i<320;++i){
                const double bearing=angle+i*2.399963;
                const double inner=prospect&&i>=64?(i>=144?3.:3.6):5.6;
                const double span=prospect&&i>=64?(i>=144?5.:8.5):i<64?12.5:i<108?19.:i<144?31.:47.;
                V p=(i<144||prospect?centre:hint)+dir(bearing)*rng.range(inner,span);
                if(accepts(type,p,start,index,area,i)){
                    angle=bearing+Tau/types.size()+rng.range(-.22,.22);
                    break;
                }
            }
        }
    }
};
}
std::vector<HuntSite> spawn(const Trip& g,uint32_t seed){
    if(!g.terrain||g.nodes.empty()||g.nodes.front().kind!=Kind::Altar)return {};
    Habitat h(g,seed);
    // The first fruit, silk and iron are on the protected side of the bend.
    // A second encounter lies beyond the ford, out of the initial clearing.
    h.group(glade(4.5),Jade,{HJack},true);
    h.group({27.,10.},Thread,{HHeart,HWolf},true);
    h.group({56.,11.},Iron,{HWolf},true);
    // Both contenders require a separate catalyst. They start on opposite
    // flanks, outside each other's sight range but in reach of the entrance.
    const bool windNorth=h.rng.choose(2)!=0;
    const int leads=int(h.sites.size());
    h.guard(windNorth?HWind:HKing,1.);h.guard(windNorth?HKing:HWind,-1.);
    h.guard(windNorth?HWolf:HJack,1.,leads);h.guard(windNorth?HJack:HWolf,-1.,leads+1);
    // Independent prospects on the mainland, followed by the busier
    // outcrops, the river and the valley resources.
    h.group({-147.,42.},Jade,{HWolf});
    h.group({-275.,137.},Jade,{HQueen});
    h.group({-160.,-240.},Jade,{HWolf});
    h.group({52.,-90.},Jade,{HQueen});
    h.group({126.,-263.},Jade,{HWolf});
    h.group({282.,132.},Jade,{HQueen});
    h.group({-131.,-129.},Jade,{HQueen,HWolf});
    h.group({-240.,-73.},Jade,{HWolf,HQueen});
    h.group({116.,-153.},Jade,{HWolf,HWolf,HQueen});
    h.group({246.,-85.},Jade,{HWolf,HQueen});
    h.group({-228.,222.},Iron,{HHeart,HWolf});
    h.group({257.,32.},Thread,{HJack,HHeart});
    h.group({-13.,-267.},Iron,{HHeart,HJack});
    h.group({-309.,90.},Thread,{HJack});
    h.group({182.,264.},Thread,{HHeart,HWolf});
    // Append after all original sites so the mainland keeps the same
    // resource rolls, random streams and initial decision offsets.
    h.flank(windNorth?HWolf:HQueen,1.,leads);
    h.flank(windNorth?HQueen:HWolf,-1.,leads);
    return h.sites;
}
}
