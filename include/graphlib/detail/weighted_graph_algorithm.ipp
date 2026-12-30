#pragma once
#include "graphlib/graph.h"
#include "graphlib/weighted_graph.h"

#include <queue>
#include <cmath>
#include <functional>
#include <limits>
#include <set>
#include <stdexcept>
#include <type_traits>
#include <concepts>
#include <numeric>
#include <type_traits>


namespace graphlib::detail {
    template<class W>
    inline W checked_distance_add(W a, W b) {
        if constexpr (std::is_integral_v<W>) {
            if constexpr (std::is_signed_v<W>) {
                if ((b > W{0} && a > std::numeric_limits<W>::max() - b) ||
                    (b < W{0} && a < std::numeric_limits<W>::min() - b))
                    throw std::overflow_error( "distance addition overflow" );
            } else {
                if (a > std::numeric_limits<W>::max() - b)
                    throw std::overflow_error( "distance addition overflow" );
            }
        }
        W result = a + b;
        if constexpr (std::is_floating_point_v<W>) {
            if (!std::isfinite(result))
                throw std::overflow_error( "non-finite distance" );
        }
        return result;
    }
    template<class W>
    inline W checked_distance_sub(W a, W b) {
        if constexpr (std::is_integral_v<W>) {
            if constexpr (std::is_signed_v<W>) {
                if ((b > W{0} && a < std::numeric_limits<W>::min() + b) ||
                    (b < W{0} && a > std::numeric_limits<W>::max() + b))
                    throw std::overflow_error( "distance subtraction overflow" );
            } else {
                if (a < b)
                    throw std::overflow_error( "distance subtraction overflow" );
            }
        }
        W result = a - b;
        if constexpr (std::is_floating_point_v<W>) {
            if (!std::isfinite(result))
                throw std::overflow_error( "non-finite distance" );
        }
        return result;
    }
} // namespace graphlib::detail
namespace graphlib {    
    template<class Storage, class Weight>
    requires GraphStorage<Storage>
    inline auto WeightedGraph<Storage, Weight>::shortest_distance_Bellman_Ford(VertexId s) const
        -> DistanceMap {
        static_assert(std::is_arithmetic_v<Weight> && !std::is_same_v<Weight,bool>,
            "numeric weights required");
        if(!has_vertex(s))throw std::out_of_range("source vertex not found");

        DistanceMap d;
        d.emplace(s,Weight{0});
        const auto vr=vertices();
        for(std::size_t i=0;i<vr.size();++i){
            bool changed=false;
            for(auto u:vr){
                if(!d.contains(u))continue;
                for(auto id:outgoing_edges(u)){
                    VertexId v=target(u,id);
                    Weight wt=weight(id);
                    if constexpr(std::is_floating_point_v<Weight>)
                        if(!std::isfinite(wt))throw std::invalid_argument("non-finite edge weight");
                    Weight nd=detail::checked_distance_add(d.at(u),wt);
                    if(d.contains(v) && d.at(v)<=nd)continue;
                    if(i==vr.size()-1)throw std::domain_error("negative cycle detected");
                    d[v]=nd;
                    changed=true;
                }
            }
            if(!changed)break;
        }
        return d;
    }
    template<class Storage, class Weight>
    requires GraphStorage<Storage>
    inline std::unordered_map<VertexId, Weight>  
    WeightedGraph<Storage, Weight>::shortest_distance_Dijkstra(VertexId u) const {
        static_assert(std::is_arithmetic_v<Weight> && !std::is_same_v<Weight, bool>,
            "Dijkstra requires a numeric weight type" );
        if (!has_vertex(u))
            throw std::out_of_range("source vertex not found");

        std::unordered_map<VertexId, Weight>dis;
        dis.insert({u,0});
        using Node = std::pair<Weight, VertexId>;
        std::priority_queue< Node, std::vector<Node>, std::greater<Node> > Q;
        Q.push({0,u});
        while (!Q.empty()) {
            auto [dv, v]  =Q.top();
            Q.pop();
            if (dv > dis.at(v)) continue;
            for(auto id:outgoing_edges(v)){
                Weight wt = weight(id);                
                if (wt < Weight{0}) {
                    throw std::invalid_argument( "Dijkstra requires nonnegative weights" );
                }
                if constexpr (std::is_floating_point_v<Weight>) {
                    if (!std::isfinite(wt))
                        throw std::invalid_argument( "non-finite edge weight" );
                }
                if constexpr (std::is_integral_v<Weight>) {
                    if (dv > std::numeric_limits<Weight>::max() - wt)
                        throw std::overflow_error( "shortest distance overflow" );
                }                
                Edge ed = edge(id);
                VertexId w =ed.u==v?ed.v:ed.u;
                Weight nd = dv + wt;
                if constexpr (std::is_floating_point_v<Weight>) {
                    if (!std::isfinite(nd))
                        throw std::overflow_error( "shortest distance overflow" );
                }
                auto it = dis.find(w);
                if (it == dis.end()|| nd < it->second) {
                    dis[w] = nd;
                    Q.push({nd, w});
                }
            }
        }
        return dis;
    }    
    template<class Storage, class Weight>
    requires GraphStorage<Storage>
    inline auto WeightedGraph<Storage, Weight>::
    shortest_distance_Floyd_Warshall() const
        -> AllPairsDistances {
        static_assert(std::is_arithmetic_v<Weight> &&!std::is_same_v<Weight, bool>,
            "numeric weights required");

        auto vr = vertices();
        AllPairsDistances dis;
        dis.reserve(vr.size());

        for (auto u : vr) dis[u].emplace(u, Weight{0});
        for (auto u : vr) {
            auto& row = dis.at(u);
            for (auto id : outgoing_edges(u)) {
                Weight wt = weight(id);
                if constexpr (std::is_floating_point_v<Weight>) {
                    if (!std::isfinite(wt))
                        throw std::invalid_argument( "non-finite edge weight" );
                }
                Edge ed = edge(id);
                VertexId v = ed.u == u ? ed.v : ed.u;
                auto [it, inserted] = row.try_emplace(v, wt);
                if (!inserted && wt < it->second)it->second = wt;
            }
        }
        for (auto k : vr) {
           const DistanceMap row_k = dis.at(k);
            for (auto i : vr) {
                auto& row_i = dis.at(i);
                auto ik = row_i.find(k);
                if (ik == row_i.end()) continue;
                Weight dik = ik->second;
                for (const auto& [j, dkj] : row_k) {
                    Weight nd = detail::checked_distance_add(dik, dkj);
                    auto [it, inserted] = row_i.try_emplace(j, nd);
                    if (!inserted && nd < it->second) it->second = nd;
                }
            }
            for (auto v : vr) 
                if (dis.at(v).at(v) < Weight{0})
                    throw std::domain_error( "negative cycle detected" );            
        }
        return dis;
    }
    template<class Storage, class Weight>
    requires GraphStorage<Storage>
    inline auto
    WeightedGraph<Storage, Weight>::
    shortest_distance_Johnson() const
        -> AllPairsDistances {
        static_assert( std::is_arithmetic_v<Weight> && !std::is_same_v<Weight, bool>,
            "numeric weights required");

        const auto vr = vertices();

        AllPairsDistances dis;
        dis.reserve(vr.size());

        if (vr.empty())return dis;

        std::unordered_map<VertexId, Weight> h;
        h.reserve(vr.size());

        for (auto v : vr) h.emplace(v, Weight{0});

        for (size_t i = 1; i < vr.size(); ++i) {
            bool changed = false;
            for (auto v : vr) {
                for (auto id : outgoing_edges(v)) {
                    Edge ed = edge(id);
                    VertexId w = ed.u == v ? ed.v : ed.u;
                    Weight wt = weight(id);
                    if constexpr ( std::is_floating_point_v<Weight> ) {
                        if (!std::isfinite(wt))
                            throw std::invalid_argument( "non-finite edge weight" );
                    }
                    Weight nd = detail::checked_distance_add( h.at(v), wt );
                    if (nd < h.at(w)) {
                        h.at(w) = nd;
                        changed = true;
                    }
                }
            }
            if (!changed) break;
        }
        for (auto v : vr) {
            for (auto id : outgoing_edges(v)) {
                Edge ed = edge(id);
                VertexId w = ed.u == v ? ed.v : ed.u;
                Weight wt = weight(id);
                if constexpr ( std::is_floating_point_v<Weight> ) {
                    if (!std::isfinite(wt))
                        throw std::invalid_argument( "non-finite edge weight" );
                }
                Weight nd = detail::checked_distance_add( h.at(v), wt );
                if (nd < h.at(w))
                    throw std::domain_error( "negative cycle detected" );
            }
        }

        using Node = std::pair<Weight, VertexId>;
        for (auto s : vr) {
            DistanceMap d;
            std::priority_queue< Node, std::vector<Node>, std::greater<Node> > Q;
            d.emplace(s, Weight{0});
            Q.push({Weight{0}, s});
            while (!Q.empty()) {
                auto [dv, v] = Q.top();
                Q.pop();
                if (dv > d.at(v)) continue;
                for (auto id : outgoing_edges(v)) {
                    Edge ed = edge(id);
                    VertexId w = ed.u == v ? ed.v : ed.u;
                    Weight wt = detail::checked_distance_sub(
                        detail::checked_distance_add(
                            weight(id), h.at(v)
                        ),
                        h.at(w)
                    );
                    if (wt < Weight{0})
                        throw std::logic_error( "negative reweighted edge" );
                    Weight nd = detail::checked_distance_add( dv, wt );
                    auto it = d.find(w);
                    if (it == d.end() || nd < it->second) {
                        d[w] = nd;
                        Q.push({nd, w});
                    }
                }
            }
            auto& row = dis[s];
            for (const auto& [v, dv] : d) {
                Weight original =
                    detail::checked_distance_add(
                        detail::checked_distance_sub(
                            dv, h.at(s)
                        ),
                        h.at(v)
                    );
                row.emplace(v, original);
            }
        }
        return dis;
    }
    template<class Storage, class Weight>
    requires GraphStorage<Storage>    
    inline std::vector<EdgeId> WeightedGraph<Storage, Weight>::
    minimum_spanning_tree_Prim() const requires std::derived_from<Storage, Graph> {
        const auto vr = vertices();
        if (vr.empty()) return {};
        if constexpr (std::is_floating_point_v<Weight>) {
            for (EdgeId id : edge_ids())
                if (!std::isfinite(weight(id)))
                    throw std::invalid_argument("Prim requires finite edge weights");
        }

        std::vector<EdgeId> t;
        std::set<std::pair<Weight, VertexId>> mw;
        std::unordered_map<VertexId, EdgeId> p;
        std::unordered_set<VertexId> Q(vr.begin(), vr.end());
        mw.emplace(Weight{0}, vr.front());
        while (!Q.empty()) {
            if (mw.empty())
                throw std::domain_error("minimum spanning tree requires a connected graph");
            VertexId v = mw.begin()->second;
            mw.erase(mw.begin());
            Q.erase(v);
            if (v != vr.front()) t.push_back(p.at(v));
            for (EdgeId id : outgoing_edges(v)) {
                VertexId u = target(v, id);
                if (!Q.contains(u)) continue;
                auto it = p.find(u);
                if (it != p.end()) {
                    const auto& old = weight(it->second);
                    if (!(weight(id) < old)) continue;
                    mw.erase({old, u});
                }
                p[u] = id;
                mw.emplace(weight(id), u);
            }
        }
        return t;
    }
    template<class Storage, class Weight>
    requires GraphStorage<Storage>
    inline std::vector<EdgeId> WeightedGraph<Storage, Weight>::
    minimum_spanning_tree_Kruskal() const requires std::derived_from<Storage, Graph> {
        static_assert( std::is_arithmetic_v<Weight> && !std::is_same_v<Weight, bool>,
            "Kruskal requires a numeric weight type" );
        auto vr = vertices();
        std::vector<EdgeId> result;
        if (vr.empty()) return result;
        const std::size_t n = vr.size();
        result.reserve(n - 1);
        std::unordered_map<VertexId, std::size_t> index;
        index.reserve(n);

        for (std::size_t i = 0; i < n; ++i)
            index.emplace(vr[i], i);

        struct DSU {
            std::vector<std::size_t> parent;
            std::vector<std::size_t> sz;
            explicit DSU(std::size_t n) : parent(n), sz(n, 1) {
                std::iota( parent.begin(), parent.end(), std::size_t{0} );
            }
            std::size_t find(std::size_t x) {
                while (parent[x] != x) {
                    parent[x] = parent[parent[x]];
                    x = parent[x];
                }
                return x;
            }
            bool unite(std::size_t x, std::size_t y) {
                x = find(x);
                y = find(y);
                if (x == y) return false;
                if (sz[x] < sz[y]) std::swap(x, y);
                parent[y] = x;
                sz[x] += sz[y];
                return true;
            }
        };
        DSU dsu(n);
        auto ids = edge_ids();
        if constexpr (std::is_floating_point_v<Weight>) {
            for (EdgeId id : ids) 
                if (!std::isfinite(weight(id)))
                    throw std::invalid_argument( "Kruskal requires finite edge weights" );
        }
        std::sort( ids.begin(), ids.end(),
            [&](EdgeId a, EdgeId b) {
                const Weight& wa = weight(a);
                const Weight& wb = weight(b);
                if (wa < wb) return true;
                if (wb < wa) return false;
                return a < b;
            }
        );
        for (EdgeId id : ids) {
            Edge ed = edge(id);
            std::size_t u = index.at(ed.u);
            std::size_t v = index.at(ed.v);
            if (!dsu.unite(u, v)) continue;
            result.push_back(id);
            if (result.size() == n - 1) break;
        }
        if (result.size() != n - 1)
            throw std::domain_error( "minimum spanning tree requires a connected graph" );
        return result;
    }   
}