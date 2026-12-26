#include "Hollow.h"
namespace valley {
void Basin::grove(){
    Random r{857843};auto f=[&](double l,double h){return r.range(l,h);};
    auto rock=[&](V p,double w,double d,double h,double yaw,int shape,double sink){
        const Form kind=shape<0?Form::Crag:Form::Stone;
        plant({p,z(p)-sink*h,yaw,w,d,h,kind,shape,std::min(d*.46,w*.44),h*.88});
    };
    // Orient the iron exposure with the strata. The shallow outcrop is part of a much longer ledge.
    V toe=lode();
    double angle=trackBearing(-34.8);
    rock(toe,5.74,3.15,3.81,angle,-2,.334);
    for(int i=0;i<23;++i){
        double x=f(-43.,-30.);V p=roadSide(x,-f(5.,10.));
        rock(p,f(4.,9.),f(2.6,5.3),f(4.,10.),angle+f(-.45,.45),-1,.422);
    }
    // The exposure follows a fractured band along the base of the cut.
    Random ledge{858572};
    for(int j=0;j<54;++j){
        double x=ledge.range(-44.,-29.);
        V p=roadSide(x,-ledge.range(2.27,4.72));
        if((p-toe).len()<2.31)continue;
        double w=ledge.range(.62,2.3);
        rock(p,w*1.71,w,w*ledge.range(.85,1.71),angle+ledge.range(-.28,.28),j%4==0?ledge.choose(6):-1,.48);
    }
    const auto sapling=orchardClearing();
    plant({sapling,z(sapling)-.084,0.,4.9,4.9,4.9,Form::Elm,7,.15,4.});
    for(int i=0;i<90;++i){
        V p{f(46.,58.),f(-13.,16.)};
        if(std::abs(roadDist(p))<3.3)continue;
        double h=f(2.,9.);
        if(bankDist(p)<.46)h*=.39;
        rock(p,f(2.8,6.),f(2.1,4.7),h,f(-.3,.4)+1.62,-1,.36);
    }
    for(int i=0;i<1150;i++){
        V p{f(-136.,136.),f(-139.,139.)};double h=f(4.,13.);
        if(std::abs(roadDist(p))<h*.49+2.8||bankDist(p)<5.||gradient(p).len()<.44||blocked(p,z(p),3.,h*.42))continue;
        rock(p,h*1.21,h*.66,h,gradient(p).angle()+1.57+f(-.42,.42),-1,.4);
    }
    // Water-rounded stone groups undercut by the stream, spaced to leave a real ford.
    for(int i=0;i<255;i++){
        double x=f(-95.,98.),side=r.choose(2)?1.:-1.;
        V hub{x,riverY(x)+side*(width(x)+f(-2.7,1.4))};
        if(std::abs(roadDist(hub))<2.8)continue;
        double w=f(.69,2.5);
        for(int k=0;k<4;k++){
            V p=k?hub+r.disc(w*1.07):hub;
            double s=k?w*f(.23,.58):w;
            if(std::abs(roadDist(p))<s*.61+1.52)continue;
            rock(p,s,s*f(.6,1.1),s*f(.39,.87),r.unit()*Tau,r.choose(8),.27);
        }
    }
    for(int i=0;i<1080;i++){
        V p{f(-98.,98.),f(-96.,96.)};double w=f(.44,3.37);
        if(std::abs(roadDist(p))<w*.58+1.82||bankDist(p)<.75||blocked(p,z(p),1.,w*.26))continue;
        rock(p,w,w*f(.62,1.1),w*f(.36,.95),r.unit()*Tau,r.choose(8),.31);
    }
    // Dense groups occupy the shoulders. Leave openings over the fruit and at the ford.
    Random wood{8578221};
    auto landmark=[&](V p,int species,double height,double yaw,double trunk){
        double side=std::abs(roadDist(p)),wet=bankDist(p);
        if(side<2.32||wet<.56||gradient(p).len()>1.09||blocked(p,z(p)-.05,3.,trunk+.44))return;
        Form type=species==5?Form::Fir:Form::Elm;
        const double diameter=height*wood.range(.89,1.14);
        plant({p,z(p)-.14-trunk*.3,yaw,diameter,diameter,height,type,species,trunk,height*.82});
    };
    // The tall old trees also frame the opposite bank when seen through the sunny intervals.
    for(V p:{roadSide(-65.,-4.1),roadSide(-56.2,-4.7),V{-46.,4.9},V{-25.,8.4},roadSide(-25.8,-4.13),
             roadSide(-13.3,-6.),roadSide(1.1,5.),roadSide(12.35,5.2),V{15.,-3.8},V{31.,-10.8},V{40.,11.7}}){
        const double h=wood.range(14.7,22.5);landmark(p,8,h,wood.range(-Pi,Pi),h*.046);
    }
    for(double x:{-59.,-41.1,-29.8,-15.,7.8,14.9,27.,36.4,49.3}){
        const double side=x<0?-1.:1.;
        V p{x,riverY(x)+(width(x)+1.25)*side};
        if(std::abs(roadDist(p))<2.45)p.y=riverY(x)-(width(x)+.98)*side;
        const double h=wood.range(4.7,6.9);
        landmark(p,9,h,(p.y>riverY(x)?Pi:0)+wood.range(-.36,.36),h*.071);
    }
    for(V centre:{V{-64.,-6.5},V{-57.,6.8},V{-25.,-15.6},V{-22.,9.2},V{-4.,-13.2},V{5.,14.},V{13.,17.8},V{19.,-3.2},V{27.,-11.}}){
        for(int j=0;j<56;++j){
            V p=centre+wood.disc(wood.range(4.,13.6));
            if(std::abs(roadDist(p))<wood.range(2.29,3.4)||bankDist(p)<.82||gradient(p).len()>.92||blocked(p,z(p),2.5,1.34))continue;
            const bool pine=wood.unit()<.56;
            double h=pine?wood.range(13.6,31.2):wood.range(6.7,14.9);
            landmark(p,pine?5:6,h,wood.range(-Pi,Pi),h*(pine?.015:.0195));
        }
    }
    for(int i=0;i<5400;i++){
        V p{f(-143.,143.),f(-148.,148.)};
        const double path=std::abs(roadDist(p)),bank=bankDist(p),d=std::max(std::abs(p.x),std::abs(p.y));
        if(path<f(2.03,3.97)||bank<f(.91,2.7)||gradient(p).len()>1.25||blocked(p,z(p)-.08,3.,1.83))continue;
        bool gap=(mound(p,-14.,6.,12.,15.)+mound(p,32.,0.,29.,16.)+mound(p,-51.,6.,12.,8.))>.39;
        if(gap&&r.unit()<.78)continue;
        bool broad=r.unit()<(bank<7.?.44:.16);
        double h=broad?f(4.2,10.7):f(9.5,27.);
        if(path<4.&&h<9.5)continue;
        double w=h*f(.75,1.16);
        bool along=d<85.&&(path<15.||bank<10.);
        bool detailed=along&&wood.unit()<.84;
        int shape=detailed?(broad?6:5):r.choose(3);
        plant({p,z(p)-(.17+h*.005),f(-Pi,Pi),w,w,h,broad?Form::Elm:Form::Fir,shape,
                h*(broad?.022:.0145),h*.82});
    }
    for(int i=0;i<3300;++i){
        V p{f(-88.,88.),f(-89.,89.)};
        if(i<880){p.x=f(-83.,82.);p.y=towpath(p.x)+(r.choose(2)?1.:-1.)*f(2.2,14.);}
        double t=std::abs(roadDist(p));
        if(t<1.96||bankDist(p)<.9||gradient(p).len()>1.01||blocked(p,z(p),2.,.83))continue;
        if(t>3.8&&r.unit()<.22){
            double h=f(2.4,9.6);
            bool natural=t<10.||bankDist(p)<6.;
            plant({p,z(p)-.09,r.unit()*Tau,h,h,h,Form::Fir,natural?5:3+r.choose(2),.098,h*.81});
        }else{
            double size=f(.57,1.58);int k=t<9.&&wood.unit()<.56?5:r.choose(5);
            plant({p,z(p)-.047,r.unit()*Tau,size,size,size,Form::Hedge,k,0.,size});
        }
    }
    for(int i=0;i<440;++i){
        V p=roadSide(wood.range(-72.,71.),(wood.choose(2)?1.:-1.)*wood.range(1.26,5.5));
        if(bankDist(p)<.22||gradient(p).len()>.82||blocked(p,z(p),1.,.27,true))continue;
        double h=wood.range(.23,.65);
        plant({p,z(p)-.04,wood.range(0.,Tau),h,h,h,Form::Hedge,6,.0,h});
    }
    Random shore{829};
    for(int j=0;j<510;j++){
        const double x=shore.range(-77,75),side=shore.choose(2)?-1.:1.;
        V p{x,riverY(x)+side*(width(x)+shore.range(.04,3.65))};
        const double dist=std::abs(roadDist(p));
        if(dist<1.98||gradient(p).len()>1.2||blocked(p,z(p),1.,.49))continue;
        double w=shore.range(.61,1.74);
        if(shore.unit()<.26)rock(p,w*1.3,w,w*.82,shore.range(0.,Tau),shore.choose(6),.46);
        else if((x<-56.||x>-46.)&&(x<20.||x>35.)&&shore.unit()<.66){
            double size=shore.range(.56,1.49);
            plant({p,z(p)-.088,shore.range(0.,Tau),size,size,size,Form::Hedge,shore.choose(5),0.,size});
        }
    }
    for(int i=0;i<280;++i){
        V p{f(-82.,82.),f(-70.,70.)};
        if(std::abs(roadDist(p))<4.2||bankDist(p)<.25||gradient(p).len()>.63||blocked(p,z(p),1.,.7))continue;
        double a=gradient(p).angle()+1.57+f(-.38,.38);
        double k=f(.8,1.85);
        if(r.unit()<.53)plant({p,z(p)-.036,a,k,k,k,Form::Timber,0,.12,.33*k});
        else plant({p,z(p)-.17,a,k,k,k,Form::Stump,r.choose(2),.31,.82*k});
    }
    // Split the high stream into fast threads around half-submerged boulders.
    for(int i=0;i<156;++i){
        double x=f(42.5,56.1),off=f(-3.38,3.38);
        V p{x,riverY(x)+off};
        if(std::abs(roadDist(p))<2.21||std::abs(off-.43*std::sin(x*1.3))<.66)continue;
        double w=f(.35,1.78);
        double deep=std::max(0.,pool(p.x)-z(p));
        double h=deep+w*f(.2,.83);
        plant({p,z(p)-w*.086,f(0,Tau),w*f(1.,1.85),w,h,Form::Stone,r.choose(6),.47*w,h*.91});
    }
    for(int j=0;j<151;j++){
        double x=f(-45.,-29.);
        V p=roadSide(x,-f(1.42,2.67));
        double w=f(.12,.87);
        if((p-toe).len()<1.5)w*=.61;
        rock(p,w,w*.69,w*f(.48,.8),f(-Pi,Pi),r.choose(6),.44);
    }
}
}


