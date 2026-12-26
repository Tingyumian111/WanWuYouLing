#pragma once
#include "Basin.h"
#include "HuntPolicy.h"
#include "HuntTerrain.h"
#include "Beacon.h"

namespace valley {
struct Trip;
struct Node;
struct WaveShot;
enum HuntType:int { HWolf,HWind,HCrownWolf,HHeart,HJack,HQueen,HKing,HJester,HForms };
enum HuntClip:int { HIdle,HWalk,HTrot,HRun,HStop,HPivotL,HPivotR,HStalk,HPounce,HRecover,HSwallow,
    HHover,HWatch,HGlide,HCarry,HDash,HAbsorb,HInterrupted,HSlash,HCombo,HTwirl,
    HCrouch,HAttack,HHit,HBow,HBite,HCast,HDigest,HClips };
enum HuntChoice:int { HWait,HExplore,HSeek,HTake,HToVein,HBreak,HEat,HClose,HStrike,HRetreat,
    HLeft,HRight,HSearch,HSpecial,HJoin,HScreen,HSwitch,HDrop };
static_assert(HDrop+1==HuntActions);
constexpr bool hound(int t){return t<=HCrownWolf;}
constexpr bool sovereign(int t){return t==HCrownWolf||t==HJester;}
constexpr int HunterPlayer=-2;
inline constexpr int BeamStart=48, BeamStop=120, BeamRecovery=146;
inline constexpr double BeamRange=24., BeamRadius=.45;
struct HuntStats {
    int beams=0,beamPulses=0,beamContacts=0,slows=0,interruptCasts=0,bursts=0,cancels=0,stuns=0;
    double dealt=0,taken=0,mined=0,walked=0;
    int strikes=0,kills=0,breaks=0,pickups=0,meals=0,promotions=0,interrupted=0,misses=0;
    int shots=0,shotHits=0,kinHits=0,disruptions=0,guards=0;
    double kinDamage=0,barrierDamage=0;
    int wounded=0,reliefs=0,prisms=0,duels=0;
};
struct HuntActor {
    int type=HWolf,clip=HIdle,clipStart=0,item=0,hurt=-999,born=0,death=-1,promoted=-999;
    V p{},v{};
    double h=0,face=0,hp=0,maxHp=0,qi=0,maxQi=0,radius=0,height=0;
    bool inside=false;
    HuntNav nav{};
    HuntBrain brain{};
    beacon::Trail route{};
    HuntStats stats{};
    int foe=-1,ore=-1,loot=-1,action=HWait,lastAction=HWait;
    int busy=0,ready=0,special=0,commit=-1,locked=-1,unlock=0;
    int heard=-9999,seen=-9999,notice=-9999;
    int decision=-999,lastActive=0,lastTick=0,lastSense=-999,delivered=-1000;
    int threat=-1,attack=-1,attackAt=0,impactAt=-1,attackEnd=0,phase=0;
    int seedItem=0,bounty=0,vein=-1,takenAt=-1,oreItem=0,lootItem=0,lastStrike=-999;
    V omenPoint{};
    double omenFloor=0;
    bool omenInCave=false;
    int struck=-999,arc=-999,dodge=-999;
    int sealed=0,trophy=0,spent[4]{},food=0;
    int panicUntil=0,ritualUntil=0,roamUntil=0,damager=-1;
    int nextThink=0,veinItem=0;
    int ritualStart=-1,ritualDuration=0,panicHit=-999;
    double barrier=0,maxBarrier=0,disruption=0;
    int ally=-1,second=-1,prefer=-1,preferUntil=0,alertUntil=0;
    V allyPos{},alternate{},enemyV{};
    bool allyInside=false,alternateInside=false,ranged=false;
    double alternateH=0,aimH=0;
    int delayedDrop=-1,swingHits=0,previousClip=HIdle;
    double brake=0;
    int connectAt=-999,recoilAt=-999,stunUntil=0,braceUntil=0,beamSlowUntil=0;
    int sideUntil=0,sideReady=0,lastSpend=-999,beamVictim=-1,beamChain=0;
    V recoilDir{};
    double recoilRatio=0,beamSlope=0,beamLength=0,beamTurn=0;
    bool beaming()const{return striking()&&type==HKing&&strong&&ranged;}
    bool canCancel(int now)const {
        if(!striking()||vein>=0||qi<8.||now<stunUntil)return false;
        const int remaining=attackEnd-now;
        return remaining>0&&remaining<=(wolf()?(strong?38:10):type==HKing&&strong?20:13);
    }
    V roam{},lastP{};
    V home{},goal{},sound{},trace{},enemyPos{},orePos{},lootPos{},dest{},origin{},axis{},push{};
    double enemyH=0,destH=0;
    bool contestsKin=false;
    bool awake=false,windup=false,strong=false;
    bool goalInside=false,heardInside=false,traceInside=false,enemyInside=false,oreInside=false,lootInside=false;
    Random random{};
    bool live()const{return death<0&&hp>0;}
    bool wolf()const{return hound(type);}
    bool boss()const{return sovereign(type);}
    int age(int now)const{return now-clipStart;}
    bool ritual()const{return commit>=0;}
    bool striking()const{return attack>=0;}
};
enum HuntFx:int { HClawFx,HWindFx,HBlastFx,HSealFx,HDropFx,HGlowFx,HParryFx,HSeverFx,HBowFx,HShardFx,HImpactFx };
struct HuntRing {
    V p{},axis{};
    double h=0,r=0;
    int tick=0,id=-1,kind=0;
};
struct HuntShot {
    V p{},dir{};
    double h=0,slope=0,speed=0,reach=0,power=0,radius=0;
    int from=-1,locked=-1,type=HQueen,birth=0;
    bool cave=false,strong=false;
};
struct Hunt {
    std::vector<HuntActor> actors;
    std::vector<HuntRing> rings;
    std::vector<HuntShot> shots;
    const HuntPolicy* wolfNet=nullptr;
    const HuntPolicy* heartNet=nullptr;
    bool external=false,noPlayer=false;
    int kills=0,parries=0,mastery=0,promotions=0,interruptions=0,clashes=0,noiseAt=-999;
    int focus=-1,focusAt=-999,damageAt=-999,damageFrom=-1,damageDone=0,awakened=-1;
    int message=-1,messageAt=-999,messageType=0,lastRevive=-999;
    // Global light is a visual event. Agents only get their own transient fixes.
    enum Light:int {Dark,Carried,Fallen,Rite};
    int light=Dark,flash=-10000,ignition=-10000,emitter=-1,receivers=0;
    V gleam{};
    double gleamZ=0.;
    bool underRock=false;
#if defined(BEACON_LAB)
    int variant=0; // test-only: 1 direct, 2 no memory, 3 initial flash only
    int (*chooseRoute)(void*,int,const beacon::Frame&,beacon::Trail&)=nullptr;
    int (*lastStep)(void*,int,const beacon::LastStep&)=nullptr;
    void* trial=nullptr;
#endif
    int prismHolder()const;
    void populate(Trip& g,const HuntPolicy& wolf,const HuntPolicy& heart);
    int add(Trip& g,int type,V p,bool inside=false,double spread=0.);
    void observe(const Trip& g,int i,HuntObs& out);
    void order(int i,int action);
    void step(Trip& g);
    void noise(const Trip& g,V p,bool inside,double range,int source=HunterPlayer);
    void hurt(Trip& g,int i,double amount,int by=HunterPlayer,V direction={},double force=0.);
    bool sweep(Trip& g,double reach,double arc,double power,int key,bool precise=false);
    bool shoot(Trip& g,const WaveShot& shot,V from);
    int target(const Trip& g,double range,double minCos)const;
private:
    void signal(const Trip& g);
    void navigate(const Trip& g,int i,const HuntObs& obs);
    void advance(Trip& g,int i);
    void combat(Trip& g,int i);
    void ray(Trip& g,int i,int t);
    void launch(Trip& g,int i,double power);
    void fly(Trip& g);
    void beginRitual(Trip& g,int i);
    void beginAttack(Trip& g,int i,bool mineral,bool strong);
    void connect(Trip& g,int i,int part);
    void collect(Trip& g,int i);
    void digest(Trip& g,int i);
    void spill(Trip& g,int i,bool dead);
    void separate(Trip& g,int i);
};
bool huntEligible(const HuntActor& a);
bool huntRival(const HuntActor& a,const HuntActor& b);
int huntRitualTicks(const HuntActor& a);
double huntResolve(const HuntActor& a);
int huntNeed(int type);
int huntNeed(const HuntActor& a);
double huntPickRange(const HuntActor& a);
double huntVeinRange(const HuntActor& a,const Node& n);
bool huntWants(const HuntActor& a,int item);
double huntReach(int type,bool strong=false);
double huntPace(int type);
void huntClip(HuntActor& a,int clip,int tick,bool reset=false);
}
