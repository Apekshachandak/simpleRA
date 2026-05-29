#include "global.h"

bool syntacticParseEXPORT_GRAPH() {
    if (tokenizedQuery.size() != 3) return false;
    parsedQuery.queryType = EXPORT_GRAPH;
    parsedQuery.exportGraphName = tokenizedQuery[2];
    return true;
}

bool semanticParseEXPORT_GRAPH() {
    if (!graphCatalogue.isGraph(parsedQuery.exportGraphName)) {
        cout << "SEMANTIC ERROR: Graph doesn't exist" << endl;
        return false;
    }
    return true;
}
void executeEXPORT_GRAPH()
{
    logger.log("executeEXPORT_GRAPH");

    Graph* graph = graphCatalogue.getGraph(parsedQuery.exportGraphName);
    if (!graph) {
        cout << "SEMANTIC ERROR: Graph doesn't exist" << endl;
        return;
    }

    string suffix = (graph->type == DIRECTED) ? " D.csv" : " U.csv";

    string nodeOutFile = "../data/" + graph->graphName + " Nodes" + suffix;
    string edgeOutFile = "../data/" + graph->graphName + " Edges" + suffix;

    ofstream nodeFile(nodeOutFile);
    ofstream edgeFile(edgeOutFile);

    if (!nodeFile.is_open() || !edgeFile.is_open()) {
        cout << "EXPORT ERROR: Cannot create output files" << endl;
        return;
    }

    /* ---------- NODE HEADER ---------- */
    for (int i = 0; i < graph->nodeColumnCount; i++) {
        if (i) nodeFile << ",";
        nodeFile << graph->nodeColumns[i];
    }
    nodeFile << endl;

    /* ---------- NODE DATA ---------- */
    for (int block = 0; block < graph->nodeBlockCount; block++) {

        Cursor cursor(graph->graphName + "_Nodes", block);

        while (true) {
            vector<int> row = cursor.getNext();
            if (row.empty()) break;

            for (int i = 0; i < row.size(); i++) {
                if (i) nodeFile << ",";
                nodeFile << row[i];
            }
            nodeFile << endl;
        }
    }

    nodeFile.close();

    /* ---------- EDGE HEADER ---------- */
    for (int i = 0; i < graph->edgeColumnCount; i++) {
        if (i) edgeFile << ",";
        edgeFile << graph->edgeColumns[i];
    }
    edgeFile << endl;

    /* ---------- EDGE DATA ---------- */
    for (int block = 0; block < graph->edgeBlockCount; block++) {

        Cursor cursor(graph->graphName + "_Edges", block);

        while (true) {
            vector<int> row = cursor.getNext();
            if (row.empty()) break;

            for (int i = 0; i < row.size(); i++) {
                if (i) edgeFile << ",";
                edgeFile << row[i];
            }
            edgeFile << endl;
        }
    }

    edgeFile.close();

    cout << "Graph exported successfully" << endl;
}