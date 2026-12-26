#include "Basin.h"
#include "Hollow.h"
#include "Lake.h"
#include "Contacts.h"
#include "Waymarks.h"
namespace valley {
double noise(double x,double y){
    int i=int(std::floor(x)),j=int(std::floor(y));
    const double a=ease(x-i),b=ease(y-j);
    return blend(blend(scatter(i,j),scatter(i+1,j),a),blend(scatter(i,j+1),scatter(i+1,j+1),a),b);
}
double fbm(double x,double y,int octaves){
    double s=0,a=.55;
    for(int k=0;k<octaves;k++){
        s+=noise(x,y)*a;
        const double nx=x*1.656-y*1.225+57.45;
        y=x*1.225+y*1.656-3.43;x=nx;
        a*=.52;
    }
    return s;
}
Zone Basin::zone(V p)const{
    if(p.len()<46)return Spires;
    if(p.x>142 && p.y>-92 && p.y<194)return Spring;
    if(p.y<-83&&p.x>-119&&p.x<171)return West;
    if((p-V{-188,153}).len()<105)return Orchard;
    if(p.x<-80&&p.y<65)return Pines;
    if(std::abs(p.y-riverY(p.x))<53.)return Ford;
    if(p.y>139.)return Meadow;
    return p.x>60?Shale:Meadow;
}
double Basin::z(V p)const{
    double x=clip(p.x,-R,R-.001),y=clip(p.y,-R,R-.001);
    int i=int(std::floor(x)),j=int(std::floor(y));x-=i;y-=j;
    double a=at(i,j).h,b=at(i+1,j).h,c=at(i,j+1).h,d=at(i+1,j+1).h;
    return x>=y?a+(b-a)*x+(d-b)*y:a+(d-c)*x+(c-a)*y;
}
V Basin::gradient(V p,double delta)const{
    return V{z(p+V{delta,0})-z(p-V{delta,0}),z(p+V{0,delta})-z(p-V{0,delta})}*(.5/delta);
}
double Basin::wet(V p)const{
    if(!preparing&&lake::shore(p)>-2.)return std::max(0.,lake::water-z(p));
    if(std::abs(p.y-riverY(p.x))>width(p.x)+FloodMargin)return 0;
    return std::max(0.,pool(p.x)-z(p));
}
void Basin::road(std::initializer_list<V> knots,double size){
    auto& roadLine=roads.emplace_back();const int n=int(knots.size());
    auto point=[&](int k){return knots.begin()[std::clamp(k,0,n-1)];};
    for(int i=0;i<n-1;i++){
        V a=point(i-1),b=point(i),c=point(i+1),d=point(i+2);
        int count=int((c-b).len()*1.8)+1;
        for(int j=0;j<count;j++){
            double f=double(j)/count;
            V p=b+((c-a)+(a*2.-b*5.+c*4.-d)*f+(-a+b*3.-c*3.+d)*(f*f))*(.5*f);
            if(j%7==0)roadLine.push_back(p);
            const double breadth=size*(1.+.16*noise(p.x*.13,p.y*.13));
            int l=int(breadth+3);
            for(int u=int(p.x)-l;u<=int(p.x)+l;++u)for(int v=int(p.y)-l;v<=int(p.y)+l;++v){
                if(std::abs(u)>=R||std::abs(v)>=R)continue;
                double dist=std::sqrt(sq(p.x-u)+sq(p.y-v));
                float value=float(1-smooth(.45*breadth,1.48*breadth,dist));
                auto& t=at(u,v);t.path=std::max(value,t.path);
            }
        }
    }
    roadLine.push_back(point(n-1));
}
void Basin::land(){
    grid.assign(N*N,Soil{});roads.clear();
    for(int i=-160;i<=160;++i){
        const double x=i,river=riverY(x),half=width(x),trail=towpath(x),cs=std::cos(trackBearing(x)),sea=pool(x);
        for(int j=-160;j<=160;++j){
            double y=j;
            Soil& t=at(i,j);V p{x,y};
            double main=fbm(x*.042+24,y*.046-2,4),local=fbm(x*.114-1,y*.144,3),grain=fbm(x*.44,y*.44,2);
            double walk=std::abs((y-trail)*cs);
            double edge=std::abs(y-river)-half +.76*local+.25*grain;
            double ford=bell((x+5.)/6.7);
            double cut=blend(.97,.105,ford);
            double incline=std::max(0.,edge);
            double walls=smooth(3.,32.,incline);
            double ridge=.53+.54*main+.28*std::sin(y*.16+x*.037);
            double path=smooth(1.51,.35,walk-.28*local-.12*grain);
            double chute=7.*mound(p,-38.,-13.,11.,7.)+5.*mound(p,-63.,12.,17.,18.)+5.*mound(p,11.,-19.,13.,8.)
                          +8.*mound(p,34.,24.,18.,9.)+12.*mound(p,56.,-15.,16.,14.);
            double bench=std::min(incline,6.)*.274+2.6*bell((x+61.)/10.)*smooth(0.,4.,edge)+.4*std::sin(x*.192)*smooth(1.,4.,edge);
            double height=sea+edge*.132+.18*smooth(-.31,2.,edge)+.20*local+.053*grain;
            if(edge<0)height=sea-std::min(1.,-edge*.766)*cut+.09*grain+.14*local;
            else{
                double peak=std::max(0.,incline-7.)*(.19+.57*walls)*(.47+ridge)+5.7*main+1.42*local;
                double rise=blend(.13*edge,bench,smooth(0.,3.5,edge)) +.115*local+.16*main;
                height=sea+rise+(1.-path*.87)*(.092*grain+.47*local+.23*main)*smooth(0.,3.,edge)
                     +smooth(1.,6.,walk)*smooth(.2,6.,incline)*(chute+walls*std::max(-.33,peak));
            }
            // A compacted shelf cut across the hillslope. Leave the original riverbed at the ford.
            const double centerEdge=std::abs(trail-river)-half;
            const double deck=sea+.12+.21*std::min(6.,std::max(.0,centerEdge))
                              +1.87*bell((x+62.)/9.)+.139*std::sin(x*.21)+.037*grain;
            height=blend(height,deck,(1.-smooth(1.03,2.96,walk))*smooth(.32,2.82,centerEdge)*smooth(-.08,.97,edge));
            height+=smooth(70.,137.,std::max(std::abs(x),std::abs(y)))*std::max(4.,26.+main*27.);
            if(edge<0.)height-=.51*smooth(-.06,-1.13,edge)*smooth(41.,44.,x)*smooth(58.,55.,x);
            t.h=float(height);
            t.patch=float(clip(.76+.64*main+.58*local-.54*smooth(3.,.5,edge)));
            t.path=float(path);
        }
    }
}
double Basin::floor(V p,double pad)const{
    const double bed=wayFloor(*this,p,z(p));
    if(preparing)return bed;
    return std::max(bed,rockFloor(*this,p,pad));
}
void Basin::plant(Prop tree){
    if(tree.kind==Form::Marker||tree.kind==Form::Post)return;
    if(!preparing){
        if(planting&&lake::bare(tree.pos,std::max(1.,tree.radius)))return;
        settleWood(*this,tree);settleStone(*this,tree);
    }
    V p=tree.pos;double span=preparing?tree.radius:std::max(tree.radius,contactSpan(*this,tree));
    // Keep the last step traversable, including the overhang of boulders
    // and roots just outside the contour. Low vegetation can still grow.
    if(!preparing&&span>.09&&tree.kind!=Form::Hedge&&std::abs(border(p))<span+1.05)return;
    const int id=int(prop.size());prop.push_back(tree);
    if(tree.kind==Form::Hedge)span=std::max(span,tree.sx);
    int lo=index(p-V{span,span}),hi=index(p+V{span,span});
    for(int i=lo/Bins;i<=hi/Bins;i++)for(int j=lo%Bins;j<=hi%Bins;j++)cells[i*Bins+j].push_back(id);
    if(preparing)return;
    double shade=tree.kind==Form::Fir||tree.kind==Form::Elm?std::max(3.1,tree.sz*.22):tree.kind==Form::Hedge?1.6:std::max(.7,tree.radius*1.97);
    for(int a=int(p.x-shade-1);a<=p.x+shade;++a)for(int b=int(p.y-shade-1);b<=p.y+shade;++b){
        if(std::abs(a)>=R||std::abs(b)>=R)continue;
        double k=clip(1-std::sqrt(sq(p.x-a)+sq(p.y-b))/shade);
        auto& soil=at(a,b);
        soil.shade=float(std::max(.31,soil.shade*(1.-.64*k*k)));
    }
}
double Basin::cover(V p)const{
    double coverHeight=0;
    for(int idx:cells[index(p)]){
        auto& a=prop[idx];
        if(a.kind!=Form::Hedge)continue;
        coverHeight=std::max(coverHeight,a.sz*(1.-smooth(.21,.74,(p-a.pos).len()/a.sx)));
    }return coverHeight;
}
bool Basin::blocked(V p,double base,double tall,double r,bool foliage)const{
    if(!preparing&&wayBlocked(*this,p,base,tall,r))return true;
    int lo=index(p-V{r,r}),hi=index(p+V{r,r});
    for(int i=lo/Bins;i<=hi/Bins;i++)for(int j=lo%Bins;j<=hi%Bins;j++)for(int idx:cells[i*Bins+j]){
        const auto& t=prop[idx];
        if(t.kind==Form::Hedge){
            if(foliage&&base<t.z+t.sz*.87&&(p-t.pos).len2()<sq(t.sx*.56+r))return true;
        }else if(preparing){
            if(t.radius>0&&base<t.z+t.high&&base+tall>t.z-.3&&(p-t.pos).len2()<sq(t.radius+r))return true;
        }else if(propBlocked(*this,t,p,base,tall,r))return true;
    }
    return false;
}
bool Basin::visible(V a,double eye,V b,double top,bool foliage)const{
    int steps=int(std::ceil((a-b).len()/.24));
    for(int i=1;i<steps;++i){
        double t=double(i)/steps;V p=a+(b-a)*t;double h=blend(eye,top,t);
        if(floor(p)>h||blocked(p,h,.035,.025,foliage&&i>4))return false;
    }
    return true;
}
void Basin::slide(V& p,double height,double r)const{
    slideTrunks(*this,p,height,r);
    waySlide(*this,p,height,r);
}
void Basin::generate(){
    prop.clear();for(auto& v:cells)v.clear();
    // Reuse the near-bank composition and seed. Only bind contacts once every
    // property has a final placement including the glade's cut and fill.
    preparing=true;
    land();grove();upperTrail();
    std::vector<Prop> core=std::move(prop);prop.clear();prop.reserve(62000);
    for(auto& a:core)a.z-=z(a.pos);
    for(auto& v:cells)v.clear();
    highlands();trails();caldera();
    preparing=false;planting=true;
    for(auto a:core){
        const V p=a.pos;
        double fade=std::max(smooth(70.,100.,std::abs(p.x)),smooth(46.,74.,std::abs(p.y)));
        if(fade>0.&&fade>.5+.5*scatter(int(p.x*21),int(p.y*18)))continue;
        const bool stone=a.kind==Form::Crag||a.kind==Form::Stone;
        bool wood=a.kind==Form::Timber||a.kind==Form::Stump;
        const double room=stone?1.15+.55*std::max(a.sx,a.sy):wood?2.24:1.76+a.radius;
        if(roadGap(p)<room&&trailDist(p)>room)continue;
        if(wood&&a.shape==1)a.sx=a.sy=a.sz=clip(a.sx*.352,.32,.63);
        if(wood&&a.kind==Form::Timber)a.sx=a.sy=a.sz=std::min(1.23,a.sx);
        if(wood&&trailDist(p)<1.19+1.72*a.sx)continue;
        a.z+=z(a.pos);plant(a);
    }
    highForest();
    // Local stands and overlapping rock ribs on the steep island. Keep the
    // crest, mouth and two open lines on the flanks free for running.
    planting=false;
    Random stone{9370451};
    for(int j=0;j<53;++j){
        double a=stone.range(0.,Tau);
        for(int k=0;k<6;++k){
            V p=lake::centre+dir(a+stone.range(-.043,.043))*(12.+k*7.52+stone.range(-2.,2.));
            if((p-lake::vent).len()<8.6||(std::abs(p.x)<8.3&&p.y<183.)||std::abs(p.y-183.)<6.4||
                (p.y>183.&&std::abs(p.x)<5.8))continue;
            const double w=stone.range(3.8,9.1),d=stone.range(3.6,6.8),h=stone.range(5.,12.);
            const double yaw=a+stone.range(-.39,.39);
            plant({p,z(p)-h*.43,yaw,w,d,h,Form::Crag,-1,std::min(.44*w,.46*d),h*.87});
        }
    }
    for(int j=0;j<450;++j){
        V p=lake::centre+stone.disc(62.);
        if((p-lake::vent).len()<9.||std::abs(p.x)<7.||std::abs(p.y-183.)<5.||
            gradient(p).len()>1.53||blocked(p,z(p)+.21,2.1,1.16))continue;
        const double h=stone.range(3.13,13.4);
        plant({p,z(p)-.44,stone.range(0.,Tau),h*.79,h*.87,h,Form::Fir,stone.choose(3),h*.016,h*.89});
    }
}
}
