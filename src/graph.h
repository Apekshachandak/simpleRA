#ifndef GRAPH_H
#define GRAPH_H

#include "cursor.h"

class Graph {
public:
    string graphName = "";
    GraphType type;
    uint nodeCount = 0;
    uint edgeCount = 0;
    
    vector<string> nodeColumns;
    uint nodeColumnCount = 0;
    uint nodeBlockCount = 0;
    vector<uint> rowsPerNodeBlock;

    vector<string> edgeColumns;
    uint edgeColumnCount = 0;
    uint edgeBlockCount = 0;
    vector<uint> rowsPerEdgeBlock;

    Graph(string graphName, GraphType type);
    bool load();
    bool blockify();
    void unload();
};

#endif