#pragma once
#include "graphlib/weighted_graph.h"

namespace graphlib {
//为了避免舍入误差等的处理,目前,流网络不支持浮点数容量
    template<class Storage, class Capacity>
requires std::derived_from<Storage, DirectedGraph> &&
         std::integral<Capacity> &&
         (!std::same_as<Capacity, bool>)
class FlowNetwork {
public:
    using storage_type = Storage;
    using capacity_type = Capacity;

    struct MaxFlowResult {
        Capacity value = Capacity{0};
        std::unordered_map<EdgeId, Capacity> edge_flow;
        std::unordered_set<VertexId> source_side;
        std::unordered_set<VertexId> sink_side;
        std::vector<EdgeId> cut_edges;
        Capacity cut_capacity = Capacity{0};
    };

    FlowNetwork() = default;
    explicit FlowNetwork(WeightedGraph<Storage, Capacity> graph): graph_(std::move(graph)) {
        for (EdgeId id : graph_.edge_ids())  validate_capacity(graph_.weight(id));
    }
    bool add_vertex(VertexId v) {return graph_.add_vertex(v); };
    EdgeId add_edge(VertexId u, VertexId v, Capacity capacity){
        validate_capacity(capacity);
        return graph_.add_edge(u, v, capacity);
    }
    bool remove_edge(EdgeId id){ return graph_.remove_edge(id); }
    std::size_t remove_edges(VertexId u, VertexId v) { return graph_.remove_edges(u, v);};
    bool remove_vertex(VertexId v) { return graph_.remove_vertex(v);};
    void clear() { graph_.clear();};
    Capacity capacity(EdgeId id) const { return graph_.weight(id);};
    void set_capacity(EdgeId id, Capacity c) {
        validate_capacity(c);
        graph_.set_weight(id, c);
    };
    // Read-only graph interface
    std::size_t vertex_count() const noexcept { return graph_.vertex_count(); }
    std::size_t edge_count() const noexcept { return graph_.edge_count(); }
    bool has_vertex(VertexId v) const noexcept { return graph_.has_vertex(v); }
    bool has_edge_id(EdgeId id) const noexcept { return graph_.has_edge_id(id); }
    bool has_edge(VertexId u, VertexId v) const { return graph_.has_edge(u,v); }
    std::size_t edge_multiplicity(VertexId u, VertexId v) const { return graph_.edge_multiplicity(u,v); }
    std::vector<VertexId> vertices() const { return graph_.vertices(); }
    std::vector<EdgeId> edge_ids() const { return graph_.edge_ids(); }
    Edge edge(EdgeId id) const { return graph_.edge(id); }
    std::vector<EdgeId> out_edges(VertexId v) const { return graph_.graph().out_edges(v); }
    std::vector<EdgeId> in_edges(VertexId v) const { return graph_.graph().in_edges(v); }
    std::vector<EdgeId> incident_edges(VertexId v) const { return graph_.incident_edges(v); }
    const WeightedGraph<Storage, Capacity>& graph() const noexcept { return  graph_;};
    //算法:
    MaxFlowResult maximum_flow_Dinic(VertexId source, VertexId sink) const;
    //仅计算最大流,不输出最小割
    MaxFlowResult maximum_flow_Ford_Fulkerson(VertexId source, VertexId sink) const;

private:
    WeightedGraph<Storage, Capacity> graph_;
    static void validate_capacity(Capacity c) {
        if constexpr (std::signed_integral<Capacity>) 
            if (c < Capacity{0}) throw std::invalid_argument("flow capacity must be nonnegative");    
    }
};
} // namespace graphlib

#include "detail/flow_network.ipp"
