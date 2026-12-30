# graphlib：C++ 图算法库

`graphlib` 是一个基于 C++20 的头文件库。无向图和有向图分别提供邻接表、邻接矩阵两种存储方式，支持非连续整数顶点编号、重边和自环。赋权图在存储对象之外维护边权，流网络在有向赋权图上增加容量约束。

## 1. 快速使用

需要 CMake 3.20 或更高版本，以及支持 C++20 的编译器和标准库。将仓库的 `include` 目录加入头文件搜索路径即可，不需要单独编译或链接库。公开类型都在 `graphlib` 命名空间下。算法的定义由公开头文件引入，不要单独编译 `.ipp` 文件。

### 运行示例

在仓库根目录执行：

```sh
./run.sh
```

`run.sh` 会以 Release 配置、构建 `graphlib_basic` 并运行；默认构建目录是 `build/example`。需要换一个构建目录时：

```sh
BUILD_DIR=build/demo ./run.sh
```

如果脚本没有执行权限，可以改用 `bash run.sh`。

### 等价的手动 CMake 步骤

在仓库根目录执行：

```sh
cmake -S . -B build
cmake --build build
./build/graphlib_basic
```

顶层配置默认开启示例构建（`GRAPHLIB_BUILD_EXAMPLES` 默认为 `ON`），所以 `cmake --build build` 会生成 `graphlib_basic`。不需要示例时，可以在配置时传入 `-DGRAPHLIB_BUILD_EXAMPLES=OFF`。

### 示例输出

仓库示例 `examples/basic.cpp` 不读取标准输入。程序先演示路径、桥、最短路和最大流，再展示无向图与有向图的邻接导出、点和边连通度、一般图完美匹配、欧拉迹与回路判定、逐块平面嵌入。邻点顺序和面边界起点不固定。输出的前四行是：

```text
path: 10 30 40
bridge: 30 40
distance: 5
flow: 4 cut: 4
```

第一行是 `shortest_walk(10, 40)` 的最少边数路径；第二行是 `cutting_edges()` 给出的桥。`road` 中 `10 → 30` 有两条平行边，权值分别为 7 和 2，所以 `10 → 40` 的最短距离是 `2 + 3 = 5`。`network` 中 `10 → 30` 和 `30 → 40` 的容量分别为 5 和 4，因此最大流为 4、最小割容量为 4。

接入其他题目时，先按题意添加所有顶点（包括孤立点），再逐条读入边。库不要求顶点从 0 或 1 连续编号。

### 作为 CMake 子项目使用

在父项目的 `CMakeLists.txt` 中：

```cmake
add_subdirectory(third_party/graphlib)
add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE graphlib::graphlib)
```

将 `third_party/graphlib` 换成仓库的实际路径，父项目的 CMake 也需不低于 3.20。`graphlib::graphlib` 是该库的 INTERFACE 目标，会自动传递头文件搜索路径和 C++20 编译要求。作为子项目引入时，graphlib 的示例不会执行。

## 2. 类与存储结构

| 图类型 | 邻接表 | 邻接矩阵 | 推荐包含的头文件 |
| --- | --- | --- | --- |
| 无向图 | `AdjacencyListGraph` | `AdjacencyMatrixGraph` | `graphlib/adjacency_list_graph.h` 或 `graphlib/adjacency_matrix_graph.h` |
| 有向图 | `DirectedAdjacencyListGraph` | `DirectedAdjacencyMatrixGraph` | `graphlib/directed_adjacency_list_graph.h` 或 `graphlib/directed_adjacency_matrix_graph.h` |
| 无向赋权图 | `WeightedAdjacencyListGraph<W>` | `WeightedAdjacencyMatrixGraph<W>` | `graphlib/weighted_types.h` |
| 有向赋权图 | `WeightedDirectedAdjacencyListGraph<W>` | `WeightedDirectedAdjacencyMatrixGraph<W>` | `graphlib/weighted_types.h` |
| 流网络 | `FlowAdjacencyListGraph<C>` | `FlowAdjacencyMatrixGraph<C>` | `graphlib/flow_types.h` |

### 继承与组合

