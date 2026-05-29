#include "global.h"

bool syntacticParse()
{
    logger.log("syntacticParse");
    for (string &token : tokenizedQuery)
    {
        while (!token.empty() && token.back() == ';')
            token.pop_back();
    }

    string possibleQueryType = tokenizedQuery[0];

    if (tokenizedQuery.size() < 2)
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }

    if (possibleQueryType == "SETBUFFER")
        return syntacticParseSETBUFFER();
    else if (possibleQueryType == "CLEAR")
        return syntacticParseCLEAR();
    else if (possibleQueryType == "INDEX")
        return syntacticParseINDEX();
    else if (possibleQueryType == "LIST")
        return syntacticParseLIST();
    else if (possibleQueryType == "LOAD") {
        // Check if it's LOAD GRAPH
        if (tokenizedQuery.size() > 1 && tokenizedQuery[1] == "GRAPH")
            return syntacticParseLOAD_GRAPH();
        return syntacticParseLOAD();
    }
    else if (possibleQueryType == "PRINT") {
        // Check if it's PRINT GRAPH
        if (tokenizedQuery.size() > 1 && tokenizedQuery[1] == "GRAPH")
            return syntacticParsePRINT_GRAPH();
        return syntacticParsePRINT();
    }
    else if (possibleQueryType == "RENAME")
        return syntacticParseRENAME();
    else if(possibleQueryType == "EXPORT") {
        // Check if it's EXPORT GRAPH
        if (tokenizedQuery.size() > 1 && tokenizedQuery[1] == "GRAPH")
            return syntacticParseEXPORT_GRAPH();
        return syntacticParseEXPORT();
    }
    else if(possibleQueryType == "SOURCE")
        return syntacticParseSOURCE();
    else if (possibleQueryType == "TRANSACTION")
        return syntacticParseTRANSACTION();
    else if(possibleQueryType == "DEGREE") // DEGREE is a standalone command
        return syntacticParseDEGREE();
    else if(possibleQueryType == "SORT")
        return syntacticParseSORT();
    else
    {
        int arrowPos = -1;
        for (int i = 0; i < (int)tokenizedQuery.size(); i++)
        {
            if (tokenizedQuery[i] == "<-")
            {
                arrowPos = i;
                break;
            }
        }

        if (arrowPos != -1 && arrowPos + 1 < (int)tokenizedQuery.size() && tokenizedQuery[arrowPos + 1] == "GROUP")
            return syntacticParseGROUPBY();

        // Handle assignment commands: RES <- PATH ... or RES GRAPH <- PATH ...
        if (tokenizedQuery.size() >= 4 && tokenizedQuery[1] == "GRAPH" && tokenizedQuery[2] == "<-")
        {
            possibleQueryType = tokenizedQuery[3];
            if (possibleQueryType == "PATH")
                return syntacticParsePATH();
            cout << "SYNTAX ERROR" << endl;
            return false;
        }

        if (tokenizedQuery[1] != "<-" || tokenizedQuery.size() < 3)
        {
            cout << "SYNTAX ERROR" << endl;
            return false;
        }
        possibleQueryType = tokenizedQuery[2];
        if (possibleQueryType == "PROJECT")
            return syntacticParsePROJECTION();
        else if (possibleQueryType == "SELECT")
            return syntacticParseSELECTION();
        else if (possibleQueryType == "JOIN")
            return syntacticParseJOIN();
        else if (possibleQueryType == "CROSS")
            return syntacticParseCROSS();
        else if (possibleQueryType == "DISTINCT")
            return syntacticParseDISTINCT();
        else if (possibleQueryType == "SORT")
            return syntacticParseSORT();
        else if (possibleQueryType == "PATH")
            return syntacticParsePATH();
        else
        {
            cout << "SYNTAX ERROR" << endl;
            return false;
        }
    }
    return false;
}
ParsedQuery::ParsedQuery()
{
}

