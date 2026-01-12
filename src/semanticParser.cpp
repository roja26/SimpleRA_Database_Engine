#include"global.h"

bool semanticParse(){
    logger.log("semanticParse");
    switch(parsedQuery.queryType){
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
        case INPLACE_SORT: return semanticParseSORT();
        case SOURCE: return semanticParseSOURCE();
        case LOAD_MATRIX: return semanticParseLOADMATRIX();
        case PRINT_MATRIX: return semanticParsePRINTMATRIX();
        case EXPORT_MATRIX: return semanticParseEXPORTMATRIX();
        case TRANSPOSE: return semanticParseTRANSPOSE();
        case ROTATE: return semanticParseROTATE();
        case CHECKANTISYM: return semanticParseCHECKANTISYM();
        case CROSSTRANSPOSE: return semanticParseCROSSTRANSPOSE();
        case ORDER_BY: return semanticParseORDERBY();
        case GROUP_BY: return semanticParseGROUPBY();
        case SEARCH: return semanticParseSEARCH();
        case INSERT: return semanticParseINSERT();
        case DELETE: return semanticParseDELETE();
        case UPDATE: return semanticParseUPDATE();
        default: cout<<"SEMANTIC ERROR"<<endl;
    }

    return false;
}