- `Graph`、`DirectedGraph` 是相互独立的抽象基类。基类提供算法和公共操作，派生类实现边的存储、顶点枚举、邻接查询等细节。
- `WeightedGraph<Storage, Weight>` 通过组合持有 `Storage`，用 `EdgeId` 关联边权。同一对端点间的多条边可以有不同权值。若传入已有存储对象构造赋权图，该对象可以有顶点，但不能有边；否则构造函数抛出 `std::invalid_argument`。
- `FlowNetwork<Storage, Capacity>` 持有有向赋权图。`Storage` 必须派生自 `DirectedGraph`，容量类型 `Capacity` 必须是除 `bool` 外的整数类型，容量不能为负。
- `include/graphlib/detail/` 中的 `.ipp` 文件由公开头文件引入，不需要在应用代码中单独包含。

邻接表适合稀疏图。矩阵实现为每对顶点保留一个单元，还会保存边信息以区分重边。设顶点数为 `n`，边数为 `m`，两种存储的空间开销分别为 `O(n + m)` 和 `O(n² + m)`。

## 3. 建图、查询与图运算

### 公共类型与错误约定

`VertexId` 是 `int`，`EdgeId` 是 `std::uint64_t`。`Edge` 含有两个 `VertexId` 字段 `u`、`v`。对有向图，`u` 为起点，`v` 为终点；对无向图，存储的端点顺序不表示遍历方向。`VertexRemap` 含有 `left`、`right` 两个 `std::unordered_map<VertexId, VertexId>` 字段。`AdjacencyList` 是 `std::unordered_map<VertexId, std::vector<VertexId>>`，`AdjacencyMatrix` 是 `std::pair<std::vector<VertexId>, std::vector<std::vector<std::size_t>>>`，`PlanarEmbedding` 是 `std::vector<std::vector<std::vector<VertexId>>>`。

- 查询和算法接口都是 `const` 成员函数，不修改原图。以 `_into` 结尾的接口把结果写入调用者提供的输出图；其它返回集合或数组的接口返回新容器。
- 返回的 `std::vector`、`std::unordered_set`、`std::unordered_map`、邻接导出、连通分量、强连通分量、块以及嵌入的面和边界顺序都未指定。`adjacency_matrix()` 的第一个返回值就是 `vertices()` 的顺序，矩阵的行列按该顺序对齐。
- “空图”指 `vertex_count() == 0`；“无边”指 `edge_count() == 0`。
- 前置条件不满足时，有的接口返回空集或空数组，有的抛出异常；以各接口的说明为准。常见异常如下：

| 异常 | 常见触发条件 |
| --- | --- |
| `std::out_of_range` | 需要存在的顶点或边 ID 不存在 |
| `std::invalid_argument` | 输出图与输入图别名；Dijkstra 要求非负边权但遇到负边；流量容量为负；边染色要求二分图或简单图但输入不满足；要求无自环的算法遇到自环 |
| `std::domain_error` | 从源点可达负环；要求连通的生成树、强定向输入不满足；存在孤立点时求最小边覆盖 |
| `std::overflow_error` | 距离或重赋权计算溢出；不交并后的顶点数放不进 `VertexId`；边 ID 或度数耗尽；最大流或割容量超过 `Capacity` 上限 |
| `std::length_error` | 实现内部用 `int` 做局部编号时，图或块规模过大 |

### 建图与查询

