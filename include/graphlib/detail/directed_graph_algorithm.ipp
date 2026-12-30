#pragma once
#include "graphlib/graph.h"
#include <algorithm>
#include <cstddef>
#include <functional>
#include <graphlib/directed_graph.h>
#include <unordered_map>
#include <vector>


namespace graphlib {
    inline std::vector<VertexId> DirectedGraph::dfs_order() const {
        std::vector<VertexId> order;
        std::unordered_set<VertexId> visited;
        std::vector<VertexId> S;
        for(auto s:vertices()){
            if(visited.contains(s))continue;
            S.push_back(s);
            while(!S.empty()){
                VertexId u=S.back();S.pop_back();
                if(!visited.insert(u).second)continue;
                order.push_back(u);
                auto adj=neighbors(u);
                for(auto it=adj.rbegin();it!=adj.rend();++it)
                    if(!visited.contains(*it))S.push_back(*it);
            }
        }
        return order;
    }
    inline std::vector<VertexId> DirectedGraph::bfs_order() const {
        return detail::bfs_order(*this);
    }
    inline std::vector<VertexId> DirectedGraph::shortest_walk(VertexId s,VertexId e) const {
        return detail::shortest_walk(*this,s,e);
    }
    inline bool DirectedGraph::is_reachable(VertexId s,VertexId e) const {
        return !shortest_walk(s,e).empty();
    }
    inline bool DirectedGraph::is_weakly_connected() const {
        if(empty())return true;
        std::vector<VertexId> S{vertices().front()};
        std::unordered_set<VertexId> visited{S.front()};
        while(!S.empty()){
            VertexId u=S.back();S.pop_back();
            for(auto id:incident_edges(u)){
                auto ed=edge(id);
                VertexId v=ed.u==u?ed.v:ed.u;
                if(visited.insert(v).second)S.push_back(v);
            }
        }
        return visited.size()==vertex_count();
    }
    inline bool DirectedGraph::is_strongly_connected() const {
        return strongly_connected_component_Tarjan().size()<=1;
    }
    inline std::unordered_map<VertexId,VertexId> DirectedGraph::condensation_into(DirectedGraph& out) const {
        if(&out==this)throw std::invalid_argument("output aliases input");
        auto scc=strongly_connected_component_Tarjan();

        if(!scc.empty() && scc.size()-1>static_cast<std::size_t>(std::numeric_limits<VertexId>::max()))
            throw std::overflow_error("too many components");
        
        out.clear();
        std::unordered_map<VertexId,VertexId> index;
        for(std::size_t i=0;i<scc.size();++i){
            auto id=static_cast<VertexId>(i);
            out.add_vertex(id);
            for(auto v:scc[i])index.emplace(v,id);
        }
        for(auto id:edge_ids()){
            auto ed=edge(id);
            VertexId u=index.at(ed.u),v=index.at(ed.v);
            if(u!=v && !out.has_edge(u,v))out.add_edge(u,v);
        }
        return index;
    }
    inline std::vector<std::vector<VertexId>> DirectedGraph::
    strongly_connected_component_Tarjan () const{
        if(vertex_count()==0)return {};
        std::vector<std::vector<VertexId>> scc;
        size_t time =0;
        std::unordered_map<VertexId, size_t>d;
        std::unordered_map<VertexId, size_t>low;
        std::vector<VertexId>S;std::unordered_set<VertexId>in_S;
        std::function<void(VertexId )> dfs = 
            [&](VertexId u){
                d[u]=low[u]=++time;
                S.push_back(u);in_S.insert(u);
                for(auto id : out_edges(u)){
                    auto ed =edge(id);
                    VertexId v = ed.u==u?ed.v:ed.u;
                    if(!d.contains(v)){
                        dfs(v);
                        low[u]=std::min(low[u], low[v]);
                    }else if (in_S.contains(v)) 
                        low[u]=std::min(low[u], d[v]);
                }
                if(d[u]==low[u]){
                    std::vector<VertexId>tmp;
                    VertexId v = S.back();S.pop_back();in_S.erase(v);
                    while (v!=u) {
                        tmp.push_back(v);
                        v = S.back();S.pop_back();in_S.erase(v);
                    }
                    tmp.push_back(v);
                    scc.push_back(std::move(tmp));
                }
            };
        for(auto &it:vertices())
            if(!d.contains(it))
                dfs(it);
        return scc;
    }
}