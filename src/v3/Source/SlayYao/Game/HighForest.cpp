#include "Basin.h"
#include "Waymarks.h"

namespace valley {
namespace highwood {

// Site all layers in metres. The inner creek has its own hand-placed forest.
double seam(V p){
    const double core=std::max(smooth(70.,100.,std::abs(p.x)),smooth(46.,74.,std::abs(p.y)));
    return core*smooth(-53.,-24.,border(p));
}
double bank(V p){return std::abs(p.y-riverY(p.x))-width(p.x);}

// Preserve the approach to the ruins, the view through the gate, and several
// long views over water. The openings widen with distance from the viewpoint.
bool opening(V p,double pad){
    auto lane=[&](V a,V b,double start,double finish){
        const V v=b-a;
        const double t=clip((p-a).dot(v)/v.len2());
        return (p-a-v*t).len2()<sq(blend(start,finish,t)+pad);
    };
    if(lane(ways::summit,{42.,-118.},3.1,17.))return true;
    if(lane(ways::moon-V{34.,0.},ways::moon+V{31.,0.},3.2,3.8))return true;
    if(lane(ways::posthouse,ways::posthouse-V{2.,31.},5.,6.8))return true;
    if(lane(ways::pagoda,{134.,139.},4.1,6.4))return true;
    if(lane({175.,59.},{250.,35.},2.9,15.))return true;
    if(lane({251.,48.},{330.,-66.},4.,10.5))return true;
    for(const auto& span:ways::spans)
        if(std::abs(p.x-span.x)<2.85+pad&&p.y>span.y0-13.-pad&&p.y<span.y1+13.+pad)return true;
    return false;
}

struct Habitat {
    double north,marsh,east,apricot,needles,west;
    explicit Habitat(V p):
        north(mound(p,264.,31.,103.,115.)),
        marsh(mound(p,-272.,-39.,120.,97.)),
        east(mound(p,-72.,198.,243.,154.)),
        apricot(mound(p,-255.,205.,86.,76.)),
        needles(mound(p,36.,234.,75.,73.)),
        west(mound(p,33.,-239.,250.,126.)){}
};

struct Forest {
    Basin& field;
    Random stone{7310029},river{8117041},wood{2103017},brush{5664107};
    int planted=0,detailed=0,ancient=0,bent=0,bushes=0;
    explicit Forest(Basin& scene):field(scene){}

    static V site(Random& rng){
        return {rng.range(-500.,500.),rng.range(-500.,500.)};
    }

    // Test the footprint including the ends of long slabs and whole logs.
    bool outside(V p,double span,double path)const{
        return std::max(std::abs(p.x),std::abs(p.y))+span<Basin::R-2.
            &&field.nearest(p).path<.19f&&field.roadGap(p)>path+span
            &&!wayClear(p,span);
    }

    bool rock(V p,double w,double d,double h,double yaw,double buried,bool cliff){
        const double span=.515*std::sqrt(w*w+d*d);
        if(seam(p)<=0.||!outside(p,span,cliff?1.95:1.54))return false;
        if((h>1.55&&opening(p,.63*span))||(h>3.&&field.wet(p)>.18))return false;
        const double radius=std::min(w*.44,d*.46);
        field.plant({p,field.z(p)-h*buried,yaw,w,d,h,cliff?Form::Crag:Form::Stone,
                     cliff?-1:stone.choose(6),radius,h*.89});
        return true;
    }