| 接口（输入 → 返回） | 语义、空图与例外 |
| --- | --- |
| `bool add_vertex(VertexId v)` | 新增顶点返回 `true`，顶点已存在返回 `false`。 |
| `EdgeId add_edge(VertexId u, VertexId v)` | 添加一条边并返回其唯一 ID；端点不存在时抛出 `std::out_of_range`。允许重边和自环。 |
| `bool remove_edge(EdgeId id)` | 删除指定边并返回是否成功；ID 不存在返回 `false`。 |
| `std::size_t remove_edges(VertexId u, VertexId v)` | 删除两端点间全部对应边并返回条数；无向图不区分两端顺序，有向图只删除 `u → v`。端点不存在或没有对应边时返回 0。 |
| `bool remove_vertex(VertexId v)` | 删除顶点及其关联边；顶点不存在返回 `false`。 |
| `void clear()` | 清空图。清空后边 ID 可重新使用。 |
| `std::size_t vertex_count()` / `edge_count()` | 顶点数 / 边数，重边逐条计数。 |
| `std::vector<VertexId> vertices()` / `std::vector<EdgeId> edge_ids()` | 返回顶点编号或边编号的副本；空图返回空数组，顺序未指定。 |
| `bool has_vertex(VertexId v)` / `has_edge_id(EdgeId id)` / `has_edge(VertexId u, VertexId v)` | 判断顶点、指定编号的边或给定端点间的边是否存在；不存在的顶点和边一律返回 `false`。有向图只判断 `u → v`。 |
| `Edge edge(EdgeId id)` | 返回含 `u`、`v` 两个字段的边；ID 不存在时抛出 `std::out_of_range`。 |
| `std::size_t edge_multiplicity(VertexId u, VertexId v)` | 两端点间的边数，自环计作一条边；有向图只计 `u → v`；顶点不存在或没有边时返回 0。 |
| `std::size_t degree(VertexId v)` | 自环对度贡献 2；顶点不存在时抛出 `std::out_of_range`。有向图的 `degree(v)` 等于 `in_degree(v) + out_degree(v)`。 |
| `std::vector<EdgeId> incident_edges(VertexId v)` | 返回关联边 ID；有向图包括入边和出边；自环只出现一次；顶点不存在时抛出 `std::out_of_range`。 |
| `std::vector<VertexId> neighbors(VertexId v)` | 返回去重后的邻居；有向图只返回出邻居；自环使 `v` 出现在自己的邻居中；顶点不存在时抛出 `std::out_of_range`。 |
| `AdjacencyList adjacency_list() const` | 键包含全部顶点，孤立点对应空数组。无向图将无向边分别写入两端；有向图只把 `u → v` 的 `v` 写入 `u`。重边产生重复邻点，自环只写一次。不抛出异常。 |
| `AdjacencyMatrix adjacency_matrix() const` | 返回 `{顶点顺序, 矩阵}`。顶点顺序即 `vertices()`，矩阵行列与之对齐，元素为对应顶点对间的边数；无向图矩阵对称，有向图只统计 `u → v`。自环只占对角线一个计数，孤立点保留全零行列。不抛出异常。 |
| `std::vector<EdgeId> out_edges(VertexId v)` / `in_edges(VertexId v)` | 有向图的出边、入边 ID；顶点不存在时抛出 `std::out_of_range`。 |
| `std::size_t out_degree(VertexId v)` / `in_degree(VertexId v)` | 有向图的出度、入度；由对应的边列表大小决定。 |
| `bool empty()` | 顶点数为 0 时返回 `true`；不抛异常。 |

`adjacency_list()` 和 `adjacency_matrix()` 同时由 `Graph` 与 `DirectedGraph` 的存储对象提供。前者保留重数，`neighbors()` 只返回去重后的邻居；需要按邻接副本遍历时使用前者。

边的 ID 在其存活期间唯一，普通删除不会给剩余边重新编号；`clear()` 后 ID 可从初始值重新分配。不要用下标猜测边 ID，也不要用枚举位置推断 ID。保存 `add_edge` 的返回值，尤其是在删除边、处理重边或查询边权时。

### 子图与集合运算

无权图使用 `*_into` 将结果写入另一个图对象。`Graph` 版本接受 `Graph& out`，有向图有同名的 `DirectedGraph` 版本，接受 `DirectedGraph& out`。输入、输出可以采用不同存储方式，但方向类型必须一致。通过校验后输出图会先被清空；输出不能与输入图（或集合运算中的 `other`）是同一对象，否则抛出 `std::invalid_argument`。新图会重新分配边 ID。

| 接口 | 规则、空图与例外 |
| --- | --- |
| `vertex_induced_subgraph_into(const std::vector<VertexId>& vs, Graph& out)` | 保留指定顶点以及两端均在其中的全部边（含重边和自环）。重复指定的顶点只取一次；`vs` 中有不存在的顶点时抛出 `std::out_of_range`；`vs` 为空时输出空图。 |
| `edge_induced_subgraph_into(const std::vector<EdgeId>& ids, Graph& out)` | 保留指定边及其端点；重复指定同一 ID 只取一次；有 ID 不存在时抛出 `std::out_of_range`；`ids` 为空时输出空图。 |
| `complement_into(Graph& out)` | 对底层简单图取补，不产生自环；有向图对每个有序顶点对判断是否补弧。空图输出空图。 |
| `union_into(const Graph& other, Graph& out)` | 顶点集取并集；同一对端点的边数取两者重数的最大值。与空图求并会得到另一张图的结构（边 ID 重新分配）。 |
| `intersection_into(const Graph& other, Graph& out)` | 顶点集取交集；同一对端点的边数取两者重数的最小值。任一侧为空图时输出空图。 |
| `disjoint_union_into(const Graph& other, Graph& out)` | 将两张图的顶点重新编号后做不交并，返回 `VertexRemap`，其中 `left`、`right` 分别记录左右图的旧编号到新编号的映射。新顶点编号从 0 开始，先左图后右图；旧编号可以相同而不冲突。合并后的顶点数放不进 `VertexId` 时抛出 `std::overflow_error`。两张图都为空时返回空映射和空图。 |
| `join_into(const Graph& other, Graph& out)` | 在不交并上连接所有跨图顶点对；无向图每对加一条边，有向图在两个方向上都加弧。返回与不交并相同的 `VertexRemap`；任一图为空时没有跨图边。 |