void ParsedQuery::clear()
{
    logger.log("ParseQuery::clear");
    this->queryType = UNDETERMINED;
    this->setBufferSize = 10;

    this->clearRelationName = "";

    this->crossResultRelationName = "";
    this->crossFirstRelationName = "";
    this->crossSecondRelationName = "";

    this->distinctResultRelationName = "";
    this->distinctRelationName = "";

    this->exportRelationName = "";

    this->indexingStrategy = NOTHING;
    this->indexColumnName = "";
    this->indexRelationName = "";

    this->joinBinaryOperator = NO_BINOP_CLAUSE;
    this->joinResultRelationName = "";
    this->joinFirstRelationName = "";
    this->joinSecondRelationName = "";
    this->joinFirstColumnName = "";
    this->joinSecondColumnName = "";
    this->joinConditionType = NO_JOIN_CONDITION;
    this->joinArithmeticOperator = ARITH_NONE;
    this->joinArithmeticNumber = 0;
    this->joinHasWhereClause = false;
    this->joinWhereRelationName = "";
    this->joinWhereColumnName = "";
    this->joinWhereBinaryOperator = NO_BINOP_CLAUSE;
    this->joinWhereNumber = 0;
    this->joinHasProjectClause = false;
    this->joinProjectColumns.clear();

    this->loadRelationName = "";

    this->printRelationName = "";

    this->projectionResultRelationName = "";
    this->projectionColumnList.clear();
    this->projectionRelationName = "";

    this->renameFromColumnName = "";
    this->renameToColumnName = "";
    this->renameRelationName = "";

    this->selectType = NO_SELECT_CLAUSE;
    this->selectionBinaryOperator = NO_BINOP_CLAUSE;
    this->selectionResultRelationName = "";
    this->selectionRelationName = "";
    this->selectionFirstColumnName = "";
    this->selectionSecondColumnName = "";
    this->selectionIntLiteral = 0;

    this->sortingStrategy = NO_SORT_CLAUSE;
    this->sortResultRelationName = "";
    this->sortColumnName = "";
    this->sortRelationName = "";
    this->sortInPlace = false;
    this->sortColumnNames.clear();
    this->sortStrategies.clear();
    this->sortHasTop = false;
    this->sortTopCount = 0;
    this->sortHasBottom = false;
    this->sortBottomCount = 0;

    this->groupByResultRelationNames.clear();
    this->groupByColumns.clear();
    this->groupByRelationName = "";
    this->groupByHavingLeft = AggregateTerm();
    this->groupByHavingBinaryOperator = NO_BINOP_CLAUSE;
    this->groupByHavingIsNumberComparison = true;
    this->groupByHavingNumber = 0;
    this->groupByHavingRight = AggregateTerm();
    this->groupByReturnAggregates.clear();

    this->sourceFileName = "";
        this->loadGraphName = "";
        this->loadGraphType = UNDIRECTED;
        this->printGraphName = "";
        this->exportGraphName = "";
        this->degreeGraphName = "";
        this->nodeID = "";
        this->srcNodeID = "";
        this->destNodeID = "";
        this->pathGraphName = "";
        this->pathResultGraphName = "";
        this->pathConditions.clear();
        this->transactionFileName = "";
}

/**
 * @brief Checks to see if source file exists. Called when LOAD command is
 * invoked.
 *
 * @param tableName 
 * @return true 
 * @return false 
 */
bool isFileExists(string tableName)
{
    string fileName = "../data/" + tableName + ".csv";
    struct stat buffer;
    return (stat(fileName.c_str(), &buffer) == 0);
}

/**
 * @brief Checks to see if source file exists. Called when SOURCE command is
 * invoked.
 *
 * @param tableName 
 * @return true 
 * @return false 
 */
bool isQueryFile(string fileName){
    fileName = "../data/" + fileName + ".ra";
    struct stat buffer;
    return (stat(fileName.c_str(), &buffer) == 0);
}
bool isTransactionFile(string fileName)
{
    fileName = "../data/" + fileName;
    struct stat buffer;
    return (stat(fileName.c_str(), &buffer) == 0);
}
