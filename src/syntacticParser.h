#ifndef SYNTACTICPARSER_H
#define SYNTACTICPARSER_H
#include "tableCatalogue.h"

using namespace std;

enum QueryType
{
    SETBUFFER,
    CLEAR,
    CROSS,
    DISTINCT,
    EXPORT,
    INDEX,
    JOIN,
    LIST,
    LOAD,
    PRINT,
    PROJECTION,
    RENAME,
    SELECTION,
    SORT,
    GROUPBY,
    SOURCE,
    TRANSACTION,
    LOAD_GRAPH, PRINT_GRAPH, EXPORT_GRAPH, DEGREE, PATH,
    UNDETERMINED
};

enum BinaryOperator
{
    LESS_THAN,
    GREATER_THAN,
    LEQ,
    GEQ,
    EQUAL,
    NOT_EQUAL,
    NO_BINOP_CLAUSE
};

enum SortingStrategy
{
    ASC,
    DESC,
    NO_SORT_CLAUSE
};

enum JoinConditionType
{
    JOIN_ATTR_EQUALITY,
    JOIN_ARITHMETIC,
    NO_JOIN_CONDITION
};

enum ArithmeticOperator
{
    ARITH_PLUS,
    ARITH_MINUS,
    ARITH_NONE
};

enum AggregateType
{
    AGG_MAX,
    AGG_MIN,
    AGG_COUNT,
    AGG_SUM,
    AGG_AVG,
    AGG_NONE
};

struct AggregateTerm
{
    AggregateType type = AGG_NONE;
    string columnName = "";
    bool isCountStar = false;
};

struct PathCondition {
    string attribute;
    char scope = 'N';
    bool isAny = false;
    bool hasValue = false;
    int value = 0;
};

enum SelectType
{
    COLUMN,
    INT_LITERAL,
    NO_SELECT_CLAUSE
};

class ParsedQuery
{

public:
    QueryType queryType = UNDETERMINED;

    int setBufferSize = 10;

    string clearRelationName = "";

    string crossResultRelationName = "";
    string crossFirstRelationName = "";
    string crossSecondRelationName = "";

    string distinctResultRelationName = "";
    string distinctRelationName = "";

    string exportRelationName = "";

    IndexingStrategy indexingStrategy = NOTHING;
    string indexColumnName = "";
    string indexRelationName = "";

    BinaryOperator joinBinaryOperator = NO_BINOP_CLAUSE;
    string joinResultRelationName = "";
    string joinFirstRelationName = "";
    string joinSecondRelationName = "";
    string joinFirstColumnName = "";
    string joinSecondColumnName = "";
    JoinConditionType joinConditionType = NO_JOIN_CONDITION;
    ArithmeticOperator joinArithmeticOperator = ARITH_NONE;
    int joinArithmeticNumber = 0;
    bool joinHasWhereClause = false;
    string joinWhereRelationName = "";
    string joinWhereColumnName = "";
    BinaryOperator joinWhereBinaryOperator = NO_BINOP_CLAUSE;
    int joinWhereNumber = 0;
    bool joinHasProjectClause = false;
    vector<pair<string, string>> joinProjectColumns;

    string loadRelationName = "";

    string printRelationName = "";

    string projectionResultRelationName = "";
    vector<string> projectionColumnList;
    string projectionRelationName = "";

    string renameFromColumnName = "";
    string renameToColumnName = "";
    string renameRelationName = "";

    SelectType selectType = NO_SELECT_CLAUSE;
    BinaryOperator selectionBinaryOperator = NO_BINOP_CLAUSE;
    string selectionResultRelationName = "";
    string selectionRelationName = "";
    string selectionFirstColumnName = "";
    string selectionSecondColumnName = "";
    int selectionIntLiteral = 0;

    SortingStrategy sortingStrategy = NO_SORT_CLAUSE;
    string sortResultRelationName = "";
    string sortColumnName = "";
    string sortRelationName = "";
    bool sortInPlace = false;
    vector<string> sortColumnNames;
    vector<SortingStrategy> sortStrategies;
    bool sortHasTop = false;
    int sortTopCount = 0;
    bool sortHasBottom = false;
    int sortBottomCount = 0;

    vector<string> groupByResultRelationNames;
    vector<string> groupByColumns;
    string groupByRelationName = "";
    AggregateTerm groupByHavingLeft;
    BinaryOperator groupByHavingBinaryOperator = NO_BINOP_CLAUSE;
    bool groupByHavingIsNumberComparison = true;
    int groupByHavingNumber = 0;
    AggregateTerm groupByHavingRight;
    vector<AggregateTerm> groupByReturnAggregates;

    string sourceFileName = "";
    string loadGraphName = "";
    GraphType loadGraphType = UNDIRECTED;
    
    string printGraphName = "";    // Fixes your current error
    string exportGraphName = "";
    
    // For DEGREE and PATH
        string degreeGraphName = "";
        string nodeID = "";
    string srcNodeID = "";
    string destNodeID = "";
        string pathGraphName = "";
    string pathResultGraphName = "";
    vector<PathCondition> pathConditions;
    string transactionFileName = "";
    ParsedQuery();
    void clear();
};

bool syntacticParse();
bool syntacticParseCLEAR();
bool syntacticParseCROSS();
bool syntacticParseDISTINCT();
bool syntacticParseEXPORT();
bool syntacticParseINDEX();
bool syntacticParseJOIN();
bool syntacticParseLIST();
bool syntacticParseLOAD();
bool syntacticParsePRINT();
bool syntacticParsePROJECTION();
bool syntacticParseRENAME();
bool syntacticParseSELECTION();
bool syntacticParseSORT();
bool syntacticParseSETBUFFER();
bool syntacticParseGROUPBY();
bool syntacticParseSOURCE();
bool syntacticParseLOAD_GRAPH();
bool syntacticParsePRINT_GRAPH();
bool syntacticParseEXPORT_GRAPH();
bool syntacticParseDEGREE();
bool syntacticParsePATH();
bool syntacticParseTRANSACTION();


bool isFileExists(string tableName);
bool isQueryFile(string fileName);
bool isTransactionFile(string fileName);

#endif