赋权图的 `WeightedGraph<Storage, Weight> vertex_induced_subgraph(const std::vector<VertexId>&) const`、`WeightedGraph<Storage, Weight> edge_induced_subgraph(const std::vector<EdgeId>&) const` 不写入输出参数，而是直接返回新的赋权图，保留所选边的权值；新图重新分配边 ID。选中的顶点或边不存在时抛出 `std::out_of_range`，重复项只保留一次，空选择返回空赋权图。

## 4. 无向图算法

下列方法均通过 `Graph` 调用。要在无向赋权图上忽略权值执行这些算法，可以使用 `g.graph()` 获取只读视图。它们都不修改原图；返回容器及分组的顺序均未指定。

| 接口（输入 → 返回） | 语义 | 空图、失败与例外 |
| --- | --- | --- |
| `std::vector<VertexId> dfs_order() const` | DFS 首次访问顺序，遍历所有分量。 | 空图返回空数组。 |
| `std::vector<VertexId> bfs_order() const` | BFS 首次访问顺序，遍历所有分量。 | 空图返回空数组。 |
| `std::vector<std::size_t> degree_sequence() const` | 按非增顺序返回每个顶点的度，包含度为 0 的孤立点。 | 空图返回空数组。 |
| `bool is_tree() const` | 非空、连通且边数比顶点数少一；单顶点无边时为树。重边和自环按边计数。 | 空图返回 `false`。 |
| `bool are_connected(VertexId u, VertexId v) const` | 判断两个顶点是否在同一个连通分量中；`u == v` 时返回 `true`。 | 任一顶点不存在时抛出 `std::out_of_range`；空图无法给出两个已存在顶点。 |
| `bool is_connected() const` | 判断整图是否连通。 | 空图按当前实现返回 `true`。 |
| `std::size_t vertex_connectivity() const` | 点连通度：至少删去多少个顶点才会使图不连通或只剩一个顶点。按底层简单图计算，自环和重边不改变结果；`n` 阶简单完全图（`n ≥ 2`）为 `n - 1`。 | 空图、单顶点和不连通图返回 0；不抛异常。 |
| `std::size_t edge_connectivity() const` | 边连通度：至少删去多少条边才会使图不连通。自环不计；平行边按条数计入。`n` 阶简单完全图（`n ≥ 2`）为 `n - 1`。 | 空图、单顶点和不连通图返回 0；不抛异常。 |
| `std::vector<std::vector<VertexId>> connected_components() const` | 每个连通分量对应一个顶点数组，包含孤立点。 | 空图返回空数组。 |
| `std::vector<VertexId> cutting_vertices() const` | 用 DFSCV 求割点，返回其顶点编号。 | 空图返回空数组。 |
| `std::vector<EdgeId> cutting_edges() const` | 根据 DFS 发现时间和低点值求桥，返回其边 ID。 | 空图返回空数组。 |
| `std::vector<VertexId> shortest_walk(VertexId s, VertexId e) const` | BFS 恢复一条最少边数的路径，包含起点和终点。 | `s` 或 `e` 不存在时抛出 `std::out_of_range`；不可达返回空数组；`s == e` 返回 `{s}`。 |
| `bool is_bipartite() const` | 返回是否为二分图。 | 空图返回 `true`；有自环时为 `false`。 |
| `std::unordered_set<VertexId> is_bipartite_graph() const` | DFS 二染色，返回二分图的一侧顶点集合；对每个连通分量先取一个起点放入该集合。 | **不是布尔值**。非二分图、空图返回空集；非空无边图返回全部顶点。 |
| `std::vector<EdgeId> eulerian_trail() const` | Hierholzer 求欧拉迹或欧拉回路，返回依次经过的边 ID；存在时每条边恰好出现一次。 | 忽略孤立点；无边、边不全在同一个含边连通分量、奇度顶点数不是 0 或 2 时返回空数组。 |
| `std::vector<EdgeId> eulerian_trail_Fleury() const` | 用 Fleury 逐边选择，优先非桥边，返回边 ID 序列。 | 无边或不存在欧拉迹时返回空数组。 |
| `bool has_eulerian_trail() const` | 判断是否存在经过每条边恰好一次的欧拉迹：忽略孤立点，含边部分须连通且奇度顶点数为 0 或 2。 | 无边（包括空图和只有孤立点）返回 `true`；此时 `eulerian_trail()` 仍返回空数组。 |
| `bool has_eulerian_circuit() const` | 判断是否存在欧拉回路，等价于所有顶点度为偶数且 `has_eulerian_trail()` 为真。 | 无边时返回 `true`（空图也返回 `true`）；有奇度顶点或欧拉迹判定失败时为 `false`。 |
| `std::unordered_map<EdgeId, Edge> strong_orientation() const` | 对连通无桥图按 DFS 定向，返回原边 ID 到定向后有向端点的映射。 | 空图返回空映射；不连通或存在桥时抛出 `std::domain_error`。 |
| `std::vector<std::vector<EdgeId>> blocks() const` | DFS 块分解，每个块是一组边 ID；自环单独成块，孤立点不产生边块。 | 空图返回空数组。 |
| `std::unordered_set<EdgeId> maximum_matching_Hun() const` | 匈牙利算法，用 DFS 寻找增广路，返回二分图最大基数匹配的边 ID 集合。 | 前提是二分图；非二分图返回空集。空图也返回空集。 |
| `std::unordered_set<EdgeId> maximum_matching_HK() const` | Hopcroft–Karp，先建立极大匹配，再分层批量增广，返回二分图最大基数匹配的边 ID 集合。 | 前提是二分图；非二分图返回空集。空图也返回空集。 |
| `std::optional<std::unordered_set<EdgeId>> bipartite_matching() const` | 区分“不是二分图”和“二分图但没有匹配边”：前者返回 `std::nullopt`，后者返回有值的集合。 | 非二分图返回 `std::nullopt`；空图和二分图都返回有值的结果（空图的结果是空集合）。 |
| `bool has_perfect_bipartite_matching() const` | 判断是否存在覆盖全部顶点的二分图匹配，等价于匹配边数乘以 2 等于顶点数。 | 非二分图返回 `false`；空图按 `0 == 0` 返回 `true`。 |

