#pragma once

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>
#include <unordered_set>
#include <optional>
#include <utility>
namespace graphlib {
    
using VertexId = int;
using EdgeId = std::uint64_t;

using AdjacencyList = std::unordered_map<VertexId, std::vector<VertexId>>;
using AdjacencyMatrix = std::pair<std::vector<VertexId>, std::vector<std::vector<std::size_t>>>;
// 块 -> 面 -> 按边界顺序排列的原顶点编号
using PlanarEmbedding = std::vector<std::vector<std::vector<VertexId>>>;

// 无向无权边
struct Edge {
    VertexId u;
    VertexId v;
};
struct VertexRemap {
    std::unordered_map<VertexId, VertexId> left;
    std::unordered_map<VertexId, VertexId> right;
};
// 无向无权多重图/基类
// 允许自环与重边
class Graph {
public:
    virtual ~Graph() = default;
    //图修改
    // 新顶点返回 true，已存在返回 false
    bool add_vertex(VertexId v);
    // 添加一条边并返回其唯一 ID
    // 端点不存在则抛出 std::out_of_range
    EdgeId add_edge(VertexId u, VertexId v);
    // 删除顶点及其全部关联边
    virtual bool remove_vertex(VertexId v) = 0;
    // 精确删除一条边
    bool remove_edge(EdgeId id);
    // 删除 u、v 之间的全部边，返回删除数量
    std::size_t remove_edges(VertexId u, VertexId v);
    // 清空图
    virtual void clear() = 0;
    //基本查询与枚举接口
    virtual std::size_t vertex_count() const noexcept = 0;
    virtual std::size_t edge_count() const noexcept = 0;
    virtual bool has_vertex(VertexId v) const noexcept = 0;
    virtual bool has_edge_id(EdgeId id) const noexcept = 0;
    virtual std::vector<VertexId> vertices() const = 0;
    virtual std::vector<EdgeId> edge_ids() const = 0;
    // 无效 ID 抛出 std::out_of_range
    virtual Edge edge(EdgeId id) const = 0;
    // 每条关联边返回一次，包括自环
    // 无效顶点抛出 std::out_of_range
    virtual std::vector<EdgeId> incident_edges(VertexId v) const = 0;
    //基本属性
    bool empty() const noexcept;
    virtual bool has_edge(VertexId u, VertexId v) const = 0;
    virtual std::size_t edge_multiplicity( VertexId u, VertexId v ) const = 0;
    // 自环对度数贡献 2
    virtual std::size_t degree(VertexId v) const = 0;
    // 返回不同的邻居顶点，包含自环的自身邻居
    virtual std::vector<VertexId> neighbors(VertexId v) const = 0;
    // 保留重数，自环只记一次，矩阵同时返回行列对应的顶点编号
    AdjacencyList adjacency_list() const;
    AdjacencyMatrix adjacency_matrix() const;
    //子图操作
    virtual void vertex_induced_subgraph_into( const std::vector<VertexId>& selected, Graph& out ) const = 0;
    void edge_induced_subgraph_into( const std::vector<EdgeId>& selected, Graph& out ) const;
    //图的集合运算
    // 底层简单图的补图
    virtual void complement_into(Graph& out) const;
    // 多重图并：边重数取 max
    void union_into( const Graph& other, Graph& out ) const;
    // 多重图交：边重数取 min
    void intersection_into( const Graph& other, Graph& out ) const;
    // 不交并：重新编号两张图的顶点
    VertexRemap disjoint_union_into( const Graph& other, Graph& out ) const;
    // 联：不交并 + 所有跨图顶点对之间添加边
    VertexRemap join_into( const Graph& other, Graph& out ) const;

    //各类算法