    // Each exposure has a crest, offset layers along strike, and broken stone
    // at the downslope toe. Adjacent layers overlap on purpose.
    void ledge(V p,double w,double d,double h,double yaw,bool spire){
        if(!rock(p,w,d,h,yaw,spire?.31:.386,true))return;
        const V along=dir(yaw),fall=along.side()*(along.side().dot(field.gradient(p,1.8))>0.?-1.:1.);
        const int n=spire?3+stone.choose(3):1+stone.choose(3);
        for(int i=0;i<n;++i){
            const double side=i%2?-1.:1.;
            const double s=stone.range(.38,.84);
            V q=p+along*(w*side*stone.range(.34,.74))+fall*(d*stone.range(-.23,.57));
            rock(q,w*s,d*stone.range(.54,.91),h*s*stone.range(.69,1.14),
                 yaw+stone.range(-.34,.34),stone.range(.29,.48),true);
        }
        const int rubble=3+stone.choose(6);
        for(int i=0;i<rubble;++i){
            V q=p+along*(w*stone.range(-.77,.77))+fall*(d*stone.range(.4,1.21));
            const double s=std::min(4.9,w*stone.range(.094,.38));
            rock(q,s,s*stone.range(.49,.91),s*stone.range(.48,1.02),
                 yaw+stone.range(-.62,.62),stone.range(.30,.49),false);
        }
    }

    void bluffs(){
        // Opposing rock shoulders frame the free-standing masonry at the pass.
        for(double sign:{-1.,1.}){
            for(int i=0;i<5;++i){
                const double shift=(i-2)*7.5;
                V p=ways::moon+V{shift,sign*(11.4+.016*sq(shift)+stone.range(-.8,1.6))};
                ledge(p,stone.range(6.7,10.6),stone.range(4.6,7.4),
                      stone.range(8.,13.)+2.*bell(shift/12.),stone.range(-.27,.27),false);
            }
        }
        // The terrain already carries the large karst towers. Expose limestone
        // on their flanks and leave the saddles between them open.
        constexpr V towers[]={{14.,203.},{30.,221.},{59.,215.},{66.,250.},{38.,276.},{15.,251.},
                             {6.,229.},{-19.,205.},{82.,269.},{45.,234.},{61.,290.},{-3.,271.},{-30.,248.}};
        for(V peak:towers){
            const double bearing=stone.range(-Pi,Pi);
            for(int j=0;j<6;++j){
                const V out=dir(bearing+j*Tau/6.+stone.range(-.31,.31));
                const V p=peak+V{out.x*1.42,out.y*.85}*stone.range(7.2,12.6);
                const V grade=field.gradient(p,1.5);
                if(grade.len()<.65)continue;
                const double w=stone.range(4.1,8.6);
                ledge(p,w,w*stone.range(.57,.91),w*stone.range(1.65,2.7),
                      grade.angle()+Pi*.5+stone.range(-.21,.21),true);
            }
        }
        // Contour-aligned outcrops reveal the underlying mountain in long bands.
        // Do not fill every steep patch. The notches get firs or open scree.
        for(int n=0;n<15700;++n){
            const V p=site(stone);
            if(stone.unit()>=seam(p)||bank(p)<2.3||field.nearest(p).path>.04f)continue;
            const V rise=field.gradient(p,2.);
            const double grade=rise.len(),z=field.z(p);
            if(grade<.32||z<8.)continue;
            const Habitat a(p);
            const double grain=fbm(p.x*.026+4.1,p.y*.023+22.,3);
            const double frost=smooth(87.,152.,z);
            const double exposure=smooth(.30,1.12,grade)*(.36+.49*a.west+.32*frost)
                                 *smooth(-.44,.25,grain+.16*frost);
            if(stone.unit()>exposure)continue;
            const double w=stone.range(4.4,11.6)*(1.+.49*frost);
            if(field.blocked(p,z-.13,4.,w*.49))continue;
            const double h=w*stone.range(.63,1.39)*(1.+.39*a.west);
            ledge(p,w,w*stone.range(.51,.86),h,rise.angle()+.5*Pi+stone.range(-.32,.32),false);
        }
    }

