#pragma once

#include <graphlib/graph.h>
#include <graphlib/directed_graph.h>

#include <concepts>
#include <cstddef>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace graphlib {

template<class Storage>
concept GraphStorage =
    std::derived_from<Storage, Graph> ||
    std::derived_from<Storage, DirectedGraph>;
template<class Storage, class Weight>
requires GraphStorage<Storage>
class WeightedGraph {
private:
    Storage storage_;
    std::unordered_map<EdgeId, Weight> weights_;

public:
    using storage_type = Storage;
    using weight_type = Weight;

    WeightedGraph() = default;
    explicit WeightedGraph(Storage storage) : storage_(std::move(storage)) {
        if (storage_.edge_count() != 0) throw std::invalid_argument( "initial storage must have no edges" );
    }

    bool add_vertex(VertexId v) { return storage_.add_vertex(v); }
    EdgeId add_edge( VertexId u, VertexId v, Weight w ) {
        EdgeId id = storage_.add_edge(u, v);
        try {
            if (!weights_.emplace( id, std::move(w)).second) 
                throw std::logic_error( "duplicate live EdgeId" );
        } catch (...) {
            storage_.remove_edge(id);
            throw;
        }
        return id;
    }
    bool remove_edge(EdgeId id) {
        if (!storage_.remove_edge(id)) return false;
        weights_.erase(id);
        return true;
    }
    std::vector<EdgeId> outgoing_edges(VertexId v) const {
    if constexpr (std::derived_from<Storage, DirectedGraph>)
        return storage_.out_edges(v);
    else
        return storage_.incident_edges(v);
    }
    std::vector<EdgeId> incoming_edges(VertexId v) const {
    if constexpr (std::derived_from<Storage, DirectedGraph>)
        return storage_.in_edges(v);
    else
        return storage_.incident_edges(v);
    }
    std::size_t remove_edges( VertexId u, VertexId v ) {
        if (!has_vertex(u) || !has_vertex(v)) return 0;
        std::size_t n = 0;
        for (EdgeId id : outgoing_edges(u)) {
            Edge e = edge(id);
            bool matches;
            if constexpr (std::derived_from<Storage, DirectedGraph>)
                matches = e.u == u && e.v == v;
            else
                matches = (e.u == u && e.v == v) || (e.u == v && e.v == u);
            if (matches) {
                remove_edge(id);
                ++n;
            }
        }
        return n;
    }
    bool remove_vertex(VertexId v) {
        if (!storage_.has_vertex(v)) return false;
        auto ids = storage_.incident_edges(v);
        if (!storage_.remove_vertex(v)) return false;
        for (EdgeId id : ids) weights_.erase(id);
        return true;
    }
    void clear() {
        storage_.clear();
        weights_.clear();
    }
    const Weight& weight(EdgeId id) const { return weights_.at(id); }
    void set_weight(EdgeId id, Weight w) { weights_.at(id) = std::move(w); }
    std::size_t vertex_count() const noexcept { return storage_.vertex_count(); }
    std::size_t edge_count() const noexcept { return storage_.edge_count();}
    bool has_vertex(VertexId v) const noexcept { return storage_.has_vertex(v);}
    bool has_edge_id(EdgeId id) const noexcept { return storage_.has_edge_id(id); }
    bool has_edge(VertexId u, VertexId v) const { return storage_.has_edge(u, v); }
    std::size_t degree(VertexId v) const { return storage_.degree(v); }
    std::size_t edge_multiplicity( VertexId u, VertexId v ) const { return storage_.edge_multiplicity(u, v);}
    std::vector<VertexId> vertices() const { return storage_.vertices(); }
    std::vector<EdgeId> edge_ids() const { return storage_.edge_ids();}
    Edge edge(EdgeId id) const { return storage_.edge(id); }
    std::vector<EdgeId> incident_edges(VertexId v) const { return storage_.incident_edges(v); }
    std::vector<VertexId> neighbors(VertexId v) const { return storage_.neighbors(v);}
    const Storage& graph() const noexcept { return storage_; }
    VertexId target(VertexId from, EdgeId id) const {
        Edge e = edge(id);
        if constexpr (std::derived_from<Storage, DirectedGraph>) {
            if (e.u != from) throw std::invalid_argument("not an outgoing arc");
            return e.v;
        } else {
            if (e.u == from) return e.v;
            if (e.v == from) return e.u;
            throw std::invalid_argument("edge not incident to vertex");
        }
    }
    WeightedGraph vertex_induced_subgraph( const std::vector<VertexId>& selected ) const {
        WeightedGraph result;
        std::unordered_set<VertexId> keep;
        for (VertexId v : selected) {
            if (!has_vertex(v))
                throw std::out_of_range( "selected vertex not found" );
            if (keep.insert(v).second) result.add_vertex(v);
        }
        for (EdgeId id : edge_ids()) {
            Edge e = edge(id);
            if (keep.contains(e.u) && keep.contains(e.v)) {
                result.add_edge( e.u, e.v, weight(id) );
            }
        }
        return result;
    }
    WeightedGraph edge_induced_subgraph( const std::vector<EdgeId>& selected ) const {
        for (EdgeId id : selected) 
            if (!has_edge_id(id)) throw std::out_of_range("selected edge not found");
        WeightedGraph result;
        std::unordered_set<EdgeId> seen;
        for (EdgeId id : selected) {
            if (!seen.insert(id).second) continue;
            Edge e = edge(id);
            result.add_vertex(e.u);
            result.add_vertex(e.v);
            result.add_edge( e.u, e.v, weight(id) );
        }
        return result;
    }

    //赋权图算法部分
    //Dijkstra's algorithm:仅适用于非负权图
    std::unordered_map<VertexId, Weight> shortest_distance_Dijkstra(VertexId u) const ;
    // 单源最短路，检测从源点可达的负权环
    std::unordered_map<VertexId, Weight> shortest_distance_Bellman_Ford(VertexId s) const;
    //全源最短路径:无负权环
    using DistanceMap = std::unordered_map<VertexId, Weight>;
    using AllPairsDistances = std::unordered_map<VertexId, DistanceMap>;
    AllPairsDistances shortest_distance_Floyd_Warshall() const;
    AllPairsDistances shortest_distance_Johnson() const;
    //最小生成树(前提:图连通,图无向)
    std::vector<EdgeId> minimum_spanning_tree_Prim () const requires std::derived_from<Storage, Graph>;
    std::vector<EdgeId> minimum_spanning_tree_Kruskal () const requires std::derived_from<Storage, Graph>;

};
} // namespace graphlib
#include <graphlib/detail/weighted_graph_algorithm.ipp>