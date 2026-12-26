#include "Valley.h"
#include <sstream>
using namespace lab;
struct Report {
    double minRange=200.;
    int cut=-1,hit=-1,pass=-1,close=-1,turns=0,front=-1,stolen=0,contact=-1,escape=0,death=0,last=0;
    bool angled=false;
};
std::string play(const Field& map,unsigned seed,int kind,int mode,bool track=false){
    Case c;c.begin(map,seed,kind,mode);
    auto& g=c.g;Report r;
    std::ostringstream log;
    const double range=kind==5?18.:3.5;
    int held=0;
    int lastPass[2]={-1,-1},above=-1,attacker=-1;
    for(int k=0;k<c.until&&!g.ended();++k){
        Controls ctrl=c.control(k);
        g.run(ctrl);r.last=k;
        if(g.ended()){r.escape=g.state==Out&&g.prize();break;}
        if(!g.alive()&&!r.death)r.death=k;
        for(int j=0;j<int(g.hunt.actors.size());++j){
            auto& a=g.hunt.actors[j];
            V z=a.p-g.p;double d=z.len();double lead=z.dot(ctrl.wish);
            if(track&&k%12==0)log<<k<<","<<mode<<","<<j<<","<<g.p.x<<","<<g.p.y<<","<<a.p.x<<","<<a.p.y<<","<<a.route.choice<<","<<a.route.following<<","<<g.blood<<","<<lead<<","<<a.foe<<"\n";
            if(g.alive()&&a.route.following&&a.route.choice!=0&&a.route.choice<24)r.angled=true;
            if(g.alive()&&a.inside==g.inside&&std::abs(g.h-a.h)<2.){
                r.minRange=std::min(r.minRange,d);
                if(d<range&&r.close<0)r.close=k;
                if(d<range&&lead>0.&&g.v.dot(ctrl.wish)>2.&&r.front<0&&r.hit<0)r.front=k;
                if(d<7.&&lead>1.&&r.hit<0&&g.v.dot(ctrl.wish)>2.)lastPass[j]=k;
                if(d<3.5&&lead>0&&g.v.dot(ctrl.wish)>2.&&r.hit<0&&above<0)above=k;
            }
            if(a.stats.dealt>0&&r.hit<0){
                r.hit=k;
                attacker=j;
                if(lastPass[j]>=0&&k-lastPass[j]<=150)r.cut=k;
            }
        }
        int holder=g.hunt.prismHolder();
        if(holder>=0){if(++held>=120)r.stolen=1;}else held=0;
        if(r.stolen||(kind!=6&&r.hit>=0&&k>r.hit+90))break;
    }
    if(track)return log.str();
    log<<seed<<","<<kind<<","<<mode<<","<<r.close<<","<<r.hit<<","<<r.front<<","<<r.cut<<","<<int(r.angled)<<","<<r.minRange<<","<<r.death<<","<<r.stolen<<","<<r.escape<<","<<r.last<<","<<above<<","<<attacker<<"\n";
    return log.str();
}
int main(int argc,char** argv){
    Field map;map.init();
    int n=argc>1?std::atoi(argv[1]):24;
    unsigned offset=argc>2?unsigned(std::atoi(argv[2])):912370;
    const int m=6;
    if(n==0){
        printf("tick,mode,who,x,y,hx,hy,action,routing,hp,lead,foe\n");
        for(int mode=0;mode<m;++mode)printf("%s",play(map,offset,std::atoi(argv[3]),mode,true).c_str());
        return 0;
    }
    std::vector<std::string> rows(n*7*m);
    #pragma omp parallel for num_threads(6) schedule(dynamic,4)
    for(int k=0;k<n*7*m;++k){
        const int type=(k/m)%7,mode=k%m;
        rows[k]=play(map,offset+k/(7*m)+type*20000,type,mode);
    }
    printf("seed,scenario,mode,close,hit,front,cut,angled,minRange,dead,stolen,escape,last,front35,attacker\n");
    for(auto& row:rows)printf("%s",row.c_str());
}
