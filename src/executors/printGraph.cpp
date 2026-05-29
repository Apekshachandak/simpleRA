#include "global.h"

bool syntacticParsePRINT_GRAPH() {
    if (tokenizedQuery.size() != 3) return false;
    parsedQuery.queryType = PRINT_GRAPH;
    parsedQuery.printGraphName = tokenizedQuery[2];
    return true;
}

bool semanticParsePRINT_GRAPH() {
    if (!graphCatalogue.isGraph(parsedQuery.printGraphName)) {
        cout << "SEMANTIC ERROR: Graph doesn't exist" << endl;
        return false;
    }
    return true;
}

void executePRINT_GRAPH() {

    Graph* graph = graphCatalogue.getGraph(parsedQuery.printGraphName);
    if (!graph) {
        cout << "SEMANTIC ERROR: Graph doesn't exist" << endl;
        return;
    }

    /* ---------- METADATA ---------- */

    cout << "Node Count: " << graph->nodeCount << endl;
    cout << "Edge Count: " << graph->edgeCount << endl;
    cout << "Type: " << (graph->type == DIRECTED ? "DIRECTED" : "UNDIRECTED") << endl;
    cout << endl;

    /* ---------- NODE FILE PRINT ---------- */

    cout << graph->graphName << " Nodes " << (graph->type == DIRECTED ? "D" : "U") << endl;

    // header
    for (int i = 0; i < graph->nodeColumnCount; i++) {
        if (i) cout << ",";
        cout << graph->nodeColumns[i];
    }
    cout << endl;

    // rows
    for (int block = 0; block < graph->nodeBlockCount; block++) {

        Cursor cursor(graph->graphName + "_Nodes", block);

        while (true) {
            vector<int> row = cursor.getNext();
            if (row.empty()) break;

            for (int i = 0; i < row.size(); i++) {
                if (i) cout << ",";
                cout << row[i];
            }
            cout << endl;
        }
    }

    cout << endl;

    /* ---------- EDGE FILE PRINT ---------- */

    cout << graph->graphName << " Edges " << (graph->type == DIRECTED ? "D" : "U") << endl;

    // header
    for (int i = 0; i < graph->edgeColumnCount; i++) {
        if (i) cout << ",";
        cout << graph->edgeColumns[i];
    }
    cout << endl;

    // rows
    for (int block = 0; block < graph->edgeBlockCount; block++) {

        Cursor cursor(graph->graphName + "_Edges", block);

        while (true) {
            vector<int> row = cursor.getNext();
            if (row.empty()) break;

            for (int i = 0; i < row.size(); i++) {
                if (i) cout << ",";
                cout << row[i];
            }
            cout << endl;
        }
    }

    cout << endl;
}