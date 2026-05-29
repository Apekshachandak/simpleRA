#ifndef GLOBAL_H
#define GLOBAL_H

#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <unordered_set>
#include <deque>
#include <queue>
#include <regex>
#include <cmath>
#include <cstdio>
#include <cctype>

// Fixes 'uint' not being recognized
typedef unsigned int uint;

using namespace std;

// 1. DEFINE ENUMS FIRST
enum GraphType { DIRECTED, UNDIRECTED };
enum IndexingStrategy { BTREE, HASH, NOTHING };

// 2. FORWARD DECLARATIONS 
// This tells the compiler these classes exist without needing their full .h files yet
class TableCatalogue;
class BufferManager;
class GraphCatalogue;
class ParsedQuery;
class Logger;

// 3. EXTERN DECLARATIONS
extern float BLOCK_SIZE;
extern uint BLOCK_COUNT;
extern uint PRINT_COUNT;
extern vector<string> tokenizedQuery;
extern ParsedQuery parsedQuery;
extern TableCatalogue tableCatalogue;
extern BufferManager bufferManager;
extern GraphCatalogue graphCatalogue;
extern Logger logger;

// 4. NOW INCLUDE THE ACTUAL CLASS HEADERS
#include "executor.h"
#include "graph.h"
#include "graphCatalogue.h"
#include "tableCatalogue.h"
#include "bufferManager.h"
#include "logger.h"

#endif