如需区分非二分图和无匹配边的二分图，可使用 `bipartite_matching()`。`has_perfect_bipartite_matching()` 对空图返回 `true`，这是按匹配覆盖全部顶点的定义计数得到的结果。

`maximum_matching_Hun()` 和 `maximum_matching_HK()`非二分图也会返回空集。自环会使图成为非二分图，因此这些匹配接口会返回空集。

部分 DFS、割点/桥、块分解和增广路算法使用递归，处理长链等深度较大的图时需要注意调用栈限制。

## 5. 赋权图算法

包含 `<graphlib/weighted_types.h>` 后，使用 `add_edge(u, v, w)` 添加权值为 `w` 的边。通过 `weight(id)` 查询、`set_weight(id, w)` 修改。最短路接口和 `minimum_spanning_tree_Kruskal()` 在实例化时要求 `Weight` 是算术类型且不是 `bool`；`minimum_spanning_tree_Prim()` 要求权值可比较并可用 `Weight{0}` 构造。

| 接口 | 结果与前提 |
| --- | --- |
| `std::unordered_map<VertexId, Weight> shortest_distance_Dijkstra(VertexId s) const` | 单源距离表，要求从 `s` 可达部分的边权非负。只包含从 `s` 可达的顶点，`s` 的距离为 0。 |
| `std::unordered_map<VertexId, Weight> shortest_distance_Bellman_Ford(VertexId s) const` | 允许负边，从源点可达负环时抛出 `std::domain_error`。只包含从 `s` 可达的顶点。 |
| `AllPairsDistances shortest_distance_Floyd_Warshall() const` | 全源距离表，初始化时对平行边取最小权值。 |
| `AllPairsDistances shortest_distance_Johnson() const` | 先松弛计算势函数，再重赋权并逐源求距离。 |
| `std::vector<EdgeId> minimum_spanning_tree_Prim() const` | 仅可用于无向图（`Storage` 派生于 `Graph`），返回树边 ID 数组；非空图不连通时抛出 `std::domain_error`。 |
| `std::vector<EdgeId> minimum_spanning_tree_Kruskal() const` | 仅可用于无向图（`Storage` 派生于 `Graph`），排序并用并查集判圈，返回树边 ID 数组；非空图不连通时抛出 `std::domain_error`。 |

