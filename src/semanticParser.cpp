#include"global.h"

bool semanticParse(){
    logger.log("semanticParse");
    switch(parsedQuery.queryType){
        case SETBUFFER: return semanticParseSETBUFFER();
        case CLEAR: return semanticParseCLEAR();
        case CROSS: return semanticParseCROSS();
        case DISTINCT: return semanticParseDISTINCT();
        case EXPORT: return semanticParseEXPORT();
        case INDEX: return semanticParseINDEX();
        case JOIN: return semanticParseJOIN();
        case LIST: return semanticParseLIST();
        case LOAD: return semanticParseLOAD();
        case PRINT: return semanticParsePRINT();
        case PROJECTION: return semanticParsePROJECTION();
        case RENAME: return semanticParseRENAME();
        case SELECTION: return semanticParseSELECTION();
        case SORT: return semanticParseSORT();
        case GROUPBY: return semanticParseGROUPBY();
        case SOURCE: return semanticParseSOURCE();
        case LOAD_GRAPH: return semanticParseLOAD_GRAPH();
        case PRINT_GRAPH: return semanticParsePRINT_GRAPH();
        case EXPORT_GRAPH: return semanticParseEXPORT_GRAPH();
        case DEGREE: return semanticParseDEGREE();
        case PATH: return semanticParsePATH();
        case TRANSACTION: return semanticParseTRANSACTION();
        default: cout<<"SEMANTIC ERROR"<<endl;
    }

    return false;
}
