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
#include <vector>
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

void dfsap(const Graph* g,VertexId& root,bool deep,VertexId& u,EdgeId& pa,
    std::unordered_set<EdgeId>&M,std::unordered_set<VertexId>&visited,
    std::unordered_set<VertexId>&saturated,std::vector<EdgeId>& P){
    visited.insert(u);
    if(!saturated.contains(u) && u!=root){
        P.push_back(pa);
        return;
    }else {
        for(auto edid:g->incident_edges(u)){
            Edge ed=g->edge(edid);
            VertexId v = ed.u==u?ed.v:ed.u;
            if(!visited.contains(v) && (deep^M.contains(edid))){
                auto P_copy=P;
                if(u!=root)P_copy.push_back(pa);
                detail::dfsap(g, root, !deep, v, edid, M, visited, saturated, P_copy);
                if(!P_copy.empty()){
                    P=std::move(P_copy);
                    return;
                }
            }
        }
    }
    P.clear();
    return;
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
    inline std::vector<VertexId> Graph::cutting_vertexs()const{                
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
    inline std::vector<VertexId> Graph::shortest_walk(VertexId s,VertexId e) const{
        if (!has_vertex(s) || !has_vertex(e)) 
            throw std::out_of_range("vertex does not exist");

        std::vector<VertexId>r;
        if(s==e)return {s};
        std::unordered_map<VertexId, VertexId> p;
        std::queue<VertexId>Q;
        Q.push(s);
        p[s]=s;
        std::function<bool()> bfs = [&]() -> bool {
            if (Q.empty()) return false;
            VertexId cur = Q.front();
            Q.pop();
            for (VertexId x : neighbors(cur)) {
                if (p.contains(x)) continue;
                p[x] = cur;
                if (x == e) return true;
                Q.push(x);
            }
            return bfs();
        };
        if (!bfs()) return {};
        for (VertexId v = e; v != s; v = p.at(v))r.push_back(v);
        r.push_back(s);
        std::reverse(r.begin(), r.end());
        return r;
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
                    EdgeId x=0;
                    detail::dfsap(this, u,true, u, x, M, visited, saturated, P);
                    if(!P.empty()){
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
        std::unordered_set<EdgeId>M;
        std::unordered_set<VertexId>saturated;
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
}