#pragma once
#include <graphlib/graph.h>
#include <algorithm>
#include <stdexcept>

namespace graphlib {
    inline std::unordered_set<EdgeId> Graph::maximal_matching() const {
        std::unordered_set<VertexId> used;
        std::unordered_set<EdgeId> M;
        for(auto id:edge_ids()){
            Edge ed=edge(id);
            if(ed.u==ed.v)throw std::invalid_argument("matching requires a loopless graph");
            if(used.contains(ed.u) || used.contains(ed.v))continue;
            used.insert(ed.u);
            used.insert(ed.v);
            M.insert(id);
        }
        return M;
    }
    inline std::unordered_set<EdgeId> Graph::edge_dominating_set() const {
        return maximal_matching();
    }
    inline std::unordered_set<VertexId> Graph::vertex_cover() const {
        std::unordered_set<VertexId> res;
        for(auto id:maximal_matching()){
            Edge ed=edge(id);
            res.insert(ed.u);
            res.insert(ed.v);
        }
        return res;
    }
    namespace detail {
    // 极大独立集 or 极大团
    inline std::unordered_set<VertexId> independent_set(const Graph& g,bool complement){
        std::unordered_set<VertexId> Q,res;
        for(auto v:g.vertices()){
            if(!complement && g.has_edge(v,v))continue;
            Q.insert(v);
        }
        while(!Q.empty()){
            VertexId u=*Q.begin();
            std::size_t best=Q.size();
            for(auto v:Q){
                std::size_t d=0;
                for(auto w:g.neighbors(v))if(w!=v && Q.contains(w))++d;
                if(complement)d=Q.size()-1-d;
                if(d<best){
                    u=v;
                    best=d;
                }
            }
            res.insert(u);
            Q.erase(u);
            std::erase_if(Q,[&](VertexId v){return g.has_edge(u,v)!=complement;});
        }
        return res;
    }
    }
    inline std::unordered_set<VertexId> Graph::independent_set() const {
        return detail::independent_set(*this,false);
    }
    inline std::unordered_set<VertexId> Graph::clique() const {
        return detail::independent_set(*this,true);
    }
    inline std::unordered_set<VertexId> Graph::dominating_set() const {
        auto vr=vertices();
        std::unordered_set<VertexId> Q(vr.begin(),vr.end()),res;
        while(!Q.empty()){
            VertexId u=*Q.begin();
            std::size_t best=0;
            for(auto v:vr){
                std::size_t d=Q.count(v);
                for(auto w:neighbors(v))if(w!=v && Q.contains(w))++d;
                if(d>best){
                    u=v;
                    best=d;
                }
            }
            res.insert(u);
            Q.erase(u);
            for(auto v:neighbors(u))Q.erase(v);
        }
        return res;
    }
    inline std::unordered_map<VertexId,std::size_t> Graph::vertex_coloring() const {
        auto vr=vertices();
        std::stable_sort(vr.begin(),vr.end(),[&](VertexId u,VertexId v){
            return degree(u)>degree(v);
        });
        std::unordered_map<VertexId,std::size_t> color;
        for(auto u:vr){
            std::unordered_set<std::size_t> used;
            for(auto v:neighbors(u)){
                if(u==v)throw std::invalid_argument("vertex coloring requires a loopless graph");
                if(color.contains(v))used.insert(color.at(v));
            }
            std::size_t c=1;
            while(used.contains(c))++c;
            color[u]=c;
        }
        return color;
    }
}