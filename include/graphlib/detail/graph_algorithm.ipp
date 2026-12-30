#pragma once
#include <graphlib/graph.h>

#include <functional>
#include <algorithm>
#include <cstddef>
#include <queue>
#include <unordered_map>
#include <vector>
#include <unordered_set>
#include <utility>
#include <optional>

namespace graphlib::detail {
// 从start开始 DFS
// on_discover(u) 在首次访问 u 时调用。
// 返回 true 表示访问者要求提前结束 DFS。
template <typename Visitor>
bool dfs_visit(
    const Graph& g,
    VertexId start,
    std::unordered_set<VertexId>& visited,
    Visitor&& on_discover
) {
    auto dfs = [&](auto&& self, VertexId u) -> bool {
        if (!visited.insert(u).second) return false;
        if (on_discover(u)) return true;
        for (VertexId v : g.neighbors(u)) 
            if (!visited.contains(v) && self(self, v)) return true;        
        return false;
    };
    return dfs(dfs, start);
}

inline bool dfsap(const Graph& g, VertexId u, bool deep,
    const std::unordered_set<EdgeId>& M, std::unordered_set<VertexId>& visited,
    const std::unordered_set<VertexId>& saturated, std::vector<EdgeId>& P){
    visited.insert(u);
    if(!deep && !saturated.contains(u))return true;
    for(auto id:g.incident_edges(u)){
        Edge ed=g.edge(id);
        VertexId v=ed.u==u?ed.v:ed.u;
        if(visited.contains(v) || deep==M.contains(id))continue;
        P.push_back(id);
        if(dfsap(g,v,!deep,M,visited,saturated,P))return true;
        P.pop_back();
    }
    return false;
}

template<class G>
inline std::vector<VertexId> bfs_order(const G& g){
    std::vector<VertexId> order;
    std::unordered_set<VertexId> visited;
    std::queue<VertexId> Q;
    for(auto s:g.vertices()){
        if(!visited.insert(s).second)continue;
        Q.push(s);
        while(!Q.empty()){
            VertexId u=Q.front();Q.pop();
            order.push_back(u);
            for(auto v:g.neighbors(u))
                if(visited.insert(v).second)Q.push(v);
        }
    }
    return order;
}
} // namespace graphlib::detail
namespace graphlib {    
    inline std::vector<VertexId> Graph::dfs_order() const {
        const auto vs = vertices();
        std::unordered_set<VertexId> visited;
        visited.reserve(vs.size());
        std::vector<VertexId> order;
        order.reserve(vs.size());
        for (VertexId v : vs) {
            if (visited.contains(v))continue;
            detail::dfs_visit(*this, v, visited,
                [&](VertexId u) {
                    order.push_back(u);
                    return false;
                }
            );
        }
        return order;
    }
    inline bool Graph::are_connected( VertexId u, VertexId v ) const {
        if (!has_vertex(u) || !has_vertex(v))throw std::out_of_range("vertex does not exist");
        if (u == v)return true;
        std::unordered_set<VertexId> visited;
        return detail::dfs_visit(*this, u, visited,
            [v](VertexId x) {
                return x == v;
            }
        );
    }
    inline bool Graph::is_connected() const {
        const auto vs = vertices();
        if (vs.empty())return true;
        std::unordered_set<VertexId> visited;
        visited.reserve(vs.size());
        detail::dfs_visit(*this, vs.front(), visited,
            [](VertexId) {
                return false;
            }
        );
        return visited.size() == vs.size();
    }
    inline std::vector<std::vector<VertexId>> Graph::connected_components() const {
        const auto vs = vertices();
        std::vector<std::vector<VertexId>> components;
        std::unordered_set<VertexId> visited;
        visited.reserve(vs.size());
        for (VertexId v : vs) {
            if (visited.contains(v))continue;
            std::vector<VertexId> component;
            detail::dfs_visit(*this, v, visited,
                [&](VertexId u) {
                    component.push_back(u);
                    return false;
                }
            );
            components.push_back(std::move(component));
        }
        return components;
    }
    inline std::vector<VertexId> Graph::cutting_vertices()const{
        std::unordered_set<VertexId>cutvertex;  
        size_t time=0;
        auto vertexset=vertices();      
        std::unordered_map<VertexId,VertexId> p;
        std::unordered_map<VertexId,size_t> d;
        std::unordered_map<VertexId,size_t> low;
        std::function<void(VertexId)> dfs = [&](VertexId u) {
            d[u] = low[u] = ++time;
            std::size_t children = 0;
            for (VertexId v : neighbors(u)) {
                if (!d.contains(v)) {
                    p[v] = u;
                    ++children;
                    dfs(v);
                    low[u] = std::min(low[u], low[v]);
                    if (p.contains(u) && low[v] >= d[u])cutvertex.insert(u);
                } else if (!p.contains(u) || p.at(u) != v) low[u] = std::min(low[u], d[v]);                
            }
            if (!p.contains(u) && children >= 2)cutvertex.insert(u);
        };
        for(auto u:vertexset){
            if(d.contains(u))continue;
            dfs(u);
        }
        std::vector<VertexId>res(cutvertex.begin(), cutvertex.end());
        return res;
    }
    inline std::vector<EdgeId> Graph::cutting_edges() const {
        std::vector<EdgeId> result;
        std::unordered_map<VertexId, std::size_t> d, low;
        std::size_t timer = 0;
        std::function<void(VertexId, std::optional<EdgeId>)> dfs;
        dfs = [&](VertexId u, std::optional<EdgeId> parent_edge) {
            d[u] = low[u] = ++timer;
            for (EdgeId id : incident_edges(u)) {
                if (parent_edge && id == *parent_edge) continue;
                Edge e = edge(id);
                VertexId v = (e.u == u) ? e.v : e.u;
                if (!d.contains(v)) {
                    dfs(v, id);
                    low[u] = std::min(low[u], low[v]);
                    if (low[v] > d[u]) result.push_back(id);
                } else low[u] = std::min(low[u], d[v]);            
            }
        };
        for (VertexId v : vertices()) 
            if (!d.contains(v)) dfs(v, std::nullopt);
        return result;
    }
    inline std::vector<VertexId> Graph::bfs_order() const {
        return detail::bfs_order(*this);
    }
    inline std::vector<std::size_t> Graph::degree_sequence() const {
        std::vector<std::size_t> res;
        for(auto v:vertices())res.push_back(degree(v));
        std::sort(res.begin(),res.end(),std::greater<>());
        return res;
    }
    inline bool Graph::is_tree() const {
        return !empty() && edge_count()==vertex_count()-1 && is_connected();
    }
    namespace detail {
    template<class G>
    inline std::vector<VertexId> shortest_walk(const G& g,VertexId s,VertexId e){
        if(!g.has_vertex(s) || !g.has_vertex(e))throw std::out_of_range("vertex does not exist");
        std::unordered_map<VertexId,VertexId> p;
        std::queue<VertexId> Q;
        Q.push(s);
        p[s]=s;
        while(!Q.empty() && !p.contains(e)){
            VertexId u=Q.front();Q.pop();
            for(auto v:g.neighbors(u)){
                if(!p.emplace(v,u).second)continue;
                if(v==e)break;
                Q.push(v);
            }
        }
        if(!p.contains(e))return {};
        std::vector<VertexId> res;
        for(VertexId v=e;v!=s;v=p.at(v))res.push_back(v);
        res.push_back(s);
        std::reverse(res.begin(),res.end());
        return res;
    }
    }
    inline std::vector<VertexId> Graph::shortest_walk(VertexId s,VertexId e) const {
        return detail::shortest_walk(*this,s,e);
    }
    inline bool Graph::is_bipartite() const {
        return empty() || !is_bipartite_graph().empty();
    }
    inline bool Graph::has_eulerian_circuit() const {
        for(auto v:vertices())if(degree(v)%2)return false;
        return has_eulerian_trail();
    }
    inline bool Graph::has_eulerian_trail() const {
        std::unordered_set<VertexId> visited;
        std::size_t odd=0;
        for(auto v:vertices()){
            auto d=degree(v);
            if(!d)continue;
            if(d%2 && ++odd>2)return false;
            if(visited.empty())detail::dfs_visit(*this,v,visited,[](VertexId){return false;});
            if(!visited.contains(v))return false;
        }
        return true;
    }
    inline std::unordered_set<VertexId> Graph::is_bipartite_graph() const{
        std::unordered_set<VertexId> X;
        std::unordered_set<VertexId> visited;
        auto vr=vertices();
        std::function<bool(VertexId)> dfspt=
        [&](VertexId s){            
            for(auto v:neighbors(s)){
                if(visited.insert(v).second){
                    if(!X.contains(s))X.insert(v);
                    if(!dfspt(v))return false;
                }else if(X.contains(v) == X.contains(s))return false;
            }
            return true;
        };
        for(auto s:vr){
            if(!visited.insert(s).second)continue;
            X.insert(s);
            if(!dfspt(s))return {};
        }
        return X;
    }    
    inline std::vector<EdgeId> Graph::eulerian_trail() const {
        const std::size_t m = edge_count();
        if (m == 0) return {};
        auto vr = vertices();
        std::optional<VertexId> start;
        std::size_t odd = 0;
        for (VertexId u : vr) {
            std::size_t d = degree(u);
            if (d == 0) continue;
            if (!start) start = u;
            if (d % 2 != 0) {
                ++odd;
                if (odd > 2) return {};
                start = u;
            }
        }
        if (odd != 0 && odd != 2) return {};
        if (!start) return {};

        std::unordered_map<VertexId, std::vector<EdgeId>> adj;
        adj.reserve(vr.size());

        for (VertexId u : vr) adj.emplace(u, incident_edges(u));

        std::unordered_map<VertexId, std::size_t> pos;

        std::unordered_set<EdgeId> used;
        used.reserve(m);

        std::vector<VertexId> vertex_stack;
        std::vector<EdgeId> edge_stack;

        std::vector<EdgeId> res;
        res.reserve(m);
        
        vertex_stack.push_back(*start);

        //Hierholzer遍历
        while (!vertex_stack.empty()) {
            VertexId u = vertex_stack.back();

            auto& ed = adj.at(u);
            auto& i = pos[u];
            while (i < ed.size() && used.contains(ed[i])) ++i;

            if (i == ed.size()) {
                vertex_stack.pop_back();
                if (!edge_stack.empty()) {
                    res.push_back(edge_stack.back());
                    edge_stack.pop_back();
                }
            } else {
                EdgeId id = ed[i++];
                if (!used.insert(id).second) continue;
                Edge e = edge(id);
                VertexId v = (e.u == u) ? e.v : e.u;
                vertex_stack.push_back(v);
                edge_stack.push_back(id);
            }
        }
        if (res.size() != m) return {};
        std::reverse(res.begin(), res.end());
        return res;
    }
    inline std::vector<EdgeId> Graph::eulerian_trail_Fleury() const {
        std::optional<VertexId> start;
        std::size_t odd=0;
        for(auto v:vertices()){
            if(!degree(v))continue;
            if(!start)start=v;
            if(degree(v)%2){
                start=v;
                if(++odd>2)return {};
            }
        }
        if(!start)return {};
        std::unordered_set<EdgeId> used;
        auto bridge=[&](VertexId u,VertexId v,EdgeId skip){
            std::unordered_set<VertexId> visited{u};
            std::vector<VertexId> S{u};
            while(!S.empty()){
                VertexId x=S.back();S.pop_back();
                if(x==v)return false;
                for(auto id:incident_edges(x)){
                    if(id==skip || used.contains(id))continue;
                    Edge ed=edge(id);
                    VertexId y=ed.u==x?ed.v:ed.u;
                    if(visited.insert(y).second)S.push_back(y);
                }
            }
            return true;
        };
        std::vector<EdgeId> res;
        VertexId u=*start;
        while(res.size()<edge_count()){
            std::optional<EdgeId> next;
            for(auto id:incident_edges(u)){
                if(used.contains(id))continue;
                next=id;
                Edge ed=edge(id);
                if(!bridge(u,ed.u==u?ed.v:ed.u,id))break;
            }
            if(!next)return {};
            used.insert(*next);
            res.push_back(*next);
            Edge ed=edge(*next);
            u=ed.u==u?ed.v:ed.u;
        }
        return res;
    }
    inline std::unordered_map<EdgeId,Edge> Graph::strong_orientation() const {
        if(!is_connected() || !cutting_edges().empty())
            throw std::domain_error("strong orientation requires a connected bridgeless graph");
        std::unordered_map<EdgeId,Edge> arcs;
        std::unordered_set<VertexId> visited;
        std::function<void(VertexId)> dfs=[&](VertexId u){
            visited.insert(u);
            for(auto id:incident_edges(u)){
                if(arcs.contains(id))continue;
                Edge ed=edge(id);
                VertexId v=ed.u==u?ed.v:ed.u;
                arcs.emplace(id,Edge{u,v});
                if(!visited.contains(v))dfs(v);
            }
        };
        if(!empty())dfs(vertices().front());
        return arcs;
    }
    inline std::vector<std::vector<EdgeId>> Graph::blocks() const {
        std::vector<std::vector<EdgeId>>res;
        auto vr=vertices();
        size_t time=0;
        std::unordered_map<VertexId, size_t>d;
        std::unordered_map<VertexId, size_t>low;
        std::vector<EdgeId>S;
        std::function<void(VertexId,std::optional<EdgeId>)> dsf;
        dsf=[&](VertexId u,std::optional<EdgeId>pa){
            d[u]=low[u]=++time;
            for(auto edid :incident_edges(u)){
                if(pa && *pa==edid)continue;
                Edge ed= edge(edid);
                VertexId v = ed.u==u?ed.v:ed.u;
                if (u == v) {
                res.push_back({edid});
                continue;
                }
                if(d[v]==0){
                    S.push_back(edid);
                    dsf(v,edid);
                    low[u]=std::min(low[u], low[v]);
                    if(low[v]>=d[u]){
                        std::vector<EdgeId>tmp;
                        EdgeId cur=S.back();
                        while (cur!=edid) {
                            tmp.push_back(cur);
                            S.pop_back();
                            cur=S.back();
                        }
                        tmp.push_back(edid);
                        S.pop_back();
                        res.push_back(std::move(tmp));
                    }
                } else if (d[v] < d[u]) {
                    S.push_back(edid);
                    low[u] = std::min(low[u], d[v]);
                }
            }
        };
        for(auto u:vr){
            if(d[u])continue;
            dsf(u,std::nullopt);            
        }
        return res;
    }
    inline std::unordered_set<EdgeId> Graph::maximum_matching_Hun() const {
        auto X=is_bipartite_graph();
        if(X.empty())return {};
        std::unordered_set<EdgeId>M;
        std::unordered_set<VertexId>saturated;
        std::vector<EdgeId> P;
        do {
            std::unordered_set<VertexId>visited;            
            for(auto u:X){
                P.clear();
                if(!visited.contains(u) && !saturated.contains(u)){                    
                    if(detail::dfsap(*this,u,true,M,visited,saturated,P)){
                        bool in=true;
                        for(auto it:P){
                            if(in)M.insert(it);
                            else M.erase(it);
                            in=!in;
                        }
                        saturated.insert(edge(P.front()).u);
                        saturated.insert(edge(P.front()).v);
                        saturated.insert(edge(P.back()).u);
                        saturated.insert(edge(P.back()).v);
                        break;
                    }
                }
            }
        }while (!P.empty());
        return M;
    }
    inline std::unordered_set<EdgeId> Graph::maximum_matching_HK() const {
        auto X=is_bipartite_graph();
        if(X.empty())return {};
        // HKInit：先用极大匹配饱和一部分顶点
        auto M=maximal_matching();
        std::unordered_set<VertexId> saturated;
        for(auto id:M){
            Edge ed=edge(id);
            saturated.insert(ed.u);
            saturated.insert(ed.v);
        }
        std::vector<EdgeId> P;
        do {
            P.clear();
            std::queue<VertexId>Q;
            std::unordered_map<VertexId, size_t>d;
            for(auto it:X){
                if(saturated.contains(it))continue;
                d.insert({it,0});
                Q.push(it);
            }
            size_t d_ = std::numeric_limits<size_t>::max();
            std::vector<VertexId>Y_;
            while (!Q.empty()) {
                VertexId v=Q.front();Q.pop();
                if(d.contains(v) && d[v]>d_)continue;
                else if(!saturated.contains(v) && d.contains(v) && d[v]>0){
                    Y_.push_back(v);
                    d_=d[v];
                }else {
                    for(auto edid:incident_edges(v)){
                        Edge ed=edge(edid);
                        VertexId w = ed.u==v?ed.v:ed.u;
                        if(!d.contains(w) && (d[v]%2?M.contains(edid):!M.contains(edid))){
                            d.insert({w,d[v]+1});
                            Q.push(w);
                        }
                    }
                }
            }
            std::unordered_set<VertexId> used;
            std::unordered_set<VertexId> dead;
            std::function<bool(VertexId, std::vector<EdgeId>&)> dfs_reverse;
            dfs_reverse = [&](VertexId r, std::vector<EdgeId>& path) -> bool {
                if (used.contains(r) || dead.contains(r)) return false;
                size_t level = d.at(r);
                if (level == 0) return X.contains(r) && !saturated.contains(r);
                for (auto edid : incident_edges(r)) {
                    Edge ed = edge(edid);
                    VertexId w = ed.u == r ? ed.v : ed.u;
                    auto it = d.find(w);
                    if (it == d.end() || it->second + 1 != level) continue;
                    if (M.contains(edid) != (level % 2 == 0)) continue;
                    path.push_back(edid);
                    if (dfs_reverse(w, path)) return true;
                    path.pop_back();
                }
                dead.insert(r);
                return false;
            };
            for (VertexId y : Y_) {
                std::vector<EdgeId> path;
                if (!dfs_reverse(y, path)) continue;
                VertexId r = y;
                used.insert(r);
                for (EdgeId id : path) {
                    Edge ed = edge(id);
                    r = ed.u == r ? ed.v : ed.u;
                    used.insert(r);
                    P.push_back(id);
                }
                saturated.insert(y);
                saturated.insert(r);
            }
            if (P.empty()) break;
            for (EdgeId id : P)  if (!M.insert(id).second) M.erase(id);            
        }while (!P.empty());
        return M;
    }
    inline std::optional<std::unordered_set<EdgeId>> Graph::bipartite_matching() const {
        if(!is_bipartite())return std::nullopt;
        return maximum_matching_HK();
    }
    inline bool Graph::has_perfect_bipartite_matching() const {
        auto M=bipartite_matching();
        return M && M->size()*2==vertex_count();
    }
}