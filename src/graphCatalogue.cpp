#include "global.h"

void GraphCatalogue::insertGraph(Graph* graph) {
    this->graphs[graph->graphName] = graph;
}

Graph* GraphCatalogue::getGraph(string graphName) {
    if (this->graphs.count(graphName))
        return this->graphs[graphName];
    return NULL;
}

bool GraphCatalogue::isGraph(string graphName) {
    return this->graphs.count(graphName) > 0;
}

GraphCatalogue::~GraphCatalogue() {
    for (auto const& [name, graph] : this->graphs) {
        delete graph;
    }
}