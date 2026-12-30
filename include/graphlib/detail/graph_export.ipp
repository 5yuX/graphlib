#pragma once
#include <graphlib/graph.h>

namespace graphlib {
namespace detail {
    template<class G>
    AdjacencyList adjacency_list(const G& g, bool directed) {
        AdjacencyList adj;
        for(auto v:g.vertices())adj.try_emplace(v);
        for(auto id:g.edge_ids()){
            auto [u,v]=g.edge(id);
            adj.at(u).push_back(v);
            if(!directed && u!=v)adj.at(v).push_back(u);
        }
        return adj;
    }
    template<class G>
    AdjacencyMatrix adjacency_matrix(const G& g, bool directed) {
        auto vr=g.vertices();
        std::unordered_map<VertexId,std::size_t> index;
        for(std::size_t i=0;i<vr.size();i++)index.emplace(vr[i],i);
        std::vector<std::vector<std::size_t>> a(vr.size(),std::vector<std::size_t>(vr.size()));
        for(auto id:g.edge_ids()){
            auto ed=g.edge(id);
            auto u=index.at(ed.u),v=index.at(ed.v);
            ++a[u][v];
            if(!directed && u!=v)++a[v][u];
        }
        return {std::move(vr),std::move(a)};
    }
}
    inline AdjacencyList Graph::adjacency_list() const {
        return detail::adjacency_list(*this,false);
    }
    inline AdjacencyMatrix Graph::adjacency_matrix() const {
        return detail::adjacency_matrix(*this,false);
    }
}
