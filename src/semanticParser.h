#ifndef SEMANTICPARSER_H
#define SEMANTICPARSER_H
#include"syntacticParser.h"

bool semanticParse();

bool semanticParseSETBUFFER();
bool semanticParseCLEAR();
bool semanticParseCROSS();
bool semanticParseDISTINCT();
bool semanticParseEXPORT();
bool semanticParseINDEX();
bool semanticParseJOIN();
bool semanticParseLIST();
bool semanticParseLOAD();
bool semanticParsePRINT();
bool semanticParsePROJECTION();
bool semanticParseRENAME();
bool semanticParseSELECTION();
bool semanticParseSORT();
bool semanticParseGROUPBY();
bool semanticParseSOURCE();
bool semanticParseLOAD_GRAPH();
bool semanticParsePRINT_GRAPH();
bool semanticParseEXPORT_GRAPH();
bool semanticParseDEGREE();
bool semanticParsePATH();
bool semanticParseTRANSACTION();


#endif
