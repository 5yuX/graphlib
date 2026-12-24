#pragma once

#include <graphlib/directed_adjacency_list_graph.h>
#include <graphlib/directed_adjacency_matrix_graph.h>

#include <graphlib/flow_network.h>

namespace graphlib {

template<class Capacity>
using FlowAdjacencyListGraph = FlowNetwork<DirectedAdjacencyListGraph, Capacity>;

template<class Capacity>
using FlowAdjacencyMatrixGraph = FlowNetwork<DirectedAdjacencyMatrixGraph, Capacity>;

} // namespace graphlib
