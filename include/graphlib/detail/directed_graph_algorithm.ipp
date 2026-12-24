#pragma once
#include "graphlib/graph.h"
#include <algorithm>
#include <cstddef>
#include <functional>
#include <graphlib/directed_graph.h>
#include <unordered_map>
#include <vector>


namespace graphlib::detail {

} // namespace graphlib::detail
namespace graphlib {    
    std::vector<std::vector<VertexId>> DirectedGraph::
    strongly_connected_component_Tarjan () const{
        if(vertex_count()==0)return {};
        std::vector<std::vector<VertexId>> scc;
        size_t time =0;
        std::pmr::unordered_map<VertexId, size_t>d;
        std::pmr::unordered_map<VertexId, size_t>low;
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