    bool shrub(V p,double height,bool water,bool thicket=false){
        if(bushes>=23000||brush.unit()>=seam(p)||!outside(p,.69*height,1.28)
           ||field.wet(p)>.035||field.gradient(p).len()>1.24)return false;
        const double z=field.z(p);
        if(z>141.||field.blocked(p,z,1.,.32*height,true))return false;
        if(opening(p,0.))height=std::min(height,.63);
        // The unscaled crown and the broad-leaved shrub also match the height
        // used by cover(). Use those for full-size hiding places.
        const int shape=thicket?(brush.unit()<.25?5:0):water&&height<.66?6:brush.choose(12)==0?4:
                        field.roadGap(p)<8.&&brush.unit()<.39?5:brush.choose(4);
        const double scale=height/(shape==2?1.69:shape==3?1.51:shape==4?2.33:1.);
        const double spread=scale*brush.range(.86,1.24);
        field.plant({p,z-.045*height,brush.range(-Pi,Pi),spread,spread,scale,Form::Hedge,shape,0.,height});
        ++bushes;
        return true;
    }

    void drift(V p,double yaw,bool log){
        if(brush.unit()>=seam(p)||field.wet(p)>.09||field.gradient(p,1.).len()>.72)return;
        const double z=field.z(p);
        if(z>131.)return;
        const bool root=!log&&brush.unit()<.65;
        const double k=log?brush.range(.61,1.35):root?brush.range(.32,.58):brush.range(.45,1.08);
        const double span=k*(log?1.54:root?2.08:.57);
        if(!outside(p,span,1.56)||field.blocked(p,z,.86,.31*span))return;
        const double r=k*(log?.135:root?.52:.31);
        const double h=k*(log?.29:root?1.45:.92);
        field.plant({p,z-k*(log?.046:.15),yaw,k,k,k,log?Form::Timber:Form::Stump,root?1:0,r,h});
    }

    // Bank-side deposition, willow-like leaning trees, alluvium and driftwood.
    // Patches follow the local tangent of each shore rather than the river axis.
    void banks(){
        for(double side:{-1.,1.}){
            for(double x=-485.;x<485.;x+=river.range(.54,2.65)){
                const auto shore=[&](double t){return riverY(t)+side*width(t);};
                const V base{x,shore(x)};
                if(river.unit()>=seam(base))continue;
                const double a=std::atan2(shore(x+.5)-shore(x-.5),1.);
                const V axis=dir(a),inland=axis.side()*side;
                const double reach=width(x);
                const double gravel=clip(.52+.51*noise(x*.076,side*7.6)
                                          +.25*smooth(19.,35.,reach)-.16*smooth(-162.,-260.,x));
                // Local shoals form little bars extending into the water. Leave
                // the five wading points open clear across the stream.
                bool ford=false;
                for(double t:{-368.,-235.,-100.,93.,324.})ford|=std::abs(x-t)<3.3;
                if(!ford&&river.unit()<gravel){
                    const V hub=base+inland*river.range(-1.66,.86);
                    const double span=river.range(.36,2.12);
                    const int count=river.choose(7)+3;
                    for(int i=0;i<count;++i){
                        const V p=i?hub+axis*river.range(-2.4,2.4)+inland*river.range(-.85,.85):hub;
                        const double w=i?span*river.range(.19,.69):span;
                        if(field.wet(p)>.41*w)continue;
                        rock(p,w,w*river.range(.48,.91),w*river.range(.36,.79),
                             a+river.range(-.49,.49),.34,false);
                    }
                }
                if(river.unit()>.33*gravel){
                    const V hub=base+inland*river.range(.3,2.6);
                    const int count=river.choose(6)+2;
                    for(int i=0;i<count;++i){
                        const V p=hub+axis*river.range(-2.9,2.9)+inland*river.range(-.84,.84);
                        shrub(p,river.range(.33,1.33),true);
                    }
                }
                if(river.unit()<.19)drift(base+inland*river.range(.4,2.23),a+river.range(-.22,.22),true);
                if(river.unit()<.19&&bent<136){
                    const V p=base+inland*river.range(1.02,2.8);
                    if(outside(p,2.55,1.)&&field.wet(p)<.005&&field.gradient(p).len()<.75
                       &&!opening(p,2.2)&&!field.blocked(p,field.z(p),3.,2.76)){
                        const double h=river.range(4.3,7.95);
                        const double yaw=a+(side>0.?Pi:0.)+river.range(-.35,.35);
                        field.plant({p,field.z(p)-.15,yaw,.89*h,.89*h,h,Form::Elm,9,.067*h,.82*h});
                        ++bent;
                    }
                }
            }
        }
        // The island crowns break up reflections on the two wider pools.
        for(V p:{V{279.,28.},V{284.,21.},V{253.,61.},V{-285.,-45.},V{-270.,-53.}}){
            for(int j=0;j<7;++j){
                const V q=j?p+river.disc(5.4):p;
                if(field.z(q)<pool(q.x)+.22||!outside(q,2.5,.65)||field.blocked(q,field.z(q),2.,1.87))continue;
                bool pine=p.x>0.&&j%3!=2;
                const double h=(j?river.range(4.,8.):river.range(9.,12.))*(pine?1.34:.9);
                field.plant({q,field.z(q)-.145,river.range(-Pi,Pi),.96*h,.96*h,h,pine?Form::Fir:Form::Elm,
                             pine?5:6,(pine?.015:.021)*h,.85*h});
                ++detailed;
            }
            for(int i=0;i<32;++i){
                const V q=p+river.disc(5.8);
                if(field.z(q)>pool(q.x)+.12)shrub(q,river.range(.52,1.16),true);
                else if(field.wet(q)<.37){
                    const double w=river.range(.75,2.05);
                    rock(q,w,.74*w,.68*w,river.range(-Pi,Pi),.29,false);
                }
            }
        }
    }

