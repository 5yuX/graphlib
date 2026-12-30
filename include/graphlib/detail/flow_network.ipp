#pragma once
#include "graphlib/graph.h"
#include <algorithm>
#include <cstddef>
#include <functional>
#include <graphlib/flow_network.h>

namespace graphlib {
template<class Storage, class Capacity>
requires std::derived_from<Storage, DirectedGraph> &&
         std::integral<Capacity> &&
         (!std::same_as<Capacity, bool>)
inline auto FlowNetwork<Storage, Capacity>::maximum_flow_Dinic(
    VertexId source, VertexId sink) const -> MaxFlowResult {
    if (!has_vertex(source) || !has_vertex(sink)) throw std::out_of_range("flow source or sink does not exist");
    if (source == sink) throw std::invalid_argument("flow source and sink must differ");

    const auto vs = vertices();
    const std::size_t n = vs.size();
    const Capacity zero = Capacity{0};
    std::unordered_map<VertexId, std::size_t> index;
    index.reserve(n);
    for (std::size_t i = 0; i < n; ++i) index.emplace(vs[i], i);
    const std::size_t s = index.at(source);
    const std::size_t t = index.at(sink);

    struct ResidualArc {
        std::size_t to;
        std::size_t reverse_index;
        Capacity residual;
    };
    struct ForwardLocation {
        std::size_t from;
        std::size_t arc_index;
    };
    std::vector<std::vector<ResidualArc>> residual(n);
    std::unordered_map<EdgeId, ForwardLocation> forward;
    forward.reserve(edge_count());

    MaxFlowResult answer;
    answer.edge_flow.reserve(edge_count());

    // Make an independent forward/reverse residual pair for each original
    // edge ID, including parallel and antiparallel original edges.
    for (EdgeId id : edge_ids()) {
        const Edge e = edge(id);
        const Capacity c = capacity(id); validate_capacity(c);
        answer.edge_flow.emplace(id, zero);

        if (e.u == e.v || c == zero) continue;

        const std::size_t u = index.at(e.u);
        const std::size_t v = index.at(e.v);
        const std::size_t u_pos = residual[u].size();
        const std::size_t v_pos = residual[v].size();
        residual[u].push_back(ResidualArc{v, v_pos, c});
        residual[v].push_back(ResidualArc{u, u_pos, zero});
        forward.emplace(id, ForwardLocation{u, u_pos});
    }

    const std::size_t unseen = std::numeric_limits<std::size_t>::max();
    std::vector<std::size_t> level(n, unseen);
    std::vector<std::size_t> current(n, 0);

    auto bfs = [&]() -> bool {
        std::fill(level.begin(), level.end(), unseen);
        std::queue<std::size_t> q;
        level[s] = 0; q.push(s);
        while (!q.empty()) {
            const std::size_t v = q.front(); q.pop();
            for (const auto& arc : residual[v]) {
                if (arc.residual == zero || level[arc.to] != unseen) continue;
                level[arc.to] = level[v] + 1;
                q.push(arc.to);
            }
        }
        return level[t] != unseen;
    };
    // Blocking flow on the current level graph.
    auto dfs = [&](auto&& self, std::size_t v, Capacity bound) -> Capacity {
        if (v == t) return bound;
        if (bound == zero) return zero;

        for (std::size_t& i = current[v]; i < residual[v].size(); ++i) {
            auto& arc = residual[v][i];
            if (arc.residual == zero || level[arc.to] != level[v] + 1) continue;

            const Capacity pushed = self( self, arc.to, std::min(bound, arc.residual) );
            if (pushed == zero) continue;

            arc.residual -= pushed;
            residual[arc.to][arc.reverse_index].residual += pushed;
            return pushed;
        }
        return zero;
    };

    while (bfs()) {
        std::fill(current.begin(), current.end(), 0);
        while (true) {
            const Capacity pushed = dfs( dfs, s, std::numeric_limits<Capacity>::max() );
            if (pushed == zero) break;
            if (pushed > std::numeric_limits<Capacity>::max() - answer.value)
                throw std::overflow_error("max flow value exceeds Capacity range");
            answer.value += pushed;
        }
    }

    // After the last BFS, level != unseen is exactly the source side
    // reachable from s in the final residual network.
    for (std::size_t i = 0; i < n; ++i) {
        if (level[i] != unseen) answer.source_side.insert(vs[i]);
        else answer.sink_side.insert(vs[i]);
    }
    for (EdgeId id : edge_ids()) {
        auto loc = forward.find(id);
        if (loc != forward.end()) {
            const Capacity c = capacity(id);
            const auto& fwd = residual[loc->second.from][loc->second.arc_index];
            answer.edge_flow.at(id) = c - fwd.residual;
        }
        const Edge e = edge(id);
        if (answer.source_side.contains(e.u) && answer.sink_side.contains(e.v)) {
            answer.cut_edges.push_back(id);
            const Capacity c = capacity(id);
            if (c > std::numeric_limits<Capacity>::max() - answer.cut_capacity) throw std::overflow_error("min cut capacity exceeds Capacity range");
            answer.cut_capacity += c;
        }
    }
    if (answer.cut_capacity != answer.value) throw std::logic_error("max-flow min-cut invariant violated");
    return answer;
}

    template<class Storage, class Capacity>
    requires std::derived_from<Storage, DirectedGraph> &&
         std::integral<Capacity> &&
         (!std::same_as<Capacity, bool>)
    inline auto FlowNetwork<Storage, Capacity>::maximum_flow_Ford_Fulkerson
    (VertexId source, VertexId sink) const -> MaxFlowResult{
        if (!has_vertex(source) || !has_vertex(sink)) throw std::out_of_range("flow source or sink does not exist");
        if (source == sink) throw std::invalid_argument("flow source and sink must differ");

        const Capacity zero = Capacity{0};
        const auto vs = vertices();
        const std::size_t n = vs.size();

        std::unordered_map<VertexId, std::size_t> index;
        index.reserve(n);
        for (std::size_t i = 0; i < n; ++i) index.emplace(vs[i], i);
        const std::size_t s = index.at(source);
        const std::size_t t = index.at(sink);

        struct ResidualArc {
            std::size_t to;
            std::size_t reverse_index;
            Capacity residual;
            EdgeId id;
            bool to_;
        };        
        std::vector<std::vector<ResidualArc>> residual(n);

        MaxFlowResult ans;
        ans.edge_flow.reserve(edge_count());
        for (EdgeId id : edge_ids()) {            
            const Edge e = edge(id);
            const Capacity c = capacity(id); validate_capacity(c);
            ans.edge_flow.emplace(id, zero);
            if (e.u == e.v || c == zero) continue;

            const std::size_t u = index.at(e.u);
            const std::size_t v = index.at(e.v);
            const std::size_t u_pos = residual[u].size();
            const std::size_t v_pos = residual[v].size();
            residual[u].push_back(ResidualArc{v, v_pos, c, id ,1});
            residual[v].push_back(ResidualArc{u, u_pos, zero,id ,0});
        }
        std::vector<bool> visited(n, false);
        std::function<Capacity(std::size_t v,Capacity bound)> dfs = 
        [&](std::size_t v, Capacity bound) ->Capacity {
            if(v==t)return bound;
            if(bound == zero )return  zero;
            visited[v]=true;
            for(std::size_t i=0;i<residual[v].size(); i++) {                
                auto& arc=residual[v][i];
                if(arc.residual == zero)continue;           
                if(visited[arc.to])     continue;
                Capacity push = dfs(arc.to,std::min(bound, arc.residual ));
                if(push== zero )continue;
                if( arc.to_ ) ans.edge_flow.at(arc.id) +=push;
                else ans.edge_flow.at(arc.id) -=push;
                arc.residual -= push;
                residual[arc.to][arc.reverse_index].residual +=push;
                return push;
            }
            return zero;
        };
        Capacity pushed = dfs(s,std::numeric_limits<Capacity>::max());
        while (pushed!=zero) {
            if (pushed > std::numeric_limits<Capacity>::max() - ans.value) throw std::overflow_error("max flow value exceeds Capacity range");
            
            ans.value+=pushed;
            std::fill(visited.begin(), visited.end(), false);
            pushed=dfs(s,std::numeric_limits<Capacity>::max());
        }
        return ans;
    }
} // namespace graphlib