其中 `DistanceMap` 是 `std::unordered_map<VertexId, Weight>`，`AllPairsDistances` 是 `std::unordered_map<VertexId, DistanceMap>`。

- 单源接口在源点 `s` 不存在时（包括空图）抛出 `std::out_of_range`。`Dijkstra` 在从 `s` 可达的部分遇到负权边时抛出 `std::invalid_argument`；`Bellman_Ford` 允许负权边，但从 `s` 可达的负环会抛出 `std::domain_error`。
- 两种全源算法在空图上返回空表；`Floyd_Warshall` 和 `Johnson` 检测到负环时抛出 `std::domain_error`。每个存在的顶点均有一行，行内不含不可达的终点。
- 两种生成树算法在空图上返回空数组；非空但不连通时抛出 `std::domain_error`。仅有一个顶点且没有边时返回空数组。对 `WeightedDirected...` 调用这两个成员无法通过编译，这不是运行时异常。
- 对浮点权值，上述接口在遇到非有限边权时抛出 `std::invalid_argument`；距离、重赋权或上界计算超出 `Weight` 可表示范围时抛出 `std::overflow_error`。有向图只沿出弧松弛，无向图可以双向通行。
- `Johnson` 在浮点权值下可能因重赋权及距离恢复过程中的舍入误差而产生精度损失，尤其是边权数量级差异较大时。需要精确结果时，建议使用能够容纳中间计算结果的整数权值类型。
- `graph()` 返回底层存储的只读引用。全源距离用 `dist.at(u).at(v)` 读取。先检查 `dist.at(u).contains(v)`，避免把不可达误读成距离 0。最短路接口只返回距离，不返回前驱。两种全源算法检测到负环时抛出 `std::domain_error`。无向负权边可往返形成负闭游走。请选择足以容纳中间距离的数值类型。

## 6. 有向图与流网络

### 有向图算法

`DirectedGraph` 提供下列算法。它们不修改原图，返回容器及分组的顺序未指定。

| 接口 | 语义、空图与例外 |
| --- | --- |
| `std::vector<VertexId> dfs_order() const` | 沿出弧 DFS，遍历全部顶点，包括孤立点。空图返回空数组。 |
| `std::vector<VertexId> bfs_order() const` | 沿出弧 BFS，遍历全部顶点。空图返回空数组。 |
| `std::vector<VertexId> shortest_walk(VertexId s, VertexId e) const` | 返回最少弧数的顶点序列，包含起终点，不可达时为空。`s` 或 `e` 不存在时抛出 `std::out_of_range`；`s == e` 返回 `{s}`。 |
| `bool is_reachable(VertexId s, VertexId e) const` | 判断 `s` 是否能到达 `e`；`s == e` 且顶点存在时为 `true`。`s` 或 `e` 不存在（含空图）时抛出 `std::out_of_range`。 |
| `bool is_weakly_connected() const` | 忽略弧的方向判断弱连通。空图返回 `true`；单个顶点返回 `true`。 |
| `bool is_strongly_connected() const` | 检查强连通分量数是否不超过 1。空图返回 `true`；单个顶点返回 `true`。 |
| `std::unordered_map<VertexId, VertexId> condensation_into(DirectedGraph& out) const` | 将各强连通分量缩成一个点，返回原顶点到新分量编号的映射；输出图不保留自环和重弧。输出图与输入别名时抛出 `std::invalid_argument`；分量数放不进 `VertexId` 时抛出 `std::overflow_error`；空图输出空图并返回空映射。 |
| `std::vector<std::vector<VertexId>> strongly_connected_component_Tarjan() const` | 返回强连通分量的顶点分组，每个顶点恰好出现一次；分组顺序不固定。空图返回空数组；孤立点各自成组。 |

