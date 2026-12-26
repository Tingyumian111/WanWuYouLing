#include "Lake.h"
#include "Hollow.h"
namespace valley {
void Basin::caldera(){
    for(int i=-306;i<=306;++i)for(int j=-14;j<=400;++j){
        V p{double(i),double(j)};
        double coast=lake::shore(p);
        if(coast<-32.)continue;
        auto& s=at(i,j);
        const double margin=std::abs(p.y-riverY(p.x))-width(p.x);
        const double k=smooth(-32.,-2.,coast)*smooth(FloodMargin+.36,7.,margin);
        if(k<.0001)continue;
        const V q=p-lake::centre;
        const double r=q.len(),a=q.angle();
        const double shore=std::min(coast,-lake::island(p));
        const double fine=noise(i*.157,j*.157),grain=fbm(i*.049,j*.049,3);
        const double beach=lake::water-.83*std::tanh(.32*shore)+.09*fine+.15*grain;
        // Leave a shelf around each bank. A deeper channel between them
        // carries a swimmer without altering river crossings.
        double z=beach-1.62*smooth(5.,14.,shore)+smooth(-2.,-21.,coast)*(3.5+grain*1.6);
        if(r<114.){
            const double apron=smooth(0.,18.,lake::island(p));
            double ribs=std::sin(5.*a+.87+.03*r)*.54+.39*std::cos(8.*a-.061*r)+.24*std::sin(12.*a);
            const double cone=smooth(71.+ribs*6.,6.,r);
            const double ledges=smooth(67.,43.,r)*smooth(4.,28.,r);
            z+=apron*(3.77+grain*1.22+fine*.2)+cone*58.+ledges*(7.5*ribs+5.8*grain+.86*fine);
            // A split in the western cliff exposes the mouth of the lower gallery.
            double split=smooth(13.,3.,std::abs(p.x))*smooth(97.,116.,p.y)*smooth(149.,131.,p.y);
            z=blend(z,lake::base+(j<=128?0.:10.8+.61*(j-129)+1.55*grain+.38*std::abs(p.x)),split);
            if(r<22.)z-=smooth(8.,2.,(p-lake::vent).len())*4.8;
            for(int n=0;n<15&&r>61.&&r<90.;++n){
                double d=(p-lake::vein(n)).len2();
                if(d<36.)z=blend(z,lake::base-.33,smooth(36.,6.,d));
            }
        }
        s.h=float(blend(s.h,z,k));s.path*=float(1.-k);s.shade=float(blend(s.shade,.98,k));
        s.gap=float(blend(s.gap,11.,k));
        s.patch=float(blend(s.patch,clip(.45+.32*grain-.21*std::cos(.12*j)),k));
    }
}
}
