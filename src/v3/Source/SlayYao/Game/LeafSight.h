#pragma once
#include "Basin.h"

namespace valley {
// Epic's wind-driven shrubs have no tintWalker cutout. Use the existing
// spatial bins to test just the short segment from the subject to the lens.
// The hero's collision, traversal and the vegetation transforms stay fixed.
inline double leafLift(const Basin& world,V hero,double chest,V camera,double lens){
    const V line=camera-hero;
    const double extent=line.len();
    if(extent<.79||extent>5.8)return 0.;
    const V forward=line*(1./extent);
    const int lo=world.index({std::min(hero.x,camera.x)-1.15,std::min(hero.y,camera.y)-1.15});
    const int hi=world.index({std::max(hero.x,camera.x)+1.15,std::max(hero.y,camera.y)+1.15});
    double result=0.;
    for(int row=lo/Basin::Bins;row<=hi/Basin::Bins;row++){
        for(int col=lo%Basin::Bins;col<=hi%Basin::Bins;col++){
            for(int slot:world.cells[row*Basin::Bins+col]){
                const auto& plant=world.prop[slot];
                if(plant.kind!=Form::Hedge||plant.shape<5)continue;
                const V offset=plant.pos-hero;
                const double along=offset.dot(forward);
                if(along<.28||along>extent+1.64)continue;
                const double at=clip(along,.0,extent);
                const double t=at/extent;
                const double radius=std::max(plant.sx,plant.sy);
                const double lateral=(offset-forward*at).len();
                const double body=1.-smooth(.34*radius+.19,1.01*radius+.28,lateral);
                if(body<=.001)continue;
                const double potential=plant.z+plant.sz+.22-.13*clip(lateral/std::max(.21,radius));
                const double ray=blend(chest,lens,t);
                const double height=clip((potential-ray)/std::max(.52,t),0.,1.14);
                result=std::max(result,body*height*smooth(.31,.95,along));
            }
        }
    }
    return std::min(result,.311*extent);
}

// Lean the boom forward under nearby boughs during close combat. The
// branches belong to the visual mesh, outside the walkable trunk collider.
inline double underBoughs(const Basin& world,V player,double z,V line,double lift,double closeness){
    const double span=line.len();
    if(closeness<.06||span<2.5)return 1.;
    const V end=player+line,axis=line*(1./span);
    const int lo=world.index({std::min(end.x,player.x)-5.6,std::min(end.y,player.y)-5.6});
    const int hi=world.index({std::max(end.x,player.x)+5.6,std::max(end.y,player.y)+5.6});
    double result=1.;
    for(int row=lo/Basin::Bins;row<=hi/Basin::Bins;++row)for(int col=lo%Basin::Bins;col<=hi%Basin::Bins;++col){
        for(int id:world.cells[row*Basin::Bins+col]){
            const auto& tree=world.prop[id];
            if(tree.kind!=Form::Fir&&tree.kind!=Form::Elm)continue;
            const V d=tree.pos-player;
            const double f=d.dot(axis),side=std::abs(d.dot(axis.side()));
            const double fraction=clip(f/span);
            const double high=(z+lift*fraction-tree.z)/std::max(1.,tree.sz);
            // Instanced UE broadleaf trees extend well past the trunk.
            // Below 1/5 height the crown thins out. Other tree meshes
            // already cut leaves from the ray towards the avatar.
            const bool broad=tree.kind==Form::Elm&&tree.shape==6;
            const bool conifer=tree.kind==Form::Fir&&tree.shape==5;
            const double cut=broad?.114:tree.kind==Form::Fir?.078:.152;
            if(f<2.12||high<cut||high>1.03)continue;
            const double width=std::max(tree.sx,tree.sy);
            const double radius=broad?clip(.302*width+.17,1.3,5.46):
                 conifer?clip(.135*width+.20,.81,3.59):clip(tree.sz*(tree.kind==Form::Fir?.114:.103),.64,2.62);
            if(side>=radius||f>span+radius)continue;
            const double target=f-std::sqrt(std::max(0.,sq(radius)-sq(side)));
            const double shrink=smooth(cut,cut+.085,high)*smooth(radius,radius*.65,side)*smooth(2.12,3.1,f);
            result=std::min(result,blend(1.,clip(std::max(2.38,target)/span),shrink));
        }
    }
    return blend(1.,result,smooth(.06,.68,closeness));
}
}
