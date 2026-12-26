#include "Trail.h"
namespace valley {
bool Trip::inRock(V q,double z,double pad)const{
    if(inside&&q.y>=lake::mouth){
        if(!lake::passage(q,pad+.075)||z<lake::bed(q)+pad)return true;
        return z>lake::ceiling(q)-pad&&!lake::shaft(q,pad);
    }
    return height(q)>z-pad;
}
void Trip::cavernStep(V q,const Controls& c){
    const double before=h;
    const V old=p;
    scaling=false;incline=0;
    if(windLift){
        // A natural updraft lets a climber retrace the hidden way without
        // destroying the rockfall. Keep the camera within the real bore.
        V out=lake::vent+V{0.,4.25};
        // The updraft only needs enough clearance to coast over the lip.
        // Its own release must stay below the 4.5 m injury threshold.
        const double top=terrain->z(out);
        const double target=std::max(top+3.05,std::min(top+3.9,terrain->z(lake::vent)+3.8));
        p+=((h>target?out:lake::vent)-p)*.145;
        h=std::min(h+9.8*Step,target+.12);
        if(h>=target&&(p-out).len()<.08){
            windLift=inside=false;v={};p=out;vz=.1;safeAt=p;
        }
        return;
    }
    if(h>lake::ceiling(p)-2.1&&lake::shaft(p))ventFall=true;
    if(ventFall&&h>lake::bed(p)+.5){
        q=lake::vent+(q-lake::vent)*.931;
        q.x=clip(q.x,lake::vent.x-1.33,lake::vent.x+1.33);
        q.y=clip(q.y,lake::vent.y-1.33,lake::vent.y+1.33);
    }
    if(state!=Ghost)slide(q,h);
    q=lake::confine(q);
    if(fieldTrip&&!nodes.empty()&&nodes[0].intact()&&q.y<131.1){
        double dx=q.x-lake::gate.x;
        q.y=std::max(q.y,lake::gate.y+std::sqrt(std::max(0.,sq(nodes[0].rad+.34)-dx*dx)));
    }
    p=q;
    if(q.y<lake::mouth){
        inside=false;bolts.clear();
        if(hasMark&&(mark-lake::gate).len()<2.)hasMark=false;
    }
    const double z=height(p);
    if(state==Ghost){h=z;vz=0;}
    else if(h-z>.125||vz>.0||vz<-.001){
        vz=std::max(nearLift()?-7.5:-19.,vz-16.5*Step);h+=vz*Step;
        if(h<=z){
            if(vz<-2.9){lastLanding=lastStep=tick;emit(Landing,0,int(-vz));}
            h=z;vz=0;ventFall=false;
        }
    }else h=z;
    v=(p-old)*double(Hz);
    if(vz==0.&&std::abs(h-before)<.11)safeAt=p;
}
}
