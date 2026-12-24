#pragma once

#include "graphlib/directed_graph.h"

namespace graphlib {

class DirectedAdjacencyListGraph : public DirectedGraph {
private:
    std::unordered_map<VertexId, std::vector<EdgeId>> out_, in_;
    std::unordered_map<EdgeId, Edge> edges_;
    EdgeId next_id_ = 0;

public:
    std::size_t vertex_count() const noexcept override { return out_.size(); }
    std::size_t edge_count() const noexcept override { return edges_.size(); }
    bool has_vertex(VertexId v) const noexcept override { return out_.contains(v); }
    bool has_edge_id(EdgeId id) const noexcept override { return edges_.contains(id); }
    std::vector<VertexId> vertices() const override {
        std::vector<VertexId> result;
        result.reserve(out_.size());
        for (const auto& [v, ids] : out_) result.push_back(v);
        return result;
    }
    std::vector<EdgeId> edge_ids() const override {
        std::vector<EdgeId> result;
        result.reserve(edges_.size());
        for (const auto& [id, e] : edges_) result.push_back(id);
        return result;
    }
    Edge edge(EdgeId id) const override { return edges_.at(id); }
    std::vector<EdgeId> out_edges(VertexId v) const override { return out_.at(v); }
    std::vector<EdgeId> in_edges(VertexId v) const override { return in_.at(v); }
    void clear() override {
        out_.clear(); in_.clear(); edges_.clear();
        next_id_=0;
    }
protected:
    void do_add_vertex(VertexId v) override {
        out_.try_emplace(v);
        try { in_.try_emplace(v); }
        catch (...) { out_.erase(v); throw; }
    }
    EdgeId do_add_edge(VertexId u, VertexId v) override {
        if (next_id_ == std::numeric_limits<EdgeId>::max())
            throw std::overflow_error("EdgeId exhausted");
        EdgeId id = next_id_;
        edges_.emplace(id, Edge{u, v});
        try { out_.at(u).push_back(id); }
        catch (...) { edges_.erase(id); throw; }
        try { in_.at(v).push_back(id); }
        catch (...) { out_.at(u).pop_back(); edges_.erase(id); throw; }
        ++next_id_;
        return id;
    }
    void do_remove_edge(EdgeId id) override {
        Edge e = edges_.at(id);
        std::erase(out_.at(e.u), id);
        std::erase(in_.at(e.v), id);
        edges_.erase(id);
    }
    void do_remove_vertex(VertexId v) override {
        out_.erase(v);
        in_.erase(v);
    }
};
} // namespace graphlib
