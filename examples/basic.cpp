#include <graphlib/weighted_types.h>
#include <graphlib/flow_types.h>
#include <iostream>

// 算法只依赖 Graph，可以换成邻接矩阵存储
void print_route(const graphlib::Graph& g){
    std::cout<<"path:";
    for(auto v:g.shortest_walk(10,40))std::cout<<' '<<v;
    std::cout<<'\n';
    for(auto id:g.cutting_edges()){
        auto ed=g.edge(id);
        std::cout<<"bridge: "<<ed.u<<' '<<ed.v<<'\n';
    }
}

template<class G>
void print_adjacency(const G& g){
    auto [vertices,matrix]=g.adjacency_matrix();
    auto list=g.adjacency_list();
    std::cout<<"matrix:";
    for(const auto& row:matrix){
        std::cout<<'\n';
        for(auto x:row)std::cout<<' '<<x;
    }
    std::cout<<"\nneighbors:";
    for(auto v:vertices){
        std::cout<<' '<<v<<'[';
        for(auto w:list.at(v))std::cout<<w<<' ';
        std::cout<<']';
    }
    std::cout<<'\n';
}

// 导出、连通性、匹配与逐块平面嵌入
void print_structure(const graphlib::Graph& g){
    print_adjacency(g);
    std::cout<<std::boolalpha;
    std::cout<<"connectivity: "<<g.vertex_connectivity()<<' '<<g.edge_connectivity()<<'\n';
    auto matching=g.perfect_matching();
    std::cout<<"matching: "<<g.has_perfect_matching()<<' '<<(matching?matching->size():0)<<'\n';
    std::cout<<"eulerian: "<<g.has_eulerian_trail()<<' '<<g.has_eulerian_circuit()<<'\n';
    auto embedding=g.planar_embedding_DMP();
    std::cout<<"embedding:";
    if(embedding)for(const auto& block:*embedding)for(const auto& face:block){
        std::cout<<" [";
        for(auto v:face)std::cout<<' '<<v;
        std::cout<<']';
    }
    std::cout<<'\n';
}

int main(){
    graphlib::AdjacencyListGraph g;
    for(int v:{10,20,30,40})g.add_vertex(v);
    g.add_edge(10,20);
    g.add_edge(20,30);
    g.add_edge(30,10);
    g.add_edge(30,40);
    print_route(g);

    // 同一对端点可以有不同权值的边
    graphlib::WeightedDirectedAdjacencyMatrixGraph<long long> road;
    for(int v:{10,30,40})road.add_vertex(v);
    road.add_edge(10,30,7);
    road.add_edge(10,30,2);
    road.add_edge(30,40,3);
    auto d=road.shortest_distance_Dijkstra(10);
    std::cout<<"distance: "<<d.at(40)<<'\n';

    graphlib::FlowAdjacencyListGraph<int> network;
    for(int v:{10,30,40})network.add_vertex(v);
    network.add_edge(10,30,5);
    network.add_edge(30,40,4);
    auto result=network.maximum_flow_Dinic(10,40);
    std::cout<<"flow: "<<result.value<<" cut: "<<result.cut_capacity<<'\n';

    // 自环与重边各保留一条记录，匹配忽略自环
    graphlib::AdjacencyListGraph shape;
    for(int v:{1,2,3,4})shape.add_vertex(v);
    shape.add_edge(1,2);
    shape.add_edge(2,4);
    shape.add_edge(4,3);
    shape.add_edge(3,1);
    shape.add_edge(1,2);
    shape.add_edge(1,1);
    shape.add_edge(2,2);
    print_structure(shape);

    graphlib::DirectedAdjacencyListGraph arcs;
    for(int v:{1,2})arcs.add_vertex(v);
    arcs.add_edge(1,2);
    arcs.add_edge(1,2);
    arcs.add_edge(2,1);
    std::cout<<"directed:\n";
    print_adjacency(arcs);
}