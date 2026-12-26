#include "Trail.h"
#include <array>
namespace valley {
namespace {
constexpr SwordPose rest{};
constexpr SwordPose roof{.118,.251,1.544,124,64,-6, .343,-.148,1.27,31,-5,-8,.092,-.198};
constexpr SwordPose block{.292,.147,1.212,-64,46,-33, .328,-.092,1.135,8,9,-6,.078,-.165};
constexpr SwordPose dodge{.003,.355,.935,102,-26,-21, .317,-.308,1.092,19,24,7,.114,-.155};
constexpr SwordPose stagger{.014,.381,1.072,72,7,45, .267,-.239,1.328,-16,-14,8,.094,.112};
constexpr SwordPose landing{.369,.045,.94,-27,-36,5, -.165,-.336,1.16,-39,27,-8,.136,.217};
constexpr SwordPose highGuard{.212,.311,1.441,88,55,9, .296,-.223,1.26,22,-4,-6,.043,-.158};
// Original keys for the academy sword. Each phase has its own hip lead, spine
// torsion and free hand. The contact time is inside the interpolation, not a
// pose at which the sword stops. Simulation rate 60 Hz, advance in metres.
constexpr SwordMove forms[]={
    {"neutral",0,0,0,0,1,0,0,rest,rest,rest},
    {"cut",13,19,25,32,65,.42,1.,
     {.067,.359,1.422,113,36,-23, .314,-.174,1.24,33,-3,-7,.049,-.139},
     {.47,.096,1.226,1,-7,26, .036,-.355,1.079,-24,11,-2,.062,.137},
     {.264,-.174,1.008,-72,-33,37, -.078,-.349,1.219,-49,15,8,.089,.192}},
    {"return",12,19,25,34,67,.32,1.10,
     {.233,-.192,1.041,-86,-25,-18, -.094,-.324,1.18,-47,13,6,.082,.149},
     {.446,.028,1.151,-3,6,-41, .136,-.344,1.132,-18,9,-5,.049,.051},
     {.031,.444,1.391,96,23,-51, .306,-.181,1.19,34,3,-8,.061,-.143}},
    {"pierce",12,18,25,31,31,.65,1.15,
     {.102,.319,1.188,12,10,4, .318,-.16,1.298,29,2,-7,.079,-.113},
     {.552,.026,1.247,-2,-5,1, -.122,-.337,1.16,-39,16,-3,.091,.227},
     {.505,-.031,1.229,-9,-8,12, -.19,-.347,1.083,-43,15,2,.088,.236}},
    {"crescent",7,13,20,36,66,.65,1.70,
     {.016,.422,1.249,137,11,-2, .337,-.171,1.312,47,7,-4,.123,-.201},
     {.505,.08,1.137,1,-4,67, .012,-.378,1.368,-31,18,-8,.117,.182},
     {.329,-.253,1.259,-123,21,73, -.286,-.237,1.071,-58,13,10,.138,.276}},
    {"pursuit",13,20,26,36,65,1.34,1.20,
     {-.052,.334,1.071,124,-28,-23, .336,-.18,1.265,39,18,-6,.113,-.161},
     {.532,.071,1.152,-2,1,-51, -.039,-.425,1.17,-28,21,-11,.12,.233},
     {.296,-.236,1.436,-84,30,-39, -.242,-.252,1.103,-53,13,4,.09,.204}},
    {"cross",12,19,25,37,66,.53,1.45,
     {.308,-.17,1.411,-111,32,-25, -.257,-.241,1.167,-52,4,5,.071,.104},
     {.452,.041,1.167,-8,-9,-31, .157,-.378,1.287,-17,12,-7,.078,-.059},
     {.045,.435,.998,91,-33,-36, .354,-.165,1.208,36,17,-13,.119,-.213}},
    {"lift",20,27,33,47,80,.67,1.425,
     {.04,.369,.873,77,-41,14, .327,-.1,1.143,29,12,9,.136,-.155},
     {.469,.045,1.087,0,-7,-14, -.057,-.338,1.06,-26,11,-4,.121,.157},
     {.335,-.107,1.559,-43,67,-11, -.221,-.274,1.093,-44,-5,-6,.021,.202}},
    {"fall",7,14,20,37,67,.79,2.,
     roof,
     {.507,.042,1.259,-4,-4,3, -.033,-.376,1.285,-26,19,-6,.113,.178},
     landing},
    {"air",10,16,22,27,40,.25,1.05,
     {.02,.398,1.388,124,23,21, .284,-.261,1.429,33,2,-2,.01,-.076},
     {.436,.046,1.115,5,-29,34, .045,-.39,1.455,-24,14,-10,.015,.051},
     {.229,-.231,1.043,-89,-24,55, -.224,-.305,1.273,-48,12,7,.025,.125}},
    {"plunge",7,14,20,35,59,.44,1.90,
     highGuard,
     {.417,.061,1.022,2,-46,0, -.079,-.36,1.314,-29,24,4,.142,.213},
     landing},
    {"riposte",12,19,25,32,65,.91,2.33,
     {.096,.306,1.376,61,51,-13, .344,-.109,1.191,25,-7,-9,.061,-.16},
     {.557,.029,1.252,-4,0,-18, -.083,-.363,1.153,-33,13,-2,.078,.247},
     {.238,-.219,1.033,-84,-27,23, -.17,-.319,1.361,-52,21,8,.122,.239}},
    {"evade_cut",13,20,26,35,65,.82,1.10,
     {.055,.392,.965,119,-17,13, .297,-.257,1.233,35,10,9,.129,-.122},
     {.459,.114,1.072,4,1,71, .026,-.436,1.252,-21,17,-7,.11,.164},
     {.26,-.242,1.247,-111,14,69, -.225,-.31,1.062,-52,15,8,.092,.212}},
    {"guard",6,7,11,13,18000,0,0,block,block,block},
    {"charge",11,12,15,22,82,0,0,roof,roof,roof},
    {"step",5,10,15,16,26,2.04,0,dodge,dodge,dodge},
    {"recoil",4,6,9,18,26,0,0,stagger,stagger,stagger},
    // Offscreen equivalents of Manny's Chop, Overhead and the release
    // from frame 12 of Slash. The contact windows are on the same 60 Hz clock.
    {"hew",23,28,34,47,76,.72,1.,
     {.153,.624,1.54,56,77,8, -.156,-.427,1.35,34,-8,-9,.081,-.16},
     {.785,.003,.959,0,9,12, -.342,-.335,1.149,-23,14,4,.113,.193},
     {.348,-.483,.68,-74,-32,36, -.268,-.397,1.28,-52,22,12,.142,.227}},
    {"crush",27,33,39,51,88,.77,1.4,
     {.924,.056,1.65,-162,68,4, -.154,-.343,1.365,17,9,-2,.076,-.082},
     {.803,.009,.612,-5,-1,3, -.074,-.306,1.33,-26,23,2,.137,.202},
     {.681,.065,.5,-11,-7,6, -.246,-.352,1.213,-31,27,2,.159,.241}},
    {"gale",2,7,12,21,54,.24,1.,
     {.265,.551,.629,142,-10,-34, .342,-.162,1.231,37,-7,1,.086,-.116},
     {.611,-.101,.941,-7,0,24, .016,-.401,1.19,-29,9,4,.073,.144},
     {-.082,-.272,1.59,2,52,23, -.154,-.36,1.19,-41,12,9,.042,.191}},
    // Paired rising and returning cuts pass through the front on tick 9.
    // These techniques skip the coil and leave no queued release attack.
    {"stream_out",6,9,13,18,18,0.,1.,
     {.265,.551,.629,142,-10,-34, .342,-.162,1.231,37,-7,1,.086,-.116},
     {.611,-.101,.941,-7,0,24, .016,-.401,1.19,-29,9,4,.073,.144},
     {-.082,-.272,1.59,2,52,23, -.154,-.36,1.19,-41,12,9,.042,.191}},
    {"stream_back",6,9,13,18,18,0.,1.,
     {.233,-.192,1.041,-86,-25,-18, -.094,-.324,1.18,-47,13,6,.082,.149},
     {.446,.028,1.151,-3,6,-41, .136,-.344,1.132,-18,9,-5,.049,.051},
     {.031,.444,1.391,96,23,-51, .306,-.181,1.19,34,3,-8,.061,-.143}},
    {"orbit",3,11,35,36,36,0.,1.8,rest,rest,rest}
};
static_assert(sizeof(forms)/sizeof(*forms)==int(FormSword::Count));
constexpr double SwordPose::* fields[]={
    &SwordPose::x,&SwordPose::y,&SwordPose::z,&SwordPose::az,&SwordPose::el,&SwordPose::bank,
    &SwordPose::lx,&SwordPose::ly,&SwordPose::lz,&SwordPose::twist,&SwordPose::lean,&SwordPose::tilt,
    &SwordPose::sink,&SwordPose::step
};
SwordPose betweenKeys(const SwordPose& a,const SwordPose& b,double t){
    SwordPose result;
    for(auto f:fields)result.*f=blend(a.*f,b.*f,clip(t));
    return result;
}
// Cubic Hermite with a shared non-zero contact tangent. Limit at extrema so
// neither wrist nor sword can snap back through a target between samples.
double where(double a,double b,double c,double t,double u,double v){
    double l=(b-a)/u,r=(c-b)/v,m=l*r>0.?2.*l*r/(l+r):0.;
    if(t<=u){
        double x=clip(t/u);
        return blend(a,b,ease(x))+x*x*(x-1.)*m*u;
    }
    double x=clip((t-u)/v);
    return blend(b,c,ease(x))+x*sq(1.-x)*m*v;
}
}
const SwordMove& technique(FormSword f){return forms[int(f)];}
// Keep combo windows, attack cues, sampled bones and forward travel on
// the same clock. Preserve the speed of the heavy blade once it drops.
double Swordplay::clipTime(double tick)const{
    if(form==FormSword::StreamOut)return 19.+(tick-9.)*1.34;
    if(form==FormSword::StreamBack)return 19.+(tick-9.)*1.72;
    if(orbit())return 11.5+2.8*std::cos(orbitAngle(tick));
    if(form==FormSword::Hew)return tick<23.?tick*(19./23.):tick-4.;
    return swift?tick*(19./16.):tick;
}
const SwordMove& Swordplay::move()const{
    if(!swift)return technique(form);
    static constexpr auto fast=[]{
        std::array<SwordMove,int(FormSword::Count)> table{};
        for(int i=0;i<int(FormSword::Count);++i){
            auto m=forms[i];
            auto rescale=[](int frames){return (frames*16+9)/19;};
            m.load=rescale(m.load);m.hit=rescale(m.hit);m.pass=rescale(m.pass);
            m.link=rescale(m.link);m.total=rescale(m.total);
            table[i]=m;
        }
        return table;
    }();
    return fast[int(form)];
}
bool Swordplay::orbitContact(int now,double bearing)const{
    // A four-frame trailing edge catches enemies crossing between samples.
    // Keeping the sector behind the moving tip prevents a back hit on press.
    const double lag=wrapped(bearing-orbitAngle(age(now)));
    return lag>=-.10&&lag<=4.*Tau/move().total;
}
double Swordplay::attackWeight(int tick)const{
    if(orbit())return .84+.16*std::cos(orbitAngle(age(tick))*2.);
    if(!swing())return 0.;
    double a=age(tick);
    return smooth(move().load-2.,move().hit-1.,a)*smooth(move().pass+3.,move().hit+.5,a);
}
double Swordplay::anticipation(int t)const{
    if(readyJump<0||t>readyJump)return 0.;
    return smooth(readyJump-4.,readyJump,t);
}
SwordPose Swordplay::sample(const Trip& g,double a)const{
    SwordPose idle=rest;
    double r=smooth(1.1,4.84,g.v.len());
    idle.x-=.087*r;idle.z+=.097*r;idle.az+=64.*r;idle.y+=.032*r;
    idle.el+=3.5*r;idle.lean+=9.*r;
    idle.lx+=.077*r;idle.lz+=.119*r;
    if(lock){idle.x+=.084;idle.az-=21.;idle.el+=12.;idle.sink+=.021;idle.step-=.059;}
    if(!busy())return betweenKeys(from,idle,smooth(0.,10.,a));
    const auto& m=move();
    if(defending()||charging()){
        SwordPose hold=m.prep;
        if(charging()&&g.fieldTrip&&g.kit.armed()==Thin)
            return betweenKeys(from,technique(FormSword::Gale).prep,smooth(0.,12.,a));
        hold.z+=.009*std::sin(a*.053);
        if(defending()){
            double blockKick=bell((g.tick-flash-3.)/4.5);
            hold.x-=.058*blockKick;hold.el+=12.*blockKick;hold.lean-=7.*blockKick;
        }else{
            double coil=smooth(7.,37.,a);
            hold.sink+=.039*coil;hold.twist+=8.*coil;hold.el+=9.*coil;
            hold.y+=.0035*std::sin(a*1.93)*coil;
        }
        return betweenKeys(from,hold,smooth(-.32,m.load,a));
    }
    if(evade()||hurt()){
        SwordPose accent=m.meet;
        if(evade()){
            auto d=turn(dodgeAxis,-g.face);
            accent.tilt+=-22.*d.y;
            accent.lean+=15.*d.x;accent.step=std::abs(d.x)>.4?.083*d.x:-.084;
            accent.lx-=.11*d.x;accent.ly-=.081*std::abs(d.y);
            accent.az+=20.*d.y;
        }
        return a<=m.load?betweenKeys(from,accent,smooth(-.2,m.load,a)):
            betweenKeys(accent,idle,smooth(m.hit-.5,m.total,a));
    }
    if(orbit()){
        SwordPose spin=rest;
        const double az=orbitAngle(a);
        spin.x=.78*std::cos(az);spin.y=.78*std::sin(az);
        spin.z=1.+.09*std::sin(2.*az);spin.az=az*180./Pi;
        spin.el=5.+7.*std::cos(az);
        return spin;
    }
    if(a<m.load)return betweenKeys(from,m.prep,smooth(-.1,m.load,a));
    if(a>m.pass)return betweenKeys(m.finish,idle,smooth(m.pass,m.total,a));
    SwordPose result;
    for(auto f:fields){
        const bool body=f==&SwordPose::twist||f==&SwordPose::tilt||f==&SwordPose::step;
        double t=a-m.load;
        // On the point attack let the fist lead the turn out of the
        // chamber. A wide slash can lead with the hip, but that same lead
        // on a thrust pulls the elbow in just as the blade should extend.
        const bool wrist=f==&SwordPose::x||f==&SwordPose::y||f==&SwordPose::z;
        if(form==FormSword::Point){
            if(body||wrist)t+=(body?.58:.79)*std::sin(Pi*t/(m.pass-m.load));
        }else if(body)t+=(form==FormSword::Backhand?.98:1.53)*std::sin(Pi*t/(m.pass-m.load));
        result.*f=where(m.prep.*f,m.meet.*f,m.finish.*f,t,m.hit-m.load,m.pass-m.hit);
    }
    return result;
}
BladeLine swordLine(const SwordPose& s,V p,double h,double face,double length){
    // The hand collider is centred between the middle and index knuckles.
    double az=face+Pi*s.az/180.,el=Pi*s.el/180.;
    V along=dir(az)*std::cos(el);
    V wrist=p+turn({s.x,s.y},face);
    // Predict the same blade axis and palm contact used by the render rig.
    // Guide and lateral span the plane normal to the sword. The collider
    // does not depend on whether skeletal meshes are visible or evaluated.
    const V side=dir(az).side(),low=dir(az)*std::sin(el);
    const V elbow=turn({s.x-.025,s.y-.224},face);
    const double behind=s.z-1.064;
    const double cant=clip(std::atan2(elbow.dot(side),.72*std::sqrt(elbow.len2()+sq(behind))+
                            elbow.dot(low)-behind*std::cos(el)),-1.18,1.18);
    const double down=.06746*std::cos(cant)+.02514*std::sin(cant);
    const double outward=.06746*std::sin(cant)-.02514*std::cos(cant);
    BladePoint grip{wrist+along*.0052+low*down+side*outward,
                    h+s.z+.0052*std::sin(el)-down*std::cos(el)};
    return {grip,{grip.xy+along*length,grip.z+std::sin(el)*length}};
}
}