    // Wind-exposed high ridges favour small conifers. A second, shorter
    // wavelength breaks up the forest boundary into coves and meadow tongues.
    void canopy(int count){
        for(int attempt=0;attempt<390000&&planted<count;++attempt){
            const V p=site(wood);
            const double backdrop=blend(.52,1.,smooth(-37.,3.,border(p)));
            if(wood.unit()>=seam(p)*backdrop||field.nearest(p).path>.12f)continue;
            const double z=field.z(p);
            if(z>140.||z<.1)continue;
            const double slope=field.gradient(p,.92).len();
            if(slope>1.2||field.roadGap(p)<2.68||wayClear(p,2.6)||opening(p,1.))continue;
            const double shore=bank(p);
            if(shore<wood.range(.58,2.4)||field.wet(p)>.001)continue;
            const Habitat a(p);
            const double macro=fbm(p.x*.017+4.65,p.y*.019-6.17,3);
            const double grain=noise(p.x*.074-3.9,p.y*.071+6.2);
            const double forest=macro+.27*grain+.13*field.nearest(p).patch;
            const double water=smooth(18.,1.,shore);
            const double low=smooth(73.,15.,z);
            const double treeLine=132.+14.*macro+4.*grain;
            const double shelter=smooth(treeLine+3.,treeLine-14.,z)*smooth(1.23,.56,slope);
            // Keep the water's edge on the flooded plain low. A few bands of
            // overhanging trees and the dry islands punctuate this reed belt.
            const double flood=smooth(.21,.71,a.marsh)*smooth(28.+9.*grain,6.,shore);
            const double meadow=smooth(.52,.94,a.apricot+.15*grain-.31*std::max(0.,macro));
            const double open=.54*a.east+.34*a.apricot+.40*a.marsh+.19*a.needles+.21*a.north*water;
            const double edge=smooth(-.39,.22,forest-.89*open+.13*water);
            const double keep=shelter*(.032+.92*edge)*(1.-.41*open)*(1.-.94*flood)*(1.-.96*meadow);
            if(wood.unit()>keep)continue;

            const double fir=clip(.60+.41*smooth(43.,105.,z)+.19*a.north+.18*a.west
                                 -.39*water-.48*a.marsh-.28*a.east-.45*a.apricot-.23*low
                                 +.31*noise(.037*p.x+1.6,.042*p.y-8.7),.034,.985);
            const bool pine=wood.unit()<fir;
            const double exposed=smooth(82.,134.,z);
            const double strong=smooth(-.42,.43,forest);
            double h=(pine?wood.range(12.,24.2):wood.range(6.5,13.5))
                    *(.83+.31*strong)*(.98-.49*exposed)*(.99-.19*a.apricot-.18*a.marsh-.12*a.north*water);
            const double way=field.roadGap(p);
            const double roadside=smooth(13.,3.,way);
            const bool old=!pine&&ancient<104&&wood.unit()<.057&&way>5.5
                           &&z<91.&&slope<.61&&shore>4.&&edge>.35;
            if(old)h=wood.range(13.7,20.);
            if((h>14.&&opening(p,old?6.:2.5))||field.blocked(p,z-.06,3.,old?4.4:1.75+.064*h))continue;
            const double patch=smooth(.06,.53,noise(.051*p.x+38.,.055*p.y+11.));
            const bool pve=!old&&detailed<1700&&wood.unit()<.048+.37*roadside+.24*patch+.16*water;
            const int shape=old?8:pve?(pine?5:6):pine?wood.choose(3):0;
            const double w=h*(old?wood.range(.74,.97):wood.range(.80,1.12));
            const double r=h*(pine?.015:old?.044:.021);
            field.plant({p,z-.12-.29*r,wood.range(-Pi,Pi),w,w,h,pine?Form::Fir:Form::Elm,shape,r,h*.84});
            ++planted;
            if(old)++ancient;
            if(pve)++detailed;
        }
    }

