#include "Hollow.h"
#include "Waymarks.h"

namespace valley {
namespace {
struct Survey {
    V p;
    double base=0.,level=0.,reach=0.;
};
struct Grade {
    float target=0,weight=0,reach=0;
};
static V bank(double x,double side){
    return V{x,riverY(x)+std::copysign(width(x),side)+side};
}
static void catmull(std::vector<V>& samples,std::initializer_list<V> route){
    const int n=int(route.size());
    auto knot=[&](int k){return route.begin()[std::clamp(k,0,n-1)];};
    for(int i=0;i<n-1;i++){
        V a=knot(i-1),b=knot(i),c=knot(i+1),d=knot(i+2);
        V l=(c-a).norm()*std::min((c-b).len(),.5*(c-a).len());
        V r=(d-b).norm()*std::min((c-b).len(),.5*(d-b).len());
        const int count=std::max(1,int(std::ceil((c-b).len()*1.34)));
        for(int j=0;j<count;j++){
            double t=double(j)/count;
            samples.push_back(b+(c-b)*ease(t)+(l*(1.-t)-r*t)*(t*(1.-t)));
        }
    }
    samples.emplace_back(knot(n-1));
}
}

double Basin::roadGap(V p)const{
    double x=clip(p.x,-R,R-.001),y=clip(p.y,-R,R-.001);
    int i=int(std::floor(x)),j=int(std::floor(y));x-=i;y-=j;
    return blend(blend(at(i,j).gap,at(i+1,j).gap,x),blend(at(i,j+1).gap,at(i+1,j+1).gap,x),y);
}

void Basin::trails(){
    // A compact, signed-distance-like mask for roadsides, plus a weighted target
    // height. All branches contribute before cutting the ground, so no last road
    // wins at a junction. Keep the existing river walk and its glade intact.
    roads.clear();
    std::vector<Grade> work(grid.size());
    auto cut=[&](double radius,const std::vector<V>& samples){
        std::vector<Survey> line;
        line.reserve(samples.size());
        auto& saved=roads.emplace_back();
        for(V p:samples){
            double h=z(p);
            if(crossing(p))h=wayFloor(*this,p,h);
            line.push_back({p,h,h,1.});
            if(saved.empty()||(saved.back()-p).len2()>=sq(2.35))saved.push_back(p);
        }
        if((saved.back()-samples.back()).len2()>.04)saved.push_back(samples.back());
        const int last=int(line.size())-1;
        if(radius>0.){
            // Soften each longitudinal section before carving into the hill.
            for(int i=0;i<=last;++i){
                auto& s=line[i];double coarse=0.,sum=0.;
                for(int j=std::max(0,i-21);j<=std::min(last,i+21);++j){
                    const double d=(line[j].p-s.p).len2();
                    double k=std::exp(-d/57.);
                    coarse+=line[j].base*k;sum+=k;
                }
                s.level=blend(s.base,coarse/sum,smooth(.7,7.4,bankDist(s.p)));
                if(wayClear(s.p,1.))s.level=s.base;
            }
            // Relax abrupt stair steps along unpaved passes. Real ridges remain
            // steep on either side, and may be crossed out of trail at will.
            for(int turn=0;turn<3;turn++){
                for(int j=0;j<2;++j)for(int i=1;i<=last;++i){
                    auto& b=line[j?last-i:i];auto& a=line[j?last-i+1:i-1];
                    if(wayClear(b.p,.2)||bankDist(b.p)<.22)continue;
                    const double allowed=(b.p-a.p).len()*(radius>1.?.46:.57);
                    const double diff=b.level-a.level;
                    if(std::abs(diff)>allowed)b.level-=.74*(diff-std::copysign(allowed,diff));
                }
            }
        }
        for(int i=1;i<=last;i++){
            const auto& a=line[i-1];const auto& b=line[i];V d=b.p-a.p;
            if(d.len2()<.00001)continue;
            const int r=19;
            for(int x=int(a.p.x)-r;x<=int(a.p.x)+r;++x)for(int y=int(a.p.y)-r;y<=int(a.p.y)+r;++y){
                if(std::abs(x)>=R||std::abs(y)>=R)continue;
                V v{double(x)-a.p.x,double(y)-a.p.y};
                double t=clip(v.dot(d)/d.len2());
                const double dist=(v-d*t).len();
                auto& soil=at(x,y);
                soil.gap=float(std::min(dist,double(soil.gap)));
                if(radius<=0.||dist>11.6)continue;
                auto& g=work[(y+R)*N+x+R];
                const double breadth=radius*(.98+.162*noise(.092*x,.101*y));
                if(dist<2.6){
                    const double grain=noise(.44*x,.48*y);
                    float exposed=float((1.-smooth(.28*breadth,1.46*breadth,dist+.21*grain))*
                        (.84+.13*noise(.198*x+71.,.29*y)+.064*grain));
                    soil.path=std::max(soil.path,exposed);
                }
                const double target=blend(a.level,b.level,t);
                const double bank=std::min(11.6,5.4+std::abs(target-soil.h)*.81);
                const double earth=1.-smooth(1.37,bank,dist);
                if(earth>0.){
                    double weight=earth/(.45+dist*dist);
                    g.target+=float(target*weight);
                    g.weight+=float(weight);
                    g.reach=std::max(g.reach,float(earth));
                }
            }
        }
    };
    auto path=[&](double widthM,std::initializer_list<V> knots){
        std::vector<V> samples;catmull(samples,knots);cut(widthM,samples);
    };
    std::vector<V> tow,spur;
    for(int i=-130;i<=137;++i)tow.push_back(walkline(i*.5));
    for(int i=0;i<=96;++i)spur.push_back(glade(.125*i));
    cut(0.,tow);cut(0.,spur);
    // Southern loop. The west ascent, the old post road and the lower reed marsh
    // all meet at the timber bridge. Three additional informal fords have no bridge.
    const V south{-145.,-39.5},east{-145.,-8.},marsh=bank(-235.,-4.6);
    const V southPass{-158.,-152.},field{-166.,168.},view{50.,-223.};
    path(1.13,{walkline(-63.),walkline(-72.),bank(-85.,-4.),bank(-97.,-3.3),bank(-110.,-4.),bank(-122.,-5.7),bank(-135.,-4.),south});
    path(1.34,{south,{-145.,-35.},{-145.,-13.},east});
    path(1.24,{east,{-149.,10.},{-158.,26.},{-157.,47.},{-143.,69.},{-142.,87.},{-150.,104.},{-149.,132.},{-160.,151.},field});
    path(1.05,{east,bank(-123.,5.4),bank(-100.,5.6),bank(-82.,6.8),bank(-65.,5.6),bank(-50.,5.2),bank(-34.,4.3),bank(-24.,4.1),walkline(-9.)});
    path(1.21,{south,{-137.,-55.},{-149.,-78.},{-146.,-97.},{-156.,-110.},{-169.,-118.},{-176.,-142.},{-168.,-152.},southPass});
    path(1.08,{south,bank(-165.,-5.3),bank(-178.,-4.5),bank(-195.,-7.2),bank(-212.,-5.4),marsh,
            bank(-251.,-5.1),bank(-274.,-3.8),bank(-292.,-6.3),bank(-316.,-3.6),bank(-337.,-5.8),
            bank(-352.,-4.2),bank(-368.,-3.8)});
    path(.86,{bank(-368.,-3.8),bank(-368.,4.),bank(-353.,5.4),bank(-335.,4.8),bank(-314.,7.5),bank(-290.,4.6),
            bank(-259.,5.4),bank(-235.,4.7),bank(-213.,3.8),bank(-191.,4.5),bank(-178.,4.8),bank(-160.,3.5),east});
    path(.81,{marsh,bank(-235.,4.7),{-254.,11.},{-250.,38.},{-269.,63.},{-269.,88.},
            {-252.,113.},{-251.,150.},{-237.,169.},{-212.,176.},{-190.,166.},field});
    path(.76,{marsh,{-247.,-68.},{-263.,-95.},{-245.,-115.},{-241.,-138.},{-222.,-156.},{-195.,-146.},{-176.,-142.}});
    // Windward saddle. The switchback keeps the long way gentle while leaving
    // the outcrops and the exposed last pitch straight up to the player.
    const V westFork{-81.,-111.},pass{94.,-156.},pine{143.,-71.};
    path(1.04,{southPass,{-144.,-152.},{-124.,-154.},{-106.,-134.},westFork,{-62.,-119.},{-38.,-145.},
            {-53.,-166.},{-32.,-193.},{-9.,-185.},{11.,-199.},{-4.,-223.},{13.,-246.},{38.,-245.},{50.,-234.},view});
    path(.96,{westFork,{-72.,-83.},{-57.,-67.},{-30.,-64.},{-14.,-54.},{-17.,-41.},glade(5.7)});
    path(.73,{westFork,{-105.,-95.},{-109.,-72.},{-96.,-58.},bank(-100.,-4.4),bank(-100.,5.6)});
    path(1.09,{view,{50.,-209.},{74.,-201.},{87.,-179.},{67.,-166.},pass,{116.,-128.},{102.,-103.},
        {108.,-83.},pine,{150.,-48.},{166.,-30.},{160.,-4.},{174.,18.},{175.,39.}});
    path(.82,{{-14.,-54.},{12.,-72.},{35.,-75.},{62.,-67.},{73.,-90.},{102.,-103.}});
    path(.77,{pass,{122.,-179.},{128.,-204.},{150.,-222.},{173.,-229.},{174.,-249.},
            {157.,-267.},{130.,-281.},{91.,-280.},{69.,-262.},{38.,-245.}});
    // The lakes can be reached by either bank, the eastern tower trail or the
    // steeper tributary on the west. The north neck is a wading route.
    const V north{175.,39.},northEast{175.,77.},tower{191.,141.};
    path(1.18,{walkline(66.),walkline(75.),bank(88.,4.1),bank(93.,5.3),bank(107.,4.2),bank(118.,4.7),bank(127.,4.5),
            bank(143.,5.6),bank(159.,5.6),northEast});
    path(.84,{walkline(-9.),bank(1.,-4.3),bank(14.,-3.6),bank(26.,-6.1),bank(41.,-4.1),
            bank(53.,-4.2),bank(68.,-5.),bank(81.,-5.3),bank(93.,-5.8),bank(108.,-7.8),bank(125.,-7.),
            bank(146.,-6.),bank(162.,-5.8),north});
    path(.79,{bank(93.,5.3),bank(93.,-5.8),{100.,-35.},{119.,-48.},pine});
    path(1.21,{north,{175.,44.},{175.,72.},northEast});
    path(1.12,{north,bank(193.,-4.7),bank(211.,-5.6),bank(226.,-6.7),bank(249.,-4.2),
            bank(267.,-4.1),bank(284.,-5.2),bank(303.,-3.8),bank(314.,-5.4),bank(324.,-4.5)});
    path(1.17,{northEast,bank(192.,5.7),bank(212.,5.9),bank(227.,5.7),bank(246.,3.4),bank(264.,5.8),
            bank(281.,5.4),bank(299.,5.6),bank(313.,4.1),bank(324.,5.8),bank(324.,-4.5)});
    path(.86,{bank(324.,-4.5),bank(338.,-5.3),{344.,-41.},{333.,-55.},{311.,-68.},{304.,-88.},{324.,-89.},
            {333.,-104.},{325.,-126.},{305.,-139.},{273.,-118.},{244.,-109.},{237.,-81.},{213.,-69.},{191.,-33.},north});
    path(.88,{bank(324.,5.8),{343.,53.},{340.,78.},{312.,84.},{294.,97.},{267.,99.},{259.,124.},
        {242.,137.},{212.,141.},tower});
    // The east rim opens into small meadows. Narrow game trails pass between
    // the limestone fins and a broad road swings out to the edge of the plateau.
    const V eastFork{15.,126.},karst{12.,182.},glen{72.,154.},houseTurn{-71.,131.};
    path(1.12,{northEast,{173.,92.},{153.,106.},{154.,125.},{165.,139.},{181.,141.},tower});
    path(1.04,{field,{-147.,170.},{-122.,154.},{-93.,157.},houseTurn,{-46.,141.},{-19.,134.},eastFork,
               {36.,123.},{46.,147.},glen,{92.,135.},{107.,121.},{134.,116.},{154.,125.}});
    path(1.,{walkline(18.),{13.,17.},{-4.,25.},{-19.,49.},{4.,62.},{25.,74.},{37.,96.},eastFork});
    path(.88,{bank(-65.,5.6),{-77.,23.},{-91.,42.},{-86.,69.},{-99.,88.},{-94.,112.},houseTurn});
    path(.87,{bank(88.,4.1),{95.,34.},{82.,56.},{59.,73.},{69.,99.},{107.,121.}});
    path(.85,{houseTurn,{-55.,169.},{-24.,177.},karst,{26.,190.},{45.,179.},glen});
    path(.74,{karst,{4.,212.},{-12.,226.},{-25.,230.},{-38.,254.},{-11.,284.},{22.,299.},
               {44.,311.},{82.,302.},{104.,273.},{126.,248.},{112.,206.},{88.,202.},glen});
    path(.81,{field,{-171.,167.4},{-174.6,170.},{-174.8,178.},{-172.,192.},{-145.,224.},{-129.,246.},{-105.,243.},{-74.,262.},{-38.,254.}});
    path(.72,{{-25.,230.},{-11.,243.},{4.,244.},{20.,235.},{33.,239.},{42.,255.},{59.,267.},{77.,251.},{88.,202.}});
    // The very first bend opens into a choice between the river and the high pass.
    path(1.24,{walkline(-58.),{-54.6,-4.6},{-53.,-9.},{-56.,-16.},{-56.5,-28.},
            {-64.,-39.},{-66.,-52.},{-57.,-67.}});
    for(int x=-R;x<=R;++x){
        const double sea=pool(x),centre=riverY(x),half=width(x);
        for(int y=-R;y<=R;++y){
            auto& g=work[(y+R)*N+x+R];if(g.weight<1.e-8)continue;
            V p{double(x),double(y)};auto& s=at(x,y);
            const double shore=std::abs(y-centre)-half;
            if(shore<=.34)continue;
            const double k=smooth(.34,2.11,shore);
            const double local=fbm(.39*x,.39*y,2)*.089;
            double z1=std::max(sea+.21,g.target/g.weight+local);
            // The existing creek already has a prepared path.
            const double preserve=std::max(smooth(62.,79.,std::abs(p.x)),smooth(1.1,4.1,trailDist(p)));
            s.h=float(blend(s.h,z1,.978*g.reach*k*preserve));
        }
    }
    // Couple the joins too. A one-dimensional smoothing pass cannot know that
    // the far end of a trail is another trail's hairpin. Propagate grade limits
    // over a two-dimensional band, with fixed reference points on both shores.
    // Outside the roadbed the same pass only truncates pathological spikes.
    struct Limits { float rise,cap,minimum; };
    std::vector<Limits> grade(grid.size());
    for(int i=-R;i<=R;i++)for(int j=-R;j<=R;j++){
        V p{double(i),double(j)};
        const int k=(j+R)*N+i+R;
        const double gap=grid[k].gap;
        double talus=.41+.70*smooth(1.6,10.9,gap)+.75*smooth(7.,18.,gap);
        if(gap>4.){
            // Differential weathering prevents the limiting contour around
            // each pass from taking the shape of a perfect cone.
            talus+=smooth(4.,17.,gap)*(.33*noise(.054*i+5.,.049*j)+.19*noise(.19*i,.17*j));
            talus+=smooth(13.,18.,gap)*.43*mound(p,27.,238.,100.,77.);
        }
        const bool wet=bankDist(p)<1.;
        auto& start=grade[k];
        start.rise=float(talus+(wet?1.1:0.));
        start.cap=grid[k].h;start.minimum=-1024.f;
    }
    auto relax=[](Limits& a,const Limits& b,float len){
        const float tolerance=(a.rise+b.rise)*(.5f*len);
        a.cap=std::min(a.cap,b.cap+tolerance);
        a.minimum=std::max(a.minimum,b.minimum-tolerance);
    };
    for(int k=0;k<4;k++)for(int d:{1,-1}){
        for(int j=(d>0?1:N-2);j>0&&j<N-1;j+=d){
            int a=j*N+(d>0?1:N-2);
            for(int i=N-2;i>0;--i,a+=d){
                relax(grade[a],grade[a-d],1.f);relax(grade[a],grade[a-d*N],1.f);
                relax(grade[a],grade[a-d*N-1],1.414214f);relax(grade[a],grade[a-d*N+1],1.414214f);
            }
        }
    }
    auto influence=[](int i,int j){
        const double spurWeight=smooth(-37.,-47.,i)*smooth(-1.2,-4.5,j);
        return std::max({smooth(62.,84.,std::abs(i)),smooth(16.,46.,std::abs(j)),spurWeight});
    };
    for(int i=-R;i<=R;i++){
        const double r=riverY(i),half=width(i);
        for(int j=-R;j<=R;j++){
            int k=(j+R)*N+i+R;
            const double d=std::abs(j-r)-half;
            const double outer=influence(i,j);
            double v=std::max(grade[k].cap,grade[k].minimum);
            grid[k].h=float(blend(grid[k].h,v,outer*smooth(.1,1.8,d)));
        }
    }
    // Last, round the cut lip without rounding the engineered abutments.
    for(int count=0;count<8;++count){
        for(size_t i=0;i<grid.size();++i)grade[i].cap=grid[i].h;
        for(int i=1-R;i<R;++i){
            const double r=riverY(i),half=width(i);
            for(int j=1-R;j<R;++j){
                int k=(j+R)*N+i+R;
                V p{double(i),double(j)};
                double d=std::abs(j-r)-half;
                if(d<1.65||wayClear(p,.08))continue;
                const double outer=influence(i,j);
                const double f=outer*blend(count<3?.736:0.,.747,smooth(1.5,8.,grid[k].gap));
                const double t=.25*(grade[k-1].cap+grade[k+1].cap+grade[k-N].cap+grade[k+N].cap);
                grid[k].h=float(blend(grid[k].h,t,f));
            }
        }
    }
    // Fold the river ends under an outer spur, outside the playable rim.
    // The skirt evaluates this same height function, never a clamped edge texel.
    for(int i=-R;i<=R;++i)for(int j=-R;j<=R;++j){
        const int r=std::max(std::abs(i),std::abs(j));
        if(r<=R-69)continue;
        const V p{double(i),double(j)};
        const double ramp=smooth(R-69.,R-1.,r)*smooth(-9.,-45.,border(p));
        at(i,j).h=float(blend(at(i,j).h,foothills(p),ramp));
    }
}
}

