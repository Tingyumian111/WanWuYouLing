#pragma once
#include "Lake.h"
#include "Swordplay.h"
#include "Hunt.h"
namespace valley {
constexpr int Hz=60;
constexpr double Step=1./Hz;
constexpr double MaxBlood=240.,MaxQi=200.,Force=30.;
inline constexpr V SealSite=lake::gate;
enum Item:int {Nothing,Scarlet,Indigo,Thread,Iron,Jade,Prism,Sack,Satchel,
        Thin,Heavy,Guard,Shower,Wheel,Beam,Counter,Drive,Ward,Astra,Goods};
constexpr bool weapon(int t){return t>=Thin&&t<Goods;}
constexpr bool shield(int t){return t==Guard||t==Counter||t==Drive||t==Ward;}
constexpr bool greatBlade(int t){return t==Heavy||t==Wheel;}
constexpr bool continuousBlade(int t){return t==Shower||t==Wheel;}
inline constexpr double StreamFee=12.,OrbitRate=30.;
constexpr bool twohand(int t){return t==Heavy||t==Beam||t==Wheel;}
inline double beamRange(double qi){return 31.+.42*qi;}
constexpr bool fruit(int t){return t==Scarlet||t==Indigo;}
constexpr bool bag(int t){return t==Sack||t==Satchel;}
constexpr int stack(int t){return t>=Scarlet&&t<=Jade?4:1;}
struct Stack {int item=0,n=0;};
struct Craft {int result; int first,second=0;bool jade=false;};
inline constexpr Craft forgeList[]={
    {Sack,Thread},{Thin,Iron,Indigo},{Heavy,Iron,Scarlet},{Guard,Iron,Thread},
    {Satchel,Sack,Jade},{Shower,Thin,Thin,true},{Wheel,Heavy,Heavy,true},
    {Beam,Thin,Heavy,true},{Counter,Heavy,Guard,true},{Drive,Guard,Guard,true},{Ward,Thin,Guard,true},
    {Astra,Thin,Heavy,true}};
inline constexpr int Recipes=int(sizeof(forgeList)/sizeof(Craft));
// Both the inventory and the simulation use the same ingredient list.
struct Ingredients {
    int items[7]{};
    explicit Ingredients(Craft r) {
        items[0]=r.first; items[1]=r.second;
        if(r.jade)items[2]=Jade;
        if(r.result==Astra){items[3]=Guard;items[4]=Prism;items[5]=items[6]=Jade;}
    }
    int count(int t)const{return int(std::count(items,items+7,t));}
    bool first(int k)const{return items[k]&&std::find(items,items+k,items[k])==items+k;}
};
constexpr int forgeQi(int t){return t==Astra?80:bag(t)?(t==Sack?0:18):t>=Shower?36:18;}
constexpr int forgeFrames(int t){return t==Astra?240:bag(t)?(t==Sack?48:96):t>=Shower?132:84;}
struct Kit {
    int pouch=0,slot=0;
    Stack slots[12]{};
    int quick()const{return pouch==Satchel?3:pouch==Sack?2:1;}
    int stores()const{return pouch==Satchel?9:pouch==Sack?4:0;}
    bool open(int i)const{return i>=0&&(i<quick()||(i>=3&&i<3+stores()));}
    int held()const{return slots[slot].item;}
    int armed()const{return weapon(held())?held():0;}
    // Number keys still address every quick slot. The wheel cycles weapons only.
    int nextArm(int from,int direction)const{
        for(int offset=1;offset<quick();++offset){
            const int at=(from+quick()+offset*direction)%quick();
            if(weapon(slots[at].item))return at;
        }
        return -1;
    }
    int amount(int item)const;
    int total()const;
    int count()const;
    int give(int item,int n=1,bool equip=false);
    bool take(int item,int specific=-1);
    bool valid()const;
};
enum State:int {Sky,Land,Roam,Ghost,Out,TooLate};
enum Work:int {Free,Cast,Wind,Cut,Guarding,Lunge,Spinning,LongShot,Drinking,CraftTime,Swapping,
        Plucking,Roll,Hurt,Meditate,Riposte,EmitWard,Focus};
enum class Kind:int {Loose,Tree,Silk,Ore,Altar,Stake,Chest};
struct Node {
    V p;
    Kind kind=Kind::Loose;
    int item=0,stock=1,hp=0,max=0;
    double rad=0;
    int last=-999,lastDamage=0,remember=-1;
    Kit contents;
    bool inCave=false;
    bool lost=false;
    int sprout=-1;
    bool anchored=false; // the old apple tree and the existing vein share the landscape geometry
    bool solid()const{return (hp>0||kind==Kind::Tree)&&rad>0;}
    bool intact()const{return hp>0&&max>0;}
    bool harvest()const{return stock>0&&(kind==Kind::Loose||kind==Kind::Tree||kind==Kind::Silk||kind==Kind::Chest);}
    bool shown()const{return stock>0||kind==Kind::Tree||intact()||kind==Kind::Altar;}
};
struct WaveShot {
    V p,d;
    double z=0,vz=0,damage=0,travel=0,radius=0;
    int item=0,tint=0;
    double maxTravel=64.;
};
enum Sig:int {Landing,Take,Full,Consumed,Applied,Forged,NoRecipe,NoMana,NoSpace,NeedCloser,
     Drop,Hit,Broken,Dash,Jump,Swing,Fire,ShieldUp,Deflect,Thunder,Warning,Down,Reborn,
     Transient,PulseHurt,Still,Scan,FullCharge,Foot,Chime,Return,Blocked,Boundary,Back,Elect};
struct Event {
    int tick=0;Sig type=Landing;V p;double height=0;
    int item=0,value=0;double yaw=0;
};
struct Controls {
    V wish; double aim=0,elevation=0;
    bool walk=false,crouch=false,press=false,release=false,held=false;
    bool dash=false,jump=false,pick=false,dive=false,sense=false,focus=false,aiming=false;
    int quick=-1,consume=0;
    bool power=false,powerHeld=false,guard=false,draw=false,lockTarget=false,training=false,spar=false;
};
struct Style {
    double multiplier=1,ready=.16,arc=.18,cool=.24,reach=1.49;
};
Style style(int type);
struct Trip {
    const Basin* terrain=nullptr;
    State state=Sky;
    Work act=Free;
    V p{-162.,-31.},v,dirMove,mark,anchor,safeAt;
    bool fieldTrip=false,inside=false,windLift=false;
    bool local(const Node& n)const{return !fieldTrip||n.kind==Kind::Altar||n.inCave==inside;}
    bool nearLift()const{return inside&&(p-lake::vent).len2()<sq(2.45);}
    bool inRock(V q,double z,double pad=.0)const;
    void cavernStep(V q,const Controls& c);
    double wadePace(const Controls& c,double depth,bool run);
    bool wadeTired=false;
    double fallApex=0;
    bool falling=false,ventFall=false;
    int lastFall=-1000,fallLoss=0;
    void checkLanding(double before);
    int primaryAt=-1,primaryItem=0;
    void primary(Controls& input);
    int lastLost()const;
    bool prize()const{return kit.amount(Prism)||kit.amount(Astra);}
    int starCount=0;
    bool hasMark=false,practice=false,duck=false,slow=false,flying=false,fromHit=false,reflected=false;
    double h=0,face=0,vz=0,aim=0,elm=0,stride=0,blood=MaxBlood,qi=MaxQi;
    // A wall step is a short, interruptible continuation of the current run.
    // Do not treat a vertical push as a jump or overwrite the player's input.
    double incline=0,scramble=0,climbStart=0,climbTop=0;
    bool scaling=false;
    V climbHeading;
    int breathAt=-900,spentOnSlope=-900;
    double climbMetres=0,climbCost=0;
    double dropStart=0,baseSky=0,charge=0,intensity=0,distance=0,walked=.42;
    // Legacy captures contain a clock column. Live runs leave it zero.
    int tick=0,clock=0,begin=0,end=0,task=0,tool=0,when=0,lastShot=0,lastStrike=-1000,
        stunUntil=0,freeAt=0,spend=0,pointed=-1,nearby=-1,hold=0,lastStep=0,lastLanding=-1000,hitStop=0,hurtTick=-100,
        combo=0,defend=-210,hits=0,meditations=0,falls=0,digs=0,creations=0,meals=0,scans=0;
    int queuedUntil=-1,queuedPickup=-1;
    static constexpr int DrawFrames=14,SwitchWindow=20;
    int requestedHand=-1,requestExpires=-1,pressInDraw=-1;
    bool tappedInDraw=false;
    void forgetHand(){requestedHand=requestExpires=pressInDraw=-1;tappedInDraw=false;}
    void switchInput(Controls& c);
    V recoilDir{},recoilVelocity{};
    double recoilRatio=0.;
    int connectAt=-999,recoilAt=-999,braceUntil=0,beamSlowUntil=0;
    int gathered=0,readied=-1,binding=-1,chargedSwing=-1,lastFind=-1;
    int promptAt=-100,pressedAt=-200,steppedOut=-1;
    V anchorSide{};
    bool missionMotion()const;
    void depart(const Basin& scene,uint32_t rng);
    void seedFields();
    static constexpr int FruitTicks=120*Hz;
    int nextFruit=-1;
    void pluck(Node& tree);
    void regrow();
    void stepFields(const Controls& c,BladeSampler* sampler);
    // Outgoing attacks use the current wielder, including at projectile launch.
    double strength=Force;
    double attackPower(int item,double technique=1.)const {
        return strength*style(item).multiplier*technique;
    }
    void launchEdge(int item);
    void tapVein();
    void channelEdge(const Controls& c);
    bool visibleSite(int idx,double high)const;
    V dropPoint(V where)const;
    V rimMark()const;
    V sealSpot()const{return fieldTrip?SealSite:V{};}
    bool willHit(const Node& node,double extra=.0)const;
    int ripple=-1,warn=-1,ladder=0,saw=-1,scanStart=-999,scanUntil=-1;
    double sight=0;
    // Substeps at real 60 Hz. Only the perception clock runs in deep focus.
    static constexpr int FocusAfter=15,PulseFrames=42;
    int focusFrames=0,slowPulse=0,pulsePhase=0;
    bool suspended()const{return fieldTrip&&alive()&&act==Focus&&focusFrames>=FocusAfter;}
    double focusTime()const{return fieldTrip?std::max(0,focusFrames-FocusAfter)*Step:since();}
    double focusRate()const{return 5.+.18*sight;}
    Controls pulseKeys{};
    bool focusStep(Controls& input);
    int focusTarget(double bearing)const;
    Hunt hunt;
    Swordplay bladeArt;
    Kit kit;
    Random random;
    std::vector<Node> nodes;
    std::vector<WaveShot> bolts;
    std::vector<Event> log;
    uint32_t seed=0;
    bool ended()const{return state==Out||state==TooLate;}
    bool onGround()const{return state==Roam||state==Ghost;}
    bool alive()const{return state==Roam;}
    bool hidden()const{return duck&&terrain->cover(p)>.87;}
    double phase()const{return clip(double(tick-begin)/std::max(1,end-begin));}
    double since()const{return double(tick-begin)*Step;}
    double h0(V a)const{return inside&&a.y>=lake::mouth?lake::bed(a):terrain->z(a);}
    double height(V a)const;
    double depth()const{return terrain->wet(p)>.001?std::max(0.,lake::level(p)-h):0.;}
    bool swimming()const{return !inside&&alive()&&depth()>1.01&&grounded();}
    bool grounded()const{return scaling||(h<height(p)+.065&&vz<=0);}
    void traverse(V next,const Controls& c,bool stable);
    void restart(const Basin& map,uint32_t key,bool training=false);
    void stock();
    int add(V p,Kind k,int t,int amount=1,int hp=0,double rad=0);
    void emit(Sig sig,int t=0,int val=0);
    void cue(Sig sig,V at,double z,int item=0,int val=0);
    void start(Work a,int duration=0,int data=0);
    void run(const Controls& c,BladeSampler* sampler=nullptr);
    void sky(const Controls& c);
    void body(const Controls& c);
    void motion(const Controls& c);
    void detect();
    void slide(V& q,double foot)const;
    V clear(V at)const;
    V vacant(V wanted,double distance,double limit=1.5)const;
    double view(V eye,double up,V dest,double z)const;
    void drain(double value);
    void damage(double amount,bool impact=true){damage(amount,impact,sealSpot());}
    void damage(double amount,bool impact,V origin,double impulse=-1.);
    void rebound(int source);
    void strike(int n,double strength);
    void impact(int n,double technique);
    void blade();
    void charged();
    void shoot(int which,double energy);
    void effects();
    bool eligible(int n)const;
    bool gather(int n);
    int canMake(int id,bool apply=false);
    bool craft(int id);
    int supplies(int t)const;
    bool use(int t);
    bool equip(int k);
    bool toss(int k);
    bool exchange(int i,int j);
    bool summon(int t);
    void dismantle(int idx);
    bool meditate();
    int nearest(int what,Kind type)const;
    int relicSource()const;
    void lose();
    void finish(bool success);
};
}