    // Saplings grow in uneven cohorts around seed trees. One edge of a stand
    // hosts a nursery, another can have a fallen trunk and light-loving shrubs.
    void woodlandFloor(int youngLimit){
        const int n=int(field.prop.size());
        int young=0;
        for(int i=0;i<n;++i){
            const Prop seed=field.prop[i];
            if(seed.kind!=Form::Fir&&seed.kind!=Form::Elm)continue;
            const bool pine=seed.kind==Form::Fir;
            const V p=seed.pos;
            if(brush.unit()>=seam(p))continue;
            const double family=noise(p.x*.071+19.,p.y*.066-4.);
            const double canopy=clip(.5+.57*family);
            const double bearing=field.gradient(p,1.9).angle()+Pi*.5;
            if(young<youngLimit&&brush.unit()<.09+.24*canopy){
                const int number=1+brush.choose(4);
                for(int k=0;k<number&&young<youngLimit;++k){
                    const V q=p+brush.disc(6.6);
                    if(seam(q)<=0.||!outside(q,2.5,.28)||opening(q,.67)||bank(q)<.7)continue;
                    const double z=field.z(q);
                    if(z>135.||field.gradient(q).len()>1.14||field.blocked(q,z,2.1,1.72))continue;
                    const bool fir=pine?brush.unit()<.87:brush.unit()<.27;
                    const double h=brush.range(2.7,7.8);
                    const int species=fir?3+brush.choose(2):0;
                    const double w=h*brush.range(.71,1.04);
                    field.plant({q,z-.097,brush.range(-Pi,Pi),w,w,h,fir?Form::Fir:Form::Elm,species,.097,h*.84});
                    ++young;
                }
            }
            if(brush.unit()<.129){
                const V q=p+brush.disc(5.1);
                drift(q,bearing+brush.range(-.44,.44),brush.unit()<.47);
            }
            if(brush.unit()<.19+.39*canopy){
                const V q=p+brush.disc(4.6);
                const int count=2+brush.choose(6);
                for(int k=0;k<count;++k){
                    const V s=q+brush.disc(2.88);
                    shrub(s,brush.range(.61,1.52)*(.84+.28*canopy),false);
                }
            }
        }
    }

