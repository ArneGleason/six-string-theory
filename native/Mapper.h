#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace sst {
enum class Technique { pick, hammer, pull, tap, slide };
enum class BendFill { none, gentle, wide };
struct Note {
    int key = -1, channel = 0;
    double velocity = 0;
    int pin=-1;
    BendFill fill=BendFill::none;
    int harmonic=0; // Touch at 1/n of the speaking length, zero for a normal note.
    bool matches(int k, int ch) const { return key == k && channel == ch; }
};
using Grip = std::array<int, 6>;

// A player's preferences only rank playable assignments. An empty preference
// keeps the original chord objective used for As written and the browser.
struct Fingering {
    int position=0, string=-1;
    double crossing=0, openCost=0;
    double travel(int i,int fret) const {
        int move=fret-position;
        return move*move+.015*fret*fret+(string<0?0:crossing*std::abs(i-string));
    }
};

// Six notes, no heap, bounded recursion.
struct Mapper {
    Grip open {40,45,50,55,59,64};
    double position = 2;

    // A one-note continuation can reuse its previous string only if the
    // actual fret is playable. A second hand must not move the neck position.
    int continuation(const Note& note,int string,bool fretted) const {
        if (note.pin>=0 && note.pin!=string) return -1;
        int f=note.key-open[string];
        return f>=int(fretted) && f<=24?f:-1;
    }

    Grip assign(const Note* notes, int count, Grip held,bool fretted=false,int reserved=-1,
                Fingering bias={}) {
        struct Candidate { int string, fret; double cost; };
        Candidate choices[6][6];
        Grip sizes {}, order {}, path {}, best {};
        if (!fretted && reserved!=0) for (int j=0; j<count; ++j) open[0] = std::min(open[0],notes[j].key);
        for (int j=0; j<count; ++j) {
            for (int i=0; i<6; ++i) {
                int f = notes[j].key-open[i];
                if (i==reserved || f<int(fretted) || f>24 || (notes[j].pin>=0 && notes[j].pin!=i)) continue;
                double reg = double(notes[j].key-open[0])/(88-open[0])-i*.2;
                // On a connected line, compare travel from the actual fretting
                // hand. The chord cost favours low frets and free open strings.
                double move = f ? f-position : 0;
                double cost = bias.position ? bias.travel(i,f) : .55*move*move+.12*f*f+2.5*reg*reg;
                // Nonnegative costs keep the bounded search's pruning valid.
                cost+=f?std::max(0.,-bias.openCost):std::max(0.,bias.openCost);
                int k = sizes[j]++;
                while (k && choices[j][k-1].cost>cost) {
                    choices[j][k]=choices[j][k-1];
                    --k;
                }
                choices[j][k]={i,f,cost};
            }
            int k=j;
            while (k && sizes[order[k-1]]>sizes[j]) {
                order[k]=order[k-1];
                --k;
            }
            order[k]=j;
        }
        int loss=100;
        double score=1e12;
        auto search = [&](auto& self,int depth,int mask,int missing,double cost)->void {
            if (missing>loss || (missing==loss && cost>=score)) return;
            if (depth==count) {
                int low=25, high=0, fingers=0, prev=-1;
                for (int i=0;i<6;++i) {
                    int f=held[i];
                    if (f<0) continue;
                    if (prev>=0) {
                        if (open[prev]+held[prev]>open[i]+f) cost+=120;
                        cost+=2*(i-prev-1);
                    }
                    prev=i;
                    if (f) {
                        low=std::min(low,f);
                        high=std::max(high,f);
                        ++fingers;
                    }
                }
                bool barre=false;
                for (int f:held) {
                    if (!f) barre=false;
                    if (f==low) {
                        if (barre) --fingers;
                        barre=true;
                    }
                }
                int span=std::max(0,high-low), extra=std::max(0,span-3);
                cost+=span*span+400*extra*extra+800*std::max(0,fingers-4);
                if (missing<loss || cost<score) {
                    best=path; loss=missing; score=cost;
                }
                return;
            }
            int j=order[depth];
            for (int k=0;k<sizes[j];++k) {
                auto c=choices[j][k];
                int i=c.string;
                if (mask & (1<<i)) continue;
                int old=held[i];
                held[i]=c.fret;
                path[j]=i;
                self(self,depth+1,mask|(1<<i),missing+(old>=0),cost+c.cost);
                held[i]=old;
            }
            path[j]=-1;
            if (missing+7<=loss) self(self,depth+1,mask,missing+7,cost);
        };
        search(search,0,0,0,0);
        int sum=0,n=0;
        for (int j=0;j<count;++j) if (best[j]>=0) {
            int f=notes[j].key-open[best[j]];
            if (f) { sum+=f; ++n; }
        }
        if (n) position=std::clamp(.4*position+.6*sum/n,1.,17.);
        return best;
    }
};
}
