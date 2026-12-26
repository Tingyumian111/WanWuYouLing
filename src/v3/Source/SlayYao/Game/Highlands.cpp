#include "Hollow.h"

namespace valley {
namespace {
struct Bend {double x,y,w;};
// Nonuniform Hermite interpolation preserves bends without angular joins.
constexpr Bend course[]={
    {-550,78,22},{-476,28,16},{-430,8,11},{-392,-31,7},{-371,-35,7.8},{-329,-10,12.4},
    {-307,-28,21.7},{-278,-42,29.8},{-253,-37,17.3},{-230,-18,9.1},{-204,-14,4.6},
    {-182,-36,5.1},{-162,-32,5.6},{-145,-24,6.3},{-132,-25,4.9},{-118,-30,3.1},
    {-101,-22,3.6},{-80,1.8,3.6},{-70,5.6,2.3},{-60,4.8,2.5},
    {62,-3.2,2.3},{73,-1.7,2.26},{89,5.4,3.4},{106,2.9,3.1},{126,19,4.4},{141,38,5.8},
    {160,54,6.5},{175,58,8.1},{188,55,7.2},{206,34,4.3},{220,29,7.9},{232,34,20.8},
    {253,42,34.2},{277,29,47.6},{295,22,45.2},{313,18,31.7},{326,2,12.7},
    {343,-6,6.4},{366,12,4.8},{386,10,3.8},{412,-19,3.4},{437,-29,2.7},{489,-21,2.7},{554,-52,3.6}
};
inline double bendAt(double x,bool breadth){
    const int last=int(sizeof(course)/sizeof(Bend))-1;
    int i=0,hi=last;
    while(hi>i+1){int j=(i+hi)/2;if(course[j].x>x)hi=j;else i=j;}
    auto measure=[breadth](const Bend& p){return breadth?p.w:p.y;};
    auto& a=course[std::max(0,i-1)];auto& b=course[i];auto& c=course[hi];auto& d=course[std::min(last,hi+1)];
    double widthX=c.x-b.x,t=clip((x-b.x)/widthX);
    double left=(measure(c)-measure(a))/(c.x-a.x)*widthX;
    double right=(measure(d)-measure(b))/(d.x-b.x)*widthX;
    return blend(measure(b),measure(c),ease(t))+t*(1.-t)*(left*(1.-t)-right*t);
}
inline double centre(double x){
    return 4.6*std::sin(x*.079+.41)+1.27*std::sin(x*.151-.34)+1.82*bell((x-10)/4.3);
}
inline double narrow(double x){
    return 2.36+.37*sin(.33*x)+.19*noise(x*.36,3.4)+2.8*bell((x+22)/5.7)+.97*bell((x+4.6)/5.)+5.35*bell((x-33)/13.);
}
inline double fall(double x){
    return 9.1+.016*x+.58*smooth(-52.,-46.,x)+.69*smooth(-36.,-31.,x)+.21*smooth(-17.,-15.,x)
         +.37*smooth(5.,8.,x)+.61*smooth(14.,19.,x)+1.33*smooth(44.,48.,x)+2.08*smooth(48.,53.1,x)+.98*smooth(53.,57.,x)+.97*smooth(60.,68.,x);
}
// The different mountains retain some common folds. Domain warp deforms
// spines, cliff bands and rounded hilltops together, independent of trails.
double relief(V p,double crinkle,double shortDetail){
    const double u=p.x,v=p.y;
    const double large=fbm(u*.0092-20.,v*.0102+5.1);
    const double across=fbm(v*.008-22.,u*.0083+12.9);
    const double x=u+large*19.+crinkle*3.5,y=v+across*18.5;
    const V q{x,y};
    // The western wall is breached twice. The inner shoulder carries the old watch pavilion.
    const double ribbon=y+242.-.107*x+26.*sin(.021*x+.89);
    double ridge=bell(ribbon/81.)*(86.+58.*bell((x-178.)/109.)+21.*bell((x-57.)/56.)
                                     -43.*bell((x+99.)/63.)-26.*bell((x-316.)/54.));
    ridge+=41.*mound(q,60.,-213.,47.,42.)+33.*mound(q,176.,-251.,38.,49.)+
           31.*mound(q,-143.,-176.,59.,85.)+15.*mound(q,-263.,-120.,121.,56.);
    ridge+=36.*bell((ribbon+97.)/41.)*bell((x+206.)/128.);
    // Two long high headwalls turn up into a cirque around the upper lake.
    double head=146.*mound(q,372.,-98.,99.,83.)+95.*mound(q,399.,127.,133.,109.)+
             54.*mound(q,268.,-137.,111.,48.)+31.*mound(q,265.,127.,123.,85.)+
             35.*mound(q,158.,-84.,61.,50.)+23.*mound(q,335.,-202.,79.,48.);
    double east=28.*mound(q,-121.,187.,183.,122.)+39.*mound(q,-6.,322.,179.,94.)+
             60.*mound(q,176.,181.,72.,94.)+45.*mound(q,94.,282.,76.,77.)+
             34.*mound(q,-289.,257.,64.,61.)+18.*mound(q,-319.,148.,52.,91.);
    double base=10.2+.046*(x+97.)+ridge+head+east+
             18.*mound(q,8.,-85.,73.,37.)+12.*mound(q,-55.,69.,72.,56.)+14.*mound(q,53.,94.,43.,37.);
    double rugged=smooth(17.,135.,base);
    const double veining=fbm(.021*x-.017*y, .012*x+.027*y);
    double teeth=1.-std::abs(fbm(.038*x,.032*y,4));
    const double soft=blend(1.,.42,mound(q,-213.,143.,128.,91.));
    base+=soft*((large*.69+across*.31)*(13.+19.*rugged)+veining*(6.+22.*rugged)
               +(teeth-.78)*(2.+12.*rugged)+crinkle*(1.54+4.*rugged)+shortDetail*(.53+1.18*rugged));
    // Gently tilted strata with discontinuous scarps on the mineral face.
    const double fold=base+.138*x+.081*y+veining*4.;
    base+=smooth(45.,119.,base)*(smooth(-.72,.59,sin(fold*.273))-.5)*3.5;
    // A cluster of uneven, narrow stone fins with small basins between them.
    const double karst=mound(q,32.,231.,90.,81.);
    if(karst>.06){
        constexpr V pillars[]={{14.,203.},{30.,221.},{59.,215.},{66.,250.},{38.,276.},{15.,251.},
                              {6.,229.},{-19.,205.},{82.,269.},{45.,234.},{61.,290.},{-3.,271.},{-30.,248.}};
        V loc{u+crinkle*1.9,v+shortDetail*.74+veining*3.3};
        double roof=0.;
        for(V t:pillars){
            const V offset=turn(loc-t,.25+scatter(int(t.x),65)*.21);
            const double d=std::sqrt(sq(offset.x/1.42)+sq(offset.y/.85));
            const double k=.5+.5*scatter(int(t.x),int(t.y));
            roof=std::max(roof,(13.+25.*k)*smooth(12.8+k*5.,4.1,d)+5.3*bell(d/16.5));
        }
        base+=roof*smooth(.06,.37,karst);
    }
    const double edge=border(p);
    base+=smooth(46.,-65.,edge)*(.35+.65*smooth(0.,1.,std::abs(v)/151.))*(25.+large*19.+across*14.);
    return base;
}
}
static double originalRiver(double x){
    if(std::abs(x)<67.)return centre(x);
    double broad=bendAt(x,false)+1.64*noise(x*.079,11.1)*smooth(4.,14.,std::min(std::abs(x-175.),std::abs(x+145.)));
    return std::abs(x)<84.?blend(centre(x),broad,smooth(67.,84.,std::abs(x))):broad;
}
double riverY(double x){
    return originalRiver(x)-64.*smooth(69.,162.,x)*smooth(348.,217.,x);
}
double width(double x){
    if(std::abs(x)<67.)return narrow(x);
    double w=bendAt(x,true);
    double q=noise(.087*x,31.1)+.56*noise(.233*x,59.1);
    w+=q*clip(.088*w,.34,2.29)*smooth(4.,14.,std::min(std::abs(x-175.),std::abs(x+145.)));
    return std::abs(x)<84.?blend(narrow(x),w,smooth(67.,84.,std::abs(x))):w;
}
double pool(double x){
    if(x>=-68.&&x<=70.)return fall(x);
    if(x< -68.)return 4.3+.004*(x+145.)+1.26*smooth(-117.,-109.,x)+
            (fall(-68.)-4.3-.004*77.-1.26)*smooth(-97.,-68.,x)-1.03*smooth(-182.,-207.,x)-.61*smooth(-336.,-360.,x);
    const double stream=fall(70.)+.011*(x-70.)+2.35*smooth(75.,96.,x)+
        4.4*smooth(102.,114.,x)+7.79*smooth(119.,137.,x)+(36.7-fall(70.)-.011*105.-14.54)*smooth(141.,161.,x);
    if(x<175.)return stream;
    return 36.7+.004*(x-175.)+3.2*smooth(185.,201.,x)+6.9*smooth(202.,215.,x)+
           .25*smooth(216.,226.,x)+9.1*smooth(333.,356.,x)+19.8*smooth(370.,391.,x)+
           12.7*smooth(406.,443.,x)+6.43*smooth(458.,478.,x);
}

double foothills(V p){
    const double curve=fbm(.0075*p.x+102.,.0085*p.y+15.);
    const double grain=fbm(p.x*.024-42.,p.y*.021+curve*1.61);
    const double massif=bell((p.x-412.)/235.);
    const double ribs=1.-std::abs(noise(p.x*.019-3.,p.y*.013+6.+curve*.9));
    return 52.+massif*44.+curve*(66.+12.*massif)+grain*16.+ribs*(29.+11.*massif);
}
void Basin::highlands(){
    for(int i=-R;i<=R;++i){
        const double x=i,r=riverY(x),half=width(x),sea=pool(x);
        const double rapid=clip((pool(x+.65)-pool(x-.65))*1.8);
        const double channel=smooth(9.,31.,half);
        const double ford=std::max({bell((x+235.)/5.),bell((x+100.)/4.3),bell((x-93.)/5.8),
                                    bell((x-324.)/6.),bell((x+368.)/5.)});
        for(int j=-R;j<=R;++j){
            auto& s=at(i,j);
            V p{x,double(j)};
            double outer=std::max(smooth(63.,94.,std::abs(p.x)),smooth(18.,48.,std::abs(p.y)));
            if(p.y<0.)outer*=1.-smooth(45.,29.,std::abs(p.y))*smooth(36.,20.,std::abs(p.x+21.));
            s.shade=1.;s.gap=18.;
            if(outer<=0.)continue;
            const double mid=fbm(p.x*.057+23,p.y*.064-6.,3),grain=fbm(p.x*.211,p.y*.203,3);
            double side=std::abs(p.y-r)-half;
            double d=side+mid*(1.08+1.87*channel)+.37*grain;
            double rock=relief(p,mid,grain);
            double nearWater=sea+std::max(0.,d)*(.21+.17*rapid)+.12+.36*mid+.126*grain;
            double valley=smooth(.0,35.+17.*bell((x+239.)/93.)+10.*channel,d);
            // The river only controls the flood plain. Extrapolating bank gradient
            // out to the rim used to extrude every rapid into a long razor ridge.
            const double terrace=blend(nearWater*.32+sea*.68,
                5.+.046*(x+170.)+5.7*mid+1.15*grain,smooth(28.,82.,d));
            double height=blend(nearWater,std::max(terrace,rock),valley);
            if(d<0.){
                height=sea-std::min(-d*.495,blend(.89+.91*channel+.24*rapid,.13,ford))+.147*mid+.099*grain;
                if(channel>.07){
                    // Small, rocky islands. The visible water level and wading surface agree.
                    double islet=4.16*mound(p,279.,28.,11.,6.8)+2.4*mound(p,284.,21.,8.,5.5)+
                        2.9*mound(p,253.,61.,6.,5.)+2.7*mound(p,-285.,-45.,6.7,4.2)+
                        2.2*mound(p,-270.,-53.,4.8,9.1);
                    height+=islet*(1.+.26*mid);
                    // The southern basin is an estuary with sand spits and
                    // shallow margins. Leave deep channels between the shelves.
                    const double marsh=smooth(-346.,-313.,x)*smooth(-221.,-252.,x);
                    if(marsh>.001){
                        const double low=1.05*noise(x*.077+132.,p.y*.043-7.)+.41*grain;
                        const double delta=-d+low*2.51;
                        const double spit=std::max({
                            1.23*mound(p,-300.,-47.,6.1,19.6),
                            1.19*mound(p,-276.,-31.,9.8,5.5),
                            1.11*mound(p,-288.,-56.,11.2,4.5),
                            1.46*mound(p,-267.,-47.,13.6,5.5)});
                        const double flats=std::max(1.-smooth(4.2,10.8,delta),smooth(.28,.95,spit-.19*low));
                        const double bed=sea-.37+low*.41+.14*mid+.21*spit;
                        height=blend(height,std::max(height,bed),marsh*flats);
                    }
                }
            }
            if(side>2.&&side<76.)height=blend(std::max(height,sea+.37+.17*grain),height,smooth(27.,76.,side));
            s.h=float(blend(s.h,height,outer));
            s.path=float(s.path*(1.-outer));
            s.patch=float(blend(s.patch,clip(.68+.84*mid+.48*grain-.46*smooth(3.,.3,d)),outer));
        }
    }
}
}