    // Break up sightlines at the forest margin without encircling every trail.
    // Taller growth anchors a patch. Shorter offshoots spread along the contour.
    void thickets(){
        for(int n=0;n<15500&&bushes<21100;++n){
            const V p=site(brush);
            if(border(p)<0.||!outside(p,2.45,1.65)||opening(p,2.2)||bank(p)<1.15)continue;
            const double z=field.z(p);
            if(z>104.||field.gradient(p).len()>.84)continue;
            const double edge=bell((field.nearest(p).shade-.81)/.23);
            const double wayside=smooth(15.,6.,field.roadGap(p));
            const double spread=noise(.047*p.x+72.,.058*p.y+42.);
            if(brush.unit()>(.08+.48*edge+.29*wayside)*smooth(-.34,.24,spread))continue;
            if(!shrub(p,brush.range(1.74,2.32),false,true))continue;
            const V along=dir(field.gradient(p,2.).angle()+Pi*.5+brush.range(-.68,.68));
            const int count=3+brush.choose(7);
            for(int i=0;i<count;++i){
                const double t=brush.range(-1.,1.);
                const V q=p+along*(t*4.25)+brush.disc(1.47);
                if(opening(q,.82))continue;
                const double h=brush.range(1.45,2.23)*(1.-.57*t*t);
                shrub(q,h,false,h>1.48);
            }
        }
    }

    // Bedrock is exposed in staggered reefs, with a winding chute left between
    // them. Generate these last, so they cannot displace any shore-side cover.
    void cataracts(){
        Random rapids{64229413};
        constexpr V falls[]={{103.,114.},{119.,137.},{142.,160.},{202.,216.},{334.,354.},{371.,392.},{408.,439.}};
        for(const auto reach:falls){
            double sign=rapids.choose(2)?1.:-1.;
            for(double x=reach.x+rapids.range(.1,2.5);x<reach.y;x+=rapids.range(2.45,5.61)){
                const double half=width(x);
                const V edge{x,riverY(x)+sign*half*rapids.range(.26,1.01)};
                const double angle=std::atan2(riverY(x+.5)-riverY(x-.5),1.)+rapids.range(.95,2.19);
                const double size=rapids.range(2.35,4.79);
                for(int i=0;i<7;i++){
                    V p=i?edge+dir(angle)*rapids.range(-size*.72,size*.72)+rapids.disc(1.31):edge;
                    if(border(p)<-18.||bank(p)>1.8)continue;
                    const double len=i?rapids.range(.43,.76)*size:size;
                    double tall=len*rapids.range(.62,.98);
                    rock(p,len,len*rapids.range(.48,.84),tall,angle+rapids.range(-.35,.34),.185,false);
                }
                sign=-sign;
            }
        }
    }

    void scree(){
        for(int i=0;i<14400;++i){
            const V p=site(stone);
            if(stone.unit()>=seam(p)||field.wet(p)>.02||!outside(p,.6,1.5))continue;
            const double z=field.z(p);
            const V grade=field.gradient(p);
            const double talus=smooth(.27,1.08,grade.len())+.47*smooth(101.,140.,z);
            const double vein=smooth(-.33,.57,noise(.037*p.x-3.,.046*p.y+2.7));
            if(stone.unit()>.11+.65*talus*vein)continue;
            if(field.blocked(p,z,1.,.5))continue;
            const double size=stone.range(.58,2.83)*(.83+.48*talus);
            const double a=grade.angle()+Pi*.5;
            const int count=2+stone.choose(5);
            for(int k=0;k<count;++k){
                const V q=k?p+stone.disc(2.9):p;
                const double w=k?size*stone.range(.15,.53):size;
                rock(q,w,w*stone.range(.55,.91),w*stone.range(.47,.78),a+stone.range(-.71,.71),.4,false);
            }
        }
    }
};

} // namespace highwood

void Basin::highForest(){
    int oldTrees=0;
    for(const Prop& a:prop)if(a.kind==Form::Fir||a.kind==Form::Elm)++oldTrees;
    highwood::Forest forest(*this);
    forest.bluffs();
    forest.scree();
    forest.banks();
    forest.canopy(std::max(9800,13600-oldTrees-forest.bent-forest.detailed));
    forest.woodlandFloor(2360);
    forest.thickets();
    forest.cataracts();
}

} // namespace valley

