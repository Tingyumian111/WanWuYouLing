#include "Contacts.h"
#include "Scree.h"

namespace valley {
namespace {
// Local metre coordinates, before the authored nonuniform instance scale.
// The data is shared by all props, including the much larger outer forest.
struct Point {
    double x,y,z;
    double at(int i)const{return i==0 ? x : i==1 ? y : z;}
};
struct RawSurface {
    const char* const* data;
    int vertices,faces;
    Point base,step;
};
struct Limb {int16_t ax,ay,bx,by,lo,hi,r;};
struct Crown {const Limb* part;int count;double span;};
#include "../../../BuildKit/Tools/Contacts/GroundMeshes.inl"
#include "../../../BuildKit/Tools/Contacts/Branches.inl"

int solidId(const Prop& a){
    // Keep this dispatch in step with Glen::plant.
    switch(a.kind){
    case Form::Crag:return a.shape==-2 ? 4 : int(std::abs(a.yaw*87.4+a.pos.x*14.3))%4;
    case Form::Stone:return a.sx>1.48 ? std::abs(a.shape)%4 : 5+std::abs(a.shape)%6;
    case Form::Stump:return a.shape ? 12 : 11;
    case Form::Timber:return 13;
    default:return -1;
    }
}
const Crown* woody(const Prop& a){
    if(a.kind==Form::Fir)return trunks+std::clamp(a.shape,0,5);
    if(a.kind==Form::Elm)return trunks+(a.shape>=6 && a.shape<=9 ? a.shape+1 : 6);
    return nullptr;
}
struct Face {uint16_t a,b,c;};
struct Node {
    Point lo{1.e6,1.e6,1.e6},hi{-1.e6,-1.e6,-1.e6};
    int begin=0,count=0,next=0;
    void add(Point p){
        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    }
};
struct Surface {
    std::vector<Node> nodes;
    std::vector<Face> faces;
    std::vector<Point> pts;
    std::vector<Point> bottom;
    std::vector<Point> rim;
    int build(int from,int n){
        int self=int(nodes.size());nodes.emplace_back();
        Node node;
        for(int i=from;i<from+n;++i){
            const auto& t=faces[i];
            node.add(pts[t.a]);node.add(pts[t.b]);node.add(pts[t.c]);
        }
        if(n<=7){node.begin=from;node.count=n;}
        else{
            double x=node.hi.x-node.lo.x,y=node.hi.y-node.lo.y,z=node.hi.z-node.lo.z;
            int axis=x>=y&&x>=z?0:y>=z?1:2;
            auto it=faces.begin()+from;
            // Visit the upper part first so the ray can prune lower surfaces.
            auto centre=[this,axis](const Face& f){
                return pts[f.a].at(axis)+pts[f.b].at(axis)+pts[f.c].at(axis);
            };
            std::nth_element(it,it+n/2,it+n,[&](const Face& a,const Face& b){return centre(a)>centre(b);});
            build(from,n/2);
            build(from+n/2,n-n/2);
        }
        // Depth-first escape link. No per-query stack or dynamic allocation.
        node.next=int(nodes.size());nodes[self]=node;return self;
    }
    void unpack(int id){
        const auto& raw=solids[id];
        int cursor=0;
        auto digit=[&](){
            const int k=cursor++;
            const char c=raw.data[k/720][k%720];
            return c>='a'?c-'a'+26:c>='A'?c-'A':c>='0'?c-'0'+52:c=='+'?62:63;
        };
        auto get=[&](){
            int value=0,shift=0;
            for(;;){
                int symbol=digit();
                value|=(symbol&31)<<shift;
                if(symbol<32)return value;
                shift+=5;
            }
        };
        auto coord=[&](int& prev){
            int n=get();
            prev+=(n&1)?-(n+1)/2:n/2;
            return prev;
        };
        pts.resize(raw.vertices);
        int x0=0,y0=0,z0=0;
        for(auto& p:pts){
            p={raw.base.x+raw.step.x*coord(x0),raw.base.y+raw.step.y*coord(y0),
               raw.base.z+raw.step.z*coord(z0)};
        }
        if(id<4){
            // Retain the outside vertices at several levels in the unscaled
            // scan. A pitch or roll can expose a different part of the rim.
            static constexpr int bands=10,angular=68;
            std::array<double,bands*angular> length{};
            std::array<Point,bands*angular> sample{};
            for(auto q:pts){
                const int k=std::min(angular-1,int(angular*(std::atan2(q.y,q.x)/Tau+.5)));
                const int row=std::clamp(int(q.z*bands),0,bands-1);
                const int key=row*angular+std::max(k,0);
                double d=q.x*q.x+q.y*q.y;
                if(d>length[key]){length[key]=d;sample[key]=q;}
            }
            for(int i=0;i<bands*angular;++i)if(length[i]>.005)rim.push_back(sample[i]);
        }
        int next=0;
        auto vertex=[&](){
            const int back=get(),id0=next-back;
            if(!back)++next;
            return uint16_t(id0);
        };
        faces.reserve(raw.faces);
        for(int i=0;i<raw.faces;++i){
            const Face t{vertex(),vertex(),vertex()};
            faces.push_back(t);
        }
        nodes.reserve(raw.faces/2);build(0,raw.faces);

        // Sparse underside contact patches, independent of texture seams
        // and of how many triangles the scan concentrated on each patch.
        const auto& box=nodes[0];
        const int nx=id==13?24:10, ny=id==13?4:8;
        std::array<Point,96> samples{};
        for(auto& p:samples)p.z=1.e6;
        for(auto p:pts){
            const int x=std::clamp(int((p.x-box.lo.x)*nx/(box.hi.x-box.lo.x)),0,nx-1);
            const int y=std::clamp(int((p.y-box.lo.y)*ny/(box.hi.y-box.lo.y)),0,ny-1);
            auto& at=samples[y*nx+x];
            if(p.z<at.z)at=p;
        }
        double limit=blend(box.lo.z,box.hi.z,id==13?.50:id>=11?.23:.30);
        for(auto p:samples)if(p.z<=limit)bottom.push_back(p);
    }
};
const Surface& solid(int id){
    static const auto tables=[]{
        std::array<Surface,14> all;
        for(int i=0;i<14;++i)all[i].unpack(i);
        return all;
    }();
    return tables[id];
}
double quickSpan(const Prop& a,int id){
    // Conservative even for tilted instances. Reject the rest of the
    // spatial bin before looking up the terrain gradient or doing trig.
    double x=.51,y=.51,z=1.01;
    if(id==12){x=2.08;y=1.36;z=1.53;}
    if(id==13){x=1.54;y=.15;z=.31;}
    double tilt=id==4?0.:a.kind==Form::Crag?.125:id>=11?.76:.47;
    return std::sqrt(sq(a.sx*x)+sq(a.sy*y))+tilt*a.sz*z;
}
struct Frame {
    double cp,sp,cr,sr;
    V yaw;
    const Prop& prop;
    // Match UE's FRotator exactly: scale, roll (-X), pitch (-Y), yaw (+Z).
    // Collision lives in the yaw-aligned frame to keep the math compact.
    Frame(const Basin& w,const Prop& a):yaw(dir(a.yaw)),prop(a){
        auto angle=contactTilt(w,a);
        double p=angle.pitch*Pi/180.,r=angle.roll*Pi/180.;
        cp=std::cos(p);sp=std::sin(p);cr=std::cos(r);sr=std::sin(r);
    }
    Point apply(Point p)const{
        double x=p.x*prop.sx,y=p.y*prop.sy,z=p.z*prop.sz;
        double h=cr*z-sr*y;
        return {cp*x-sp*h,cr*y+sr*z,sp*x+cp*h};
    }
    V world(Point q)const{return prop.pos+yaw*q.x+yaw.side()*q.y;}
    V relative(V p)const{
        V d=p-prop.pos;
        return {yaw.dot(d),yaw.side().dot(d)};
    }
};

// World-vertical cylinder projected through a nonuniformly scaled local BVH.
struct Slab {
    double origin,inv,margin;
    Slab(double centre,double direction,double pad):
        origin(centre),inv(std::abs(direction)>1.e-13?1./direction:0.),margin(pad){}
    bool trim(double lo,double hi,double& nearZ,double& farZ)const{
        lo-=origin+margin;hi+=margin-origin;
        if(inv==0.)return lo<=0. && hi>=0.;
        if(inv<0.)std::swap(lo,hi);
        nearZ=std::max(nearZ,lo*inv);farZ=std::min(farZ,hi*inv);
        return nearZ<=farZ;
    }
};
struct Beam {
    Slab x,y,z;
    Beam(const Frame& f,V c,double r):
        x(c.x*f.cp/f.prop.sx,f.sp/f.prop.sx,r*f.cp/f.prop.sx),
        y((c.x*f.sp*f.sr+c.y*f.cr)/f.prop.sy,-f.cp*f.sr/f.prop.sy,
          r*std::sqrt(sq(f.sp*f.sr)+sq(f.cr))/f.prop.sy),
        z((-c.x*f.sp*f.cr+c.y*f.sr)/f.prop.sz,f.cp*f.cr/f.prop.sz,
          r*std::sqrt(sq(f.sp*f.cr)+sq(f.sr))/f.prop.sz){}
    bool enters(const Node& n,double floor)const{
        double far=1.e6;
        return x.trim(n.lo.x,n.hi.x,floor,far)&&y.trim(n.lo.y,n.hi.y,floor,far)
            &&z.trim(n.lo.z,n.hi.z,floor,far);
    }
};
constexpr double none=-1.e5;
struct Range {
    double low=-none,high=none;
    void add(double z){low=std::min(low,z);high=std::max(high,z);}
};
inline double area(V a,V b){return a.x*b.y-a.y*b.x;}
struct ContactPad {
    V centre;
    double r,r2;
    Range hit;
    ContactPad(V c,double radius):centre(c),r(radius),r2(r*r){}
    // Exact extrema of a linear height over triangle intersect disk:
    // included corners, edge/circle crossings and the two tangent points.
    // No spoke gaps, even with a small pad at the edge of a thin log.
    void edge(V a,V b,double h,double k) {
        V d=b-a;
        const double n=d.len2();
        if(n<1.e-21)return;
        const double delta=n*r2-sq(area(a,d));
        if(delta<0.)return;
        const double mid=-a.dot(d),offset=std::sqrt(delta);
        if(mid-offset>=0. && mid-offset<=n)hit.add(blend(h,k,(mid-offset)/n));
        if(mid+offset>=0. && mid+offset<=n)hit.add(blend(h,k,(mid+offset)/n));
    }
    void triangle(Point p,Point q,Point s) {
        V a{p.x-centre.x,p.y-centre.y},b{q.x-centre.x,q.y-centre.y},c{s.x-centre.x,s.y-centre.y};
        if(std::min({a.x,b.x,c.x})>r || std::max({a.x,b.x,c.x})<-r ||
           std::min({a.y,b.y,c.y})>r || std::max({a.y,b.y,c.y})<-r)return;
        V u=b-a,v=c-a;
        const double det=area(u,v);
        auto sample=[&](V x){
            V t=x-a;
            const double m=area(t,v)/det,n=area(u,t)/det;
            if(m>=-1.e-9 && n>=-1.e-9 && m+n<=1.+1.e-9)
                hit.add(p.z+(q.z-p.z)*m+(s.z-p.z)*n);
        };
        if(r<=0.){
            if(std::abs(det)>1.e-15)sample({});
            return;
        }
        const bool i=a.len2()<=r2,j=b.len2()<=r2,k=c.len2()<=r2;
        if(i)hit.add(p.z);
        if(j)hit.add(q.z);
        if(k)hit.add(s.z);
        if(i&&j&&k)return;
        if(!i||!j)edge(a,b,p.z,q.z);
        if(!j||!k)edge(b,c,q.z,s.z);
        if(!k||!i)edge(c,a,s.z,p.z);
        if(std::abs(det)>1.e-15){
            const V g=u.side()*(s.z-p.z)-v.side()*(q.z-p.z);
            if(g.len2()<1.e-25)sample({});
            else{
                V offset=g*(r/std::sqrt(g.len2()));
                sample(offset);sample(-offset);
            }
        }
    }
};
Range probe(const Basin& w,const Prop& a,int id,V p,double pad,bool topOnly,double lo=0.,double hi=0.){
    Frame f(w,a);
    V c=f.relative(p);
    ContactPad disc(c,pad);
    Beam beam(f,c,pad);
    const auto& shape=solid(id);
    const Point z{f.sp*a.sx,-f.cp*f.sr*a.sy,f.cp*f.cr*a.sz};
    auto upper=[&](const Node& n){
        return (z.x>=0.?n.hi.x:n.lo.x)*z.x+(z.y>=0.?n.hi.y:n.lo.y)*z.y+n.hi.z*z.z;
    };
    auto lower=[&](const Node& n){
        return (z.x>=0.?n.lo.x:n.hi.x)*z.x+(z.y>=0.?n.lo.y:n.hi.y)*z.y+n.lo.z*z.z;
    };
    if(upper(shape.nodes.front())<lo || (!topOnly && lower(shape.nodes.front())>hi))return {};
    for(int i=0;i<int(shape.nodes.size());){
        const auto& n=shape.nodes[i];
        // A wide pad on a narrow log can otherwise visit almost the entire
        // underside. This bound uses the actual rotated vertical extent.
        const double minimum=topOnly?std::max(lo,disc.hit.high):(disc.hit.low<=hi?lo:none);
        if(upper(n)<minimum || (!topOnly && disc.hit.high>=lo && lower(n)>hi) ||
            !beam.enters(n,minimum)){i=n.next;continue;}
        ++i;
        for(int j=n.begin;j<n.begin+n.count;++j){
            const auto& t=shape.faces[j];
            disc.triangle(f.apply(shape.pts[t.a]),f.apply(shape.pts[t.b]),f.apply(shape.pts[t.c]));
        }
        if(!topOnly && disc.hit.high>=lo && disc.hit.low<=hi)break;
    }
    return disc.hit;
}

struct Shift {V delta{};double depth=0.;};
bool stem(const Prop& a,const Crown& model,V p,double base,double tall,double radius,Shift* shift){
    V d=p-a.pos;
    if(d.len2()>sq(model.span*std::max(a.sx,a.sy)+radius) || base>a.z+a.sz || base+tall<a.z-.04)return false;
    const V x=dir(a.yaw),y=x.side();
    V local{d.dot(x),d.dot(y)};
    const double sx=a.sx/32768.,sy=a.sy/32768.,sz=a.sz/32768.;
    const double bottom=base-a.z,top=bottom+tall;
    // A flexible side twig may move out of the way of a shoulder, but it
    // should still retract a lens. Keep the spine of thin saplings solid.
    const bool body=shift || tall>=.50;
    const double twig=body?.032:.008;
    bool touched=false;
    for(int i=0;i<model.count;++i){
        const auto& l=model.part[i];
        if(l.lo*sz>top)break;
        if(l.hi*sz<bottom)continue;
        double woodRadius=l.r*(sx+sy)*.5;
        if(woodRadius<twig && l.lo>2450 &&
           std::min(sq(l.ax)+sq(l.ay),sq(l.bx)+sq(l.by))>sq(.035*32768.))continue;
        const double reach=woodRadius+radius;
        V u{l.ax*sx,l.ay*sy},v{l.bx*sx,l.by*sy};
        V edge=v-u,offset=local-u;
        double len2=edge.len2();
        if(len2>1.e-12)offset-=edge*clip(offset.dot(edge)/len2);
        if(offset.len2()>=sq(reach))continue;
        if(!shift)return true;
        double length=offset.len(),depth=reach-length;
        if(depth>shift->depth){
            V normal=length>1.e-7?offset/length:(len2>1.e-12?edge.side().norm():V{1.,0.});
            shift->delta=(x*normal.x+y*normal.y)*(depth+.0015);
            shift->depth=depth;
        }
        touched=true;
    }
    return touched;
}
struct Bed {
    // Datum at which each underside sample first penetrates the ground.
    // Quantiles distribute contact across the footprint, not the pivot.
    std::array<double,96> rests{};
    int count=0;
    double left=none,right=none;
    Bed(const Basin& w,const Prop& a,int id){
        Frame f(w,a);
        for(Point p:solid(id).bottom){
            Point q=f.apply(p);
            double h=w.z(f.world(q))-q.z;
            rests[count++]=h;
            if(p.x<-.95)left=std::max(left,h);
            if(p.x>.95)right=std::max(right,h);
        }
    }
    double level(double q){
        if(count==0)return none;
        auto at=rests.begin()+int((count-1)*q);
        std::nth_element(rests.begin(),at,rests.begin()+count);
        return *at;
    }
};
void extents(const Basin& w,Prop& a,int id){
    Frame f(w,a);
    auto& box=solid(id).nodes.front();
    double rr=0.,top=0.;
    for(int i=0;i<8;++i){
        auto p=f.apply({i&1?box.hi.x:box.lo.x,i&2?box.hi.y:box.lo.y,i&4?box.hi.z:box.lo.z});
        rr=std::max(rr,sq(p.x)+sq(p.y));top=std::max(top,p.z);
    }
    a.high=top+.008;
    a.radius=std::sqrt(rr)+.008;
}
}

bool foundation(const Basin& w,const Prop& a,Apron& shape){
    if((a.kind!=Form::Crag&&a.kind!=Form::Stone)||a.sz<1.43)return false;
    const int id=solidId(a);
    if(id<0||id>3)return false;
    const Frame f(w,a);
    const auto& form=solid(id);
    std::array<Point,outcrops> ledges{};
    std::array<double,outcrops> best{};
    for(auto part:form.rim){
        const auto q=f.apply(part);
        const double x=q.x/a.sx,y=q.y/a.sy;
        const int k=std::clamp(int(outcrops*(std::atan2(y,x)/Tau+.5)),0,outcrops-1);
        const double r=x*x+y*y;
        if(r>best[k]){best[k]=r;ledges[k]=q;}
    }
    if(*std::max_element(best.begin(),best.end())<.001)return false;
    double protruding=0.;
    for(int i=0;i<outcrops;i++){
        auto q=ledges[i];
        if(best[i]<.001){
            int l=(i+outcrops-1)%outcrops,r=(i+1)%outcrops;
            while(best[l]<.001)l=(l+outcrops-1)%outcrops;
            while(best[r]<.001)r=(r+1)%outcrops;
            const double t=(i+.5)/outcrops*Tau-Pi;
            const double radius=std::sqrt(std::min(best[l],best[r]))*.97;
            q={std::cos(t)*a.sx*radius,std::sin(t)*a.sy*radius,.5*(ledges[r].z+ledges[l].z)};
        }
        const V verge=f.world(q);
        const V inward=(a.pos-verge).norm();
        const double top=a.z+q.z;
        const double bottom=std::min(top-.24,w.z(verge)-1.15);
        protruding=std::max(protruding,top-w.z(verge));
        const double seed=scatter(int(a.pos.x*121.),i+int(a.pos.y*17.));
        for(int band=0;band<tiers;band++){
            double f1=band==0?0.:band==1?.26+seed*.09:band==2?.75+seed*.068:1.;
            const double relief=band==0?.035:band==3?.029:.082+.045*scatter(i+band*105,int(top*22.));
            const double h=blend(top,bottom,f1);
            shape[i][band]={verge+inward*relief,h};
        }
    }
    if(protruding<(a.kind==Form::Stone?.86:.46))return false;
    // A chord between neighbouring rim samples can cut across a concavity.
    // Test the true projected silhouette of this scan at the long seams,
    // moving only the two affected spokes. A global inset would leave large
    // gaps behind runners on all the other faces.
    // The correction high on the rim should not follow it down the whole
    // wall. A lower stratum can extend towards a wide foot while staying
    // comfortably inside the upper silhouette seen by the toe.
    std::array<std::array<double,tiers>,outcrops> inset{};
    for(int i=0;i<outcrops;i++){
        const int next=(i+1)%outcrops;
        auto l=shape[i][0],r=shape[next][0];
        if(std::max(l.height,r.height)<std::min(w.z(l.p),w.z(r.p))+.29)continue;
        const double length=(l.p-r.p).len(),rise=std::abs(l.height-r.height);
        if(length<.36&&rise<.42)continue;
        const int n=std::clamp(int(std::ceil(length/.22)),2,11);
        const V leftIn=(a.pos-l.p).norm(),rightIn=(a.pos-r.p).norm();
        double previous=0.395;
        for(int t0=0;t0<tiers&&previous>.001;++t0){
            double retreat=0.;
            for(int j=1;j<n;++j){
                const double t=double(j)/n;
                const V q=l.p+(r.p-l.p)*t;
                const V inward=leftIn*(1.-t)+rightIn*t;
                const double target=blend(shape[i][t0].height,shape[next][t0].height,t)-a.z-0.08;
                while(retreat<previous&&probe(w,a,id,q+inward*retreat,0.,true,target).high<target)
                    retreat+=.041;
            }
            inset[i][t0]=std::max(inset[i][t0],retreat);
            inset[next][t0]=std::max(inset[next][t0],retreat);
            previous=retreat;
        }
    }
    for(int i=0;i<outcrops;i++){
        const V d=a.pos-shape[i][0].p;
        for(int k=0;k<tiers;++k){
            const double correction=inset[i][k]*0.728;
            shape[i][k].p+=d.norm()*std::min(correction,d.len()*.42);
        }
    }
    return true;
}
ContactTilt contactTilt(const Basin& w,const Prop& a){
    const bool crag=a.kind==Form::Crag,stone=a.kind==Form::Stone;
    const bool log=a.kind==Form::Timber,stump=a.kind==Form::Stump;
    if((!crag&&!stone&&!log&&!stump)||(crag&&a.shape==-2))return {};
    // Estimate the slope over the actual footprint. The log's +X end is
    // lower by ~4 cm in source space. Compensate that bias when seating it.
    const bool root=stump&&a.shape!=0;
    const V x=dir(a.yaw),y=x.side();
    const double dx=std::max(.23,a.sx*(log?1.21:root?1.32:.34));
    const double dy=std::max(.23,a.sy*(root?.84:.34));
    const double rise=w.z(a.pos+x*dx)-w.z(a.pos-x*dx)+(log?.04*a.sz:0.);
    const double across=w.z(a.pos+y*dy)-w.z(a.pos-y*dy);
    const double amount=crag?.31:stone?.74:stump&&!root?.54:1.;
    const double limit=crag?5.:stone?19.:stump&&!root?14.:32.;
    const double pitch=clip(amount*std::atan(rise/(2.*dx))*180./Pi,-limit,limit);
    const double roll=clip(-amount*std::atan(across*std::cos(pitch*Pi/180.)/(2.*dy))*180./Pi,-limit,limit);
    return {pitch,roll};
}
void settleWood(const Basin& w,Prop& a){
    if(a.kind!=Form::Stump && a.kind!=Form::Timber)return;
    const int id=solidId(a);
    Bed bed(w,a,id);
    const double ground=w.z(a.pos);
    if(bed.count){
        if(id==13){
            double seat=bed.level(.44)-.014*a.sz;
            if(bed.left>none && bed.right>none)seat=std::min(seat,std::min(bed.left,bed.right)-.012*a.sz);
            a.z=std::min(ground-.036*a.sz,seat);
        }else if(id==12){
            a.z=std::min(ground-.115*a.sz,bed.level(.24)-.046*a.sz);
        }else{
            a.z=std::min(ground-.13*a.sz,bed.level(.34)-.047*a.sz);
        }
    }
    extents(w,a,id);
}
void settleStone(const Basin& w,Prop& a){
    if(a.kind!=Form::Stone && a.kind!=Form::Crag)return;
    int id=solidId(a);
    Bed bed(w,a,id);
    if(bed.count){
        double seat=bed.level(.60)-.055*a.sz;
        a.z=std::min(a.z,std::min(seat,w.z(a.pos)-.09*a.sz));
    }
    extents(w,a,id);
}
double contactSpan(const Basin&,const Prop& a){
    if(auto tree=woody(a))return tree->span*std::max(a.sx,a.sy);
    const int id=solidId(a);
    if(id>=0)return quickSpan(a,id);
    return a.kind==Form::Hedge?std::max(a.sx,a.sy):a.radius;
}
double rockFloor(const Basin& w,V p,double pad){
    double best=none;
    pad=std::max(0.,pad);
    const int lo=w.index(p-V{pad,pad}),hi=w.index(p+V{pad,pad});
    for(int i=lo/Basin::Bins;i<=hi/Basin::Bins;++i)for(int j=lo%Basin::Bins;j<=hi%Basin::Bins;++j){
        for(int index:w.cells[i*Basin::Bins+j]){
            const auto& a=w.prop[index];
            const int id=solidId(a);
            if(id<0 || (p-a.pos).len2()>sq(quickSpan(a,id)+pad))continue;
            Range z=probe(w,a,id,p,pad,true,best==none?none:best-a.z);
            if(z.high>none)best=std::max(best,a.z+z.high);
        }
    }
    return best;
}
bool propBlocked(const Basin& w,const Prop& a,V p,double base,double tall,double r){
    if(auto tree=woody(a))return stem(a,*tree,p,base,tall,r,nullptr);
    const int id=solidId(a);
    if(id<0)return a.kind!=Form::Hedge && a.radius>0. && base<a.z+a.high &&
        base+tall>a.z && (p-a.pos).len2()<sq(a.radius+r);
    if((p-a.pos).len2()>sq(quickSpan(a,id)+r))return false;
    const double bottom=base-a.z,top=bottom+tall;
    const auto range=probe(w,a,id,p,r,false,bottom,top);
    return range.high>=bottom && range.low<=top;
}
void slideTrunks(const Basin& w,V& p,double foot,double r){
    // Resolve the deepest overlapping section first. Do not block on
    // walkable solids: Journey decides step/vault limits using rockFloor.
    for(int pass=0;pass<8;++pass){
        Shift slide;
        const int lo=w.index(p-V{r,r}),hi=w.index(p+V{r,r});
        for(int i=lo/Basin::Bins;i<=hi/Basin::Bins;++i)for(int j=lo%Basin::Bins;j<=hi%Basin::Bins;++j)
            for(int index:w.cells[i*Basin::Bins+j]){
                const auto& a=w.prop[index];
                if(auto tree=woody(a))stem(a,*tree,p,foot+.06,1.62,r,&slide);
            }
        if(slide.depth<=0.)return;
        p+=slide.delta;
    }
}
}
