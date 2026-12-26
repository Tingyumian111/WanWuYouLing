#pragma once
#include "Trail.h"

namespace valley {
constexpr int recipeFor(int item){
    for(int i=0;i<Recipes;i++)if(forgeList[i].result==item)return i;
    return -1;
}
// Display both bags side by side without renumbering the simulation's recipes.
inline constexpr int forgeTabs[]={Sack,Satchel,Thin,Heavy,Guard,Shower,Wheel,Beam,Counter,Drive,Ward,Astra};
static_assert(sizeof(forgeTabs)/sizeof(int)==Recipes);
constexpr int adjacentRecipe(int recipe,int step){
    for(int tab=0;tab<Recipes;tab++)if(recipeFor(forgeTabs[tab])==recipe)
        return recipeFor(forgeTabs[(tab+Recipes+step)%Recipes]);
    return 0;
}
// A read-only expansion of Ingredients. A piece already in hand cuts off
// its branch. Allocate the remaining supplies once, including nearby drops.
struct ForgePart {
    int item=0,want=0,have=0,parent=-1;
    bool covered=false;
};
struct ForgePlan {
    static constexpr int MaxParts=7;
    ForgePart parts[MaxParts]{},leaves[MaxParts*MaxParts]{};
    int count=0,leafCount=0,need[Goods]{},stock[Goods]{},spent[Goods]{};
    int result=0;
    ForgePlan(const Trip& g,int recipe){
        if(recipe<0||recipe>=Recipes)return;
        result=forgeList[recipe].result;
        const Ingredients top(forgeList[recipe]);
        bool checked[Goods]{};
        auto reserve=[&](int t,int n){
            if(!checked[t]){
                stock[t]=t==Sack?int(g.kit.pouch>=Sack):g.supplies(t);checked[t]=true;
            }
            int units=std::min(n,stock[t]-spent[t]);spent[t]+=units;return units;
        };
        for(int i=0;i<MaxParts;++i)if(top.first(i)){
            const int t=top.items[i],n=top.count(t);
            parts[count++]={t,n,reserve(t,n)};
        }
        // Space major branches apart. Catalysts sit between their owners.
        if(count==3)std::swap(parts[1],parts[2]);
        if(result==Astra&&count==5){
            std::swap(parts[1],parts[2]);std::swap(parts[3],parts[4]);
        }
        for(int i=0;i<count;++i){
            const auto& p=parts[i];
            const int id=recipeFor(p.item);
            if(id<0){need[p.item]+=p.want;continue;}
            const Ingredients sub(forgeList[id]);
            bool covered=p.have==p.want;
            for(int j=0;j<MaxParts;++j)if(sub.first(j)){
                const int t=sub.items[j],n=sub.count(t)*(covered?p.want:p.want-p.have);
                leaves[leafCount++]={t,n,covered?0:reserve(t,n),i,covered};
                if(!covered)need[t]+=n;
            }
        }
    }
    int missing(int t)const{return std::max(0,need[t]-stock[t]);}
    int next(Trip& g)const{
        int fallback=result;
        for(int i=0;i<count;++i){
            const auto& p=parts[i];
            int id=recipeFor(p.item);
            if(id<0||p.have>=p.want)continue;
            if(g.canMake(id)==Forged)return p.item;
            if(fallback==result)fallback=p.item;
        }
        return fallback;
    }
};
}
