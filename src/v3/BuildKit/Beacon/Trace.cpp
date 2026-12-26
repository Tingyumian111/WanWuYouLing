#include "Valley.h"
#include <iomanip>
using namespace lab;
// Re-run held-out cases without changing either actor. Rotate the map so
// the first escape direction is +x. Metres and relative bearings preserved.
int main(){
    Field field;field.init();
    std::ofstream tracks("traces.csv");
    tracks<<"seed,scenario,variant,frame,who,x,y,bx,by,visible,alive,hit,flash,routing,yaw,choice,turn\n";
    std::ofstream ground("relief.csv");
    ground<<"seed,x,y,z,water\n";
    for(unsigned key:{811124u,831168u,851138u,871135u,891152u,931126u}){
        int style=int(key-811124u)/20000;
        for(int mode:{0,5,2,3}){
            Case c;c.begin(field,key,style,mode);
            auto& g=c.g;
            auto local=[&](V p){
                V d=p-c.start;
                return V{d.dot(c.path),d.dot(c.path.side())};
            };
            if(!mode)for(int i=-150;i<=170;i+=2)for(int j=-144;j<=144;j+=2){
                V p=c.start+c.path*i+c.path.side()*j;
                ground<<key<<","<<i<<","<<j<<","<<int(std::round(field.valley.z(p)*10))<<","<<int(field.valley.wet(p)>.06)<<"\n";
            }
            int hit=-1;
            for(int t=0;t<c.until&&!g.ended();++t){
                const auto ctrl=c.control(t);
                g.run(ctrl);
                if(g.hunt.damageAt>=0&&hit<0)hit=t;
                if(t%6!=0&&t!=hit&&t!=c.until-1&&!g.ended())continue;
                V p=local(g.p);
                for(int j=0;j<c.party;++j){
                    auto& a=g.hunt.actors[j];V b=local(a.p);
                    tracks<<key<<","<<style<<","<<mode<<","<<t<<","<<j<<","<<p.x<<","<<p.y<<","<<b.x<<","<<b.y
                        <<","<<(a.foe==HunterPlayer)<<","<<g.alive()<<","<<hit<<","<<g.hunt.flash<<","<<a.route.following
                        <<","<<wrapped(a.face-c.path.angle())<<","<<a.route.choice<<","<<c.change<<"\n";
                }
                if(hit>=0&&t>hit+89)break;
            }
        }
    }
}