### 流网络

流网络使用 `add_edge(u, v, capacity)` 添加弧，`set_capacity(id, c)` 修改容量。容量类型必须是整数且不能是 `bool`，容量不能为负；添加边、设置容量或从已有赋权图构造流网络时会检查负容量并抛出 `std::invalid_argument`。两个最大流接口都返回 `MaxFlowResult`，源点和汇点必须存在且不同。

```cpp
struct MaxFlowResult {
    Capacity value = Capacity{0};                                  // 总流量
    std::unordered_map<EdgeId, Capacity> edge_flow;                // 原边 ID -> 流量
    std::unordered_set<VertexId> source_side;                      // 最小割源侧
    std::unordered_set<VertexId> sink_side;                        // 最小割汇侧
    std::vector<EdgeId> cut_edges;                                 // 从源侧指向汇侧的边 ID
    Capacity cut_capacity = Capacity{0};                           // 割容量
};
```

`MaxFlowResult` 定义在 `FlowNetwork` 内；数值字段默认为 0，集合和数组字段为空。

| 接口 | 结果字段的设计含义 |
| --- | --- |
| `MaxFlowResult maximum_flow_Ford_Fulkerson(VertexId s, VertexId t) const` | 用 DFS 寻找增广路。`value` 为总流量，`edge_flow` 按原始边 ID 记录流量；该方法不构造最小割，因此 `source_side`、`sink_side`、`cut_edges` 为空，`cut_capacity` 为 0。 |
| `MaxFlowResult maximum_flow_Dinic(VertexId s, VertexId t) const` | 除流量外，`source_side`、`sink_side` 为最后残量网络中割的两侧，`cut_edges` 为从源侧指向汇侧的边 ID，`cut_capacity` 为割容量；这些字段同时输出。`source_side` 与 `sink_side` 划分全部顶点，`cut_capacity == value`。 |

两个接口在源点或汇点不存在时（包括空图）抛出 `std::out_of_range`；源汇相同时抛出 `std::invalid_argument`；总流量超过 `Capacity` 上限时抛出 `std::overflow_error`，`Dinic` 的割容量超过上限时也抛出该异常。`edge_flow` 为每条原始边 ID 保留一项，没有流量的边为 0；自环不参与增广，其流量恒为 0。重边和反向弧分别记录流量。需要最小割时使用 `Dinic`。

## 7. 独立、覆盖、支配与顶点染色

以下是 `Graph` 的成员函数，不修改输入图，也不返回 `_into` 输出。贪心算法可能有多个结果。

| 接口 | 选择规则和返回值 | 空图与例外 |
| --- | --- | --- |
| `std::unordered_set<EdgeId> maximal_matching() const` | 按边的枚举顺序选取两端都未被占用的边，返回极大匹配的边 ID 集合；不保证是最大匹配。 | 空图返回空集；图有自环时抛出 `std::invalid_argument`。 |
| `std::unordered_set<EdgeId> edge_dominating_set() const` | 取极大匹配作为边支配集。 | 空图返回空集；图有自环时因调用极大匹配而抛出 `std::invalid_argument`。 |
| `std::unordered_set<VertexId> vertex_cover() const` | 取极大匹配的全部端点，得到点覆盖的 2 倍近似解。 | 空图返回空集；图有自环时抛出 `std::invalid_argument`。 |
| `std::unordered_set<VertexId> independent_set() const` | 依次选择剩余图中的最小度顶点，删除其闭邻域；带自环的顶点不参与选择。 | 空图返回空集；返回的是极大独立集而非最大独立集。 |
| `std::unordered_set<VertexId> clique() const` | 在底层简单图的补图上执行独立集贪心，返回团的顶点集合。 | 空图返回空集；返回的是极大团而非最大团。 |
| `std::unordered_set<VertexId> dominating_set() const` | 每次选择能新支配最多顶点的闭邻域；孤立点必选。 | 空图返回空集；返回贪心构造的支配集，不保证最小。 |
| `std::unordered_map<VertexId, std::size_t> vertex_coloring() const` | 按顶点度数非增次序分配从 1 开始的最小可用颜色，返回顶点到颜色的映射，使用至多 `Δ + 1` 色。 | 空图返回空映射；图有自环时抛出 `std::invalid_argument`。 |