    //连通与遍历
    //遍历，返回全部顶点的访问顺序
    std::vector<VertexId> dfs_order() const;
    std::vector<VertexId> bfs_order() const;
    std::vector<std::size_t> degree_sequence() const;
    bool is_tree() const;
    //判断两个顶点是否连通
    bool are_connected(VertexId u, VertexId v) const;
    //判断整个图是否连通
    bool is_connected() const;
    std::size_t vertex_connectivity() const;
    std::size_t edge_connectivity() const;
    //求全部连通分量
    std::vector<std::vector<VertexId>>
    connected_components() const;
    //DFSCV:返回所有图中割点
    std::vector<VertexId> cutting_vertices() const;
    // 求全部割边，返回其 EdgeId
    std::vector<EdgeId> cutting_edges() const;
    //BFS:基础最短路
    std::vector<VertexId> shortest_walk(VertexId s,VertexId e) const;

    //DFSpt:二分图判定(在边集非空时返回空集表明二分图不存在)
    std::unordered_set<VertexId> is_bipartite_graph() const ;    
    bool is_bipartite() const;
    bool has_eulerian_circuit() const;
    bool has_eulerian_trail() const;
    // 边集非空时，空结果表示不存在欧拉迹
    std::vector<EdgeId> eulerian_trail()const;
    std::vector<EdgeId> eulerian_trail_Fleury() const;
    // 以原边编号为键，返回强连通定向后的弧
    std::unordered_map<EdgeId,Edge> strong_orientation() const;

    //DFSBlk:输出图中所有块(一个对边的分割)(每个自环边构成一个块)
    std::vector<std::vector<EdgeId>> blocks() const ;
    //DMP:逐块判定可平面性
    bool is_planar_DMP() const;
    // 底层简单图的逐块嵌入，不可平面时返回 nullopt
    std::optional<PlanarEmbedding> planar_embedding_DMP() const;
    //最大匹配(前提:二分图,不成立则返回空集)
    //基于匈牙利算法
    std::unordered_set<EdgeId> maximum_matching_Hun() const ;
    //基于霍-卡算法
    std::unordered_set<EdgeId> maximum_matching_HK() const ;

    // 非二分图返回 nullopt，空二分图返回空匹配
    std::optional<std::unordered_set<EdgeId>> bipartite_matching() const;
    bool has_perfect_bipartite_matching() const;

    // 一般图最大匹配和最小边覆盖，返回原图边编号
    std::unordered_set<EdgeId> maximum_matching_Blossom() const;
    bool has_perfect_matching() const;
    std::optional<std::unordered_set<EdgeId>> perfect_matching() const;
    std::unordered_set<EdgeId> minimum_edge_cover() const;
    // 二分图最优边染色与一般简单图边染色
    std::unordered_map<EdgeId,int> edge_coloring_DCEC() const;
    std::unordered_map<EdgeId,int> edge_coloring_Misra_Gries() const;

    // 独立、覆盖、支配与染色
    std::unordered_set<EdgeId> maximal_matching() const;
    std::unordered_set<EdgeId> edge_dominating_set() const;
    std::unordered_set<VertexId> independent_set() const;
    std::unordered_set<VertexId> clique() const;
    std::unordered_set<VertexId> vertex_cover() const;
    std::unordered_set<VertexId> dominating_set() const;
    std::unordered_map<VertexId, std::size_t> vertex_coloring() const;

protected:
    Graph() = default;
    // 允许派生类正常实现复制和移动
    // 但不允许外部通过 Graph 引用进行基类赋值
    Graph(const Graph&) = default;
    Graph(Graph&&) = default;
    Graph& operator=(const Graph&) = default;
    Graph& operator=(Graph&&) = default;
    // 6. 底层存储操作
    virtual void do_add_vertex(VertexId v) = 0;
    virtual EdgeId do_add_edge( VertexId u, VertexId v ) = 0;
    // 调用时该顶点的关联边已经全部删除
    virtual void do_remove_vertex(VertexId v) = 0;
    virtual void do_remove_edge(EdgeId id) = 0;
};
}
#include <graphlib/detail/graph_export.ipp>
#include <graphlib/detail/graph_connectivity.ipp>
#include <graphlib/detail/graph_basic.ipp>
#include <graphlib/detail/graph_algorithm.ipp>
#include <graphlib/detail/graph_greedy.ipp>
#include <graphlib/detail/graph_planar.ipp>
#include <graphlib/detail/graph_edge.ipp>