#include"global.h"

void executeCommand(){

    switch(parsedQuery.queryType){
        case CLEAR: executeCLEAR(); break;
        case CROSS: executeCROSS(); break;
        case DISTINCT: executeDISTINCT(); break;
        case EXPORT: executeEXPORT(); break;
        case INDEX: executeINDEX(); break;
        case JOIN: executeJOIN(); break;
        case LIST: executeLIST(); break;
        case LOAD: executeLOAD(); break;
        case PRINT: executePRINT(); break;
        case PROJECTION: executePROJECTION(); break;
        case RENAME: executeRENAME(); break;
        case SELECTION: executeSELECTION(); break;
        case INPLACE_SORT: executeSORT(); break;
        case SOURCE: executeSOURCE(); break;
        case LOAD_MATRIX: executeLOADMATRIX(); break;
        case PRINT_MATRIX: executePRINTMATRIX(); break;
        case EXPORT_MATRIX: executeEXPORTMATRIX(); break;
        case TRANSPOSE: executeTRANSPOSE(); break;
        case ROTATE: executeROTATE(); break;
        case CHECKANTISYM: executeCHECKANTISYM(); break;
        case CROSSTRANSPOSE: executeCROSSTRANSPOSE(); break;
        case ORDER_BY: executeORDERBY(); break;
        case GROUP_BY: executeGROUPBY(); break;
        case SEARCH: executeSEARCH(); break;
        case INSERT: executeINSERT(); break;
        case DELETE: executeDELETE(); break;
        case UPDATE: executeUPDATE(); break;
        default: cout<<"PARSING ERROR"<<endl;
    }

    return;
}

void printRowCount(int rowCount){
    cout<<"\n\nRow Count: "<<rowCount<<endl;
    return;
}