`maximal_matching()`、`edge_dominating_set()`、`vertex_cover()` 和 `vertex_coloring()` 要求无自环，否则抛出 `std::invalid_argument`。部分 DFS、增广路和块分解使用递归，处理长链等深度较大的图时需要注意调用栈限制。

## 8. 一般图匹配、边覆盖、边染色与可平面性

这些方法属于 `Graph`，可直接用邻接表或邻接矩阵对象调用。内部使用连续的局部编号，返回结果仍用原图的 `EdgeId`。设 `Δ` 为最大度。

| 接口 | 结果与限制 |
| --- | --- |
| `std::unordered_set<EdgeId> maximum_matching_Blossom() const` | 一般无向图的最大基数匹配。先贪心初始化，再用 BFS 构造交错树、缩花和增广。忽略自环，平行边中至多选择一条；空图返回空集。 |
| `bool has_perfect_matching() const` | 判断一般无向图是否存在覆盖全部顶点的匹配，等价于 `perfect_matching().has_value()`。空图返回 `true`，顶点数为奇数返回 `false`；自环不参与。 |
| `std::optional<std::unordered_set<EdgeId>> perfect_matching() const` | 返回一个完美匹配的边 ID 集合，不存在时返回 `std::nullopt`。空图返回有值的空集合；自环不参与，平行边中至多选择一条，存在多个完美匹配时返回其中任意一个。 |
| `std::unordered_set<EdgeId> minimum_edge_cover() const` | 在最大匹配上为每个未饱和点补一条关联边，返回最小边覆盖的边 ID 集合。若存在孤立点（关联边列表为空），抛出 `std::domain_error`；空图返回空集。 |
| `std::unordered_map<EdgeId, int> edge_coloring_DCEC() const` | 二分图边染色，允许重边。当 `Δ` 为奇数时先取饱和最大度顶点的匹配，再沿欧拉迹交替划分、递归染色，使用至多 `Δ` 色；颜色从 1 开始。图有自环或不是二分图时抛出 `std::invalid_argument`；空图返回空映射。 |
| `std::unordered_map<EdgeId, int> edge_coloring_Misra_Gries() const` | 一般简单图边染色，利用扇形旋转和双色交错链换色，使用至多 `Δ + 1` 色；颜色从 1 开始。图有自环或存在重边时抛出 `std::invalid_argument`；空图返回空映射。 |
| `bool is_planar_DMP() const` | 复用 `blocks()`，在保留底层简单图的各块内逐步嵌入片段；自环忽略，平行边合并。只返回布尔值，面表由 `planar_embedding_DMP()` 给出。空图返回 `true`，非可平面图返回 `false`。 |
| `std::optional<PlanarEmbedding> planar_embedding_DMP() const`（即 `std::optional<std::vector<std::vector<std::vector<VertexId>>>>`） | 逐块给出底层简单图的平面嵌入。`PlanarEmbedding` 的外层每个元素对应一个底层简单图含有边的块，内层每个元素是一个面的边界；边界按循环次序列出顶点，不把起点再次写到末尾。桥对应单面 `{u, v}`，平行边合并后同样按一条边处理。空图、无边或只有自环时返回有值的空向量；非可平面图返回 `std::nullopt`。块、面、边界的起点和方向均未指定。 |

两种边染色均返回 `std::unordered_map<EdgeId, int>`，颜色从 1 开始。图不满足对应的输入要求时抛出 `std::invalid_argument`。使用 `color.at(id)` 获取某条边的颜色，不依赖映射的遍历顺序。局部编号规模过大时，这些算法可能抛出 `std::length_error`。`maximum_matching_Blossom()` 求最大匹配，`maximal_matching()` 只保证再也不能加入一条边，二者的大小可能不同。

`has_perfect_matching()` 和 `perfect_matching()` 面向任意无向图，不要求二分图；二分图上的对应接口是 `has_perfect_bipartite_matching()`。空图在两种完美匹配判断下都返回 `true`，`perfect_matching()` 返回有值的空集合。`planar_embedding_DMP()` 与 `is_planar_DMP()` 使用同一可平面性判定，成功时可选值中的外层向量按块组织，失败时为 `std::nullopt`；没有非自环边的图，成功结果是空的外层向量。