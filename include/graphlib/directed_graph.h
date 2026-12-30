#pragma once

#include <graphlib/graph.h>

#include <algorithm>
#include <limits>
#include <map>
#include <stdexcept>
#include <utility>
#include <vector>
namespace graphlib {
//有向无权图
class DirectedGraph {
public:
    virtual ~DirectedGraph() = default;
    AdjacencyList adjacency_list() const { return detail::adjacency_list(*this, true); }
    AdjacencyMatrix adjacency_matrix() const { return detail::adjacency_matrix(*this, true); }
    bool add_vertex(VertexId v) {
        if (has_vertex(v)) return false;
        do_add_vertex(v);
        return true;
    }
    EdgeId add_edge(VertexId u, VertexId v) {
        if (!has_vertex(u) || !has_vertex(v))
            throw std::out_of_range("edge endpoint does not exist");
        return do_add_edge(u, v);
    }
    bool remove_edge(EdgeId id) {
        if (!has_edge_id(id)) return false;
        do_remove_edge(id);
        return true;
    }
    bool remove_vertex(VertexId v) {
        if (!has_vertex(v)) return false;     
        std::unordered_set<EdgeId> ids;
        for (EdgeId id : out_edges(v)) ids.insert(id);
        for (EdgeId id : in_edges(v)) ids.insert(id);
        for (EdgeId id : ids) do_remove_edge(id);
        do_remove_vertex(v);
        return true;
    }
    std::size_t remove_edges(VertexId u, VertexId v) {
        if (!has_vertex(u) || !has_vertex(v)) return 0;
        std::size_t count = 0;
        for (EdgeId id : out_edges(u)) {
            if (edge(id).v == v) {
                do_remove_edge(id);
                ++count;
            }
        }
        return count;
    }
    virtual void clear() = 0;
    virtual std::size_t vertex_count() const noexcept = 0;
    virtual std::size_t edge_count() const noexcept = 0;
    virtual bool has_vertex(VertexId v) const noexcept = 0;
    virtual bool has_edge_id(EdgeId id) const noexcept = 0;
    virtual std::vector<VertexId> vertices() const = 0;
    virtual std::vector<EdgeId> edge_ids() const = 0;
    virtual Edge edge(EdgeId id) const = 0;
    virtual std::vector<EdgeId> out_edges(VertexId v) const = 0;
    virtual std::vector<EdgeId> in_edges(VertexId v) const = 0;
    bool empty() const noexcept { return vertex_count() == 0; }
    virtual bool has_edge(VertexId u, VertexId v) const {
        if (!has_vertex(u) || !has_vertex(v)) return false;
        for (EdgeId id : out_edges(u)) {
            if (edge(id).v == v) return true;
        }
        return false;
    }
    virtual std::size_t edge_multiplicity(VertexId u, VertexId v) const {
        if (!has_vertex(u) || !has_vertex(v)) return 0;
        std::size_t count = 0;
        for (EdgeId id : out_edges(u)) 
            if (edge(id).v == v) ++count;        
        return count;
    }
    std::size_t out_degree(VertexId v) const { return out_edges(v).size(); }
    std::size_t in_degree(VertexId v) const { return in_edges(v).size(); }
    std::size_t degree(VertexId v) const { return in_degree(v) + out_degree(v); }
    std::vector<EdgeId> incident_edges(VertexId v) const {
        std::unordered_set<EdgeId> result;
        for (EdgeId id : out_edges(v)) result.insert(id);
        for (EdgeId id : in_edges(v)) result.insert(id);
        return {result.begin(), result.end()};
    }
    std::vector<VertexId> neighbors(VertexId v) const {
        std::unordered_set<VertexId> seen;
        for (EdgeId id : out_edges(v)) seen.insert(edge(id).v);
        return {seen.begin(), seen.end()};
    }
    void vertex_induced_subgraph_into(
        const std::vector<VertexId>& selected, DirectedGraph& out) const {
        if (&out == this) throw std::invalid_argument("output aliases input");
        std::unordered_set<VertexId> chosen;
        for (VertexId v : selected) {
            if (!has_vertex(v)) throw std::out_of_range("selected vertex does not exist");
            chosen.insert(v);
        }
        out.clear();
        for (VertexId v : chosen) out.add_vertex(v);
        for (EdgeId id : edge_ids()) {
            Edge e = edge(id);
            if (chosen.contains(e.u) && chosen.contains(e.v)) out.add_edge(e.u, e.v);
        }
    }
    void edge_induced_subgraph_into(
        const std::vector<EdgeId>& selected, DirectedGraph& out) const {
        if (&out == this) throw std::invalid_argument("output aliases input");
        for (EdgeId id : selected) 
            if (!has_edge_id(id)) throw std::out_of_range("selected edge does not exist");        
        out.clear();
        std::unordered_set<EdgeId> seen;
        for (EdgeId id : selected) {
            if (!seen.insert(id).second) continue;
            Edge e = edge(id);
            out.add_vertex(e.u);
            out.add_vertex(e.v);
            out.add_edge(e.u, e.v);
        }
    }
    void complement_into(DirectedGraph& out) const {
        if (&out == this) throw std::invalid_argument("output aliases input");
        out.clear();
        auto vs = vertices();
        for (VertexId v : vs) out.add_vertex(v);
        for (VertexId u : vs)
            for (VertexId v : vs)
                if (u != v && !has_edge(u,v)) out.add_edge(u,v);
    }
    void union_into(const DirectedGraph& other, DirectedGraph& out) const {
        if (&out == this || &out == &other)
            throw std::invalid_argument("output aliases input");
        using Key = std::pair<VertexId, VertexId>; // ordered arc endpoints
        std::map<Key, std::size_t> counts;
        for (EdgeId id : edge_ids()) {
            Edge e = edge(id);
            ++counts[{e.u,e.v}];
        }
        std::map<Key, std::size_t> other_counts;
        for (EdgeId id : other.edge_ids()) {
            Edge e = other.edge(id);
            ++other_counts[{e.u,e.v}];
        }
        for (const auto& [k,c] : other_counts) counts[k] = std::max(counts[k],c);
        out.clear();
        for (VertexId v : vertices()) out.add_vertex(v);
        for (VertexId v : other.vertices()) out.add_vertex(v);
        for (const auto& [k,c] : counts)
            for (std::size_t i=0; i<c; ++i) out.add_edge(k.first,k.second);
    }
    void intersection_into(const DirectedGraph& other, DirectedGraph& out) const {
        if (&out == this || &out == &other)
            throw std::invalid_argument("output aliases input");
        using Key = std::pair<VertexId, VertexId>;
        std::map<Key, std::size_t> counts;
        for (EdgeId id : edge_ids()) {
            Edge e = edge(id);
            ++counts[{e.u,e.v}];
        }
        out.clear();
        for (VertexId v : vertices())
            if (other.has_vertex(v)) out.add_vertex(v);
        for (const auto& [k,c] : counts) {
            std::size_t n = std::min(c,other.edge_multiplicity(k.first,k.second));
            for (std::size_t i=0; i<n; ++i) out.add_edge(k.first,k.second);
        }
    }
    VertexRemap disjoint_union_into(const DirectedGraph& other, DirectedGraph& out) const {
        if (&out == this || &out == &other)
            throw std::invalid_argument("output aliases input");
        auto l = vertices(), r = other.vertices();
        const std::size_t max_n = static_cast<std::size_t>(
            static_cast<std::uintmax_t>(std::numeric_limits<VertexId>::max()) + 1ULL);
        if (l.size() > max_n || r.size() > max_n - l.size())
            throw std::overflow_error("too many vertices for VertexId");
        out.clear();
        VertexRemap remap;
        for (std::size_t i=0; i<l.size(); ++i) {
            auto id = static_cast<VertexId>(i);
            remap.left.emplace(l[i],id);
            out.add_vertex(id);
        }
        for (std::size_t i=0; i<r.size(); ++i) {
            auto id = static_cast<VertexId>(i+l.size());
            remap.right.emplace(r[i],id);
            out.add_vertex(id);
        }
        for (EdgeId id : edge_ids()) {
            Edge e = edge(id);
            out.add_edge(remap.left.at(e.u),remap.left.at(e.v));
        }
        for (EdgeId id : other.edge_ids()) {
            Edge e = other.edge(id);
            out.add_edge(remap.right.at(e.u),remap.right.at(e.v));
        }
        return remap;
    }
    VertexRemap join_into(const DirectedGraph& other, DirectedGraph& out) const {
        auto remap = disjoint_union_into(other,out);
        for (VertexId u : vertices())
            for (VertexId v : other.vertices()) {
                out.add_edge(remap.left.at(u),remap.right.at(v));
                out.add_edge(remap.right.at(v),remap.left.at(u));
            }
        return remap;
    }
    // 沿出弧遍历，弱连通性判定忽略方向
    std::vector<VertexId> dfs_order() const;
    std::vector<VertexId> bfs_order() const;
    std::vector<VertexId> shortest_walk(VertexId s,VertexId e) const;
    bool is_reachable(VertexId s,VertexId e) const;
    bool is_weakly_connected() const;
    bool is_strongly_connected() const;
    // 缩点返回原顶点到分量编号的映射
    std::unordered_map<VertexId,VertexId> condensation_into(DirectedGraph& out) const;
    //强连通分支
    std::vector<std::vector<VertexId>> strongly_connected_component_Tarjan () const;
protected:
    DirectedGraph() = default;
    DirectedGraph(const DirectedGraph&) = default;
    DirectedGraph(DirectedGraph&&) = default;
    DirectedGraph& operator=(const DirectedGraph&) = default;
    DirectedGraph& operator=(DirectedGraph&&) = default;

    virtual void do_add_vertex(VertexId v) = 0;
    virtual EdgeId do_add_edge(VertexId u, VertexId v) = 0;
    virtual void do_remove_edge(EdgeId id) = 0;
    virtual void do_remove_vertex(VertexId v) = 0;
};

} // namespace graphlib
#include <graphlib/detail/directed_graph_algorithm.ipp>