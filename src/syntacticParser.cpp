#include "global.h"

bool syntacticParse()
{
    logger.log("syntacticParse");
    string possibleQueryType = tokenizedQuery[0];

    if (tokenizedQuery.size() < 2)
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }

    if (possibleQueryType == "CLEAR")
        return syntacticParseCLEAR();
    else if (possibleQueryType == "INDEX")
        return syntacticParseINDEX();
    else if (possibleQueryType == "LIST")
        return syntacticParseLIST();
    else if (possibleQueryType == "LOAD"){
        // cout << tokenizedQuery[1] << endl;
        if (tokenizedQuery[1] == "MATRIX") {
            // cout << "*" << endl;
            return syntacticParseLOADMATRIX();
        }
        return syntacticParseLOAD();
    }
    else if (possibleQueryType == "PRINT"){
        if (tokenizedQuery[1] == "MATRIX") {
            // cout << "*" << endl;
            return syntacticParsePRINTMATRIX();
        }
        return syntacticParsePRINT();
    }
    else if (possibleQueryType == "RENAME")
        return syntacticParseRENAME();
    else if(possibleQueryType == "EXPORT"){
        if (tokenizedQuery[1] == "MATRIX") {
            // cout << "*" << endl;
            return syntacticParseEXPORTMATRIX();
        }
        return syntacticParseEXPORT();
    }
    else if(possibleQueryType == "SOURCE")
        return syntacticParseSOURCE();
    else if (possibleQueryType == "TRANSPOSE")
        return syntacticParseTRANSPOSE();
    else if (possibleQueryType == "ROTATE")
        return syntacticParseROTATE();
    else if (possibleQueryType == "CHECKANTISYM")
        return syntacticParseCHECKANTISYM();
    else if (possibleQueryType == "CROSSTRANSPOSE")
        return syntacticParseCROSSTRANSPOSE();
    else if (possibleQueryType == "SORT"){
        return syntacticParseSORT();
    }
    else if (possibleQueryType == "INSERT"){
        return syntacticParseINSERT();
    }
    else if (possibleQueryType == "DELETE"){
        return syntacticParseDELETE();
    }
    else if (possibleQueryType == "UPDATE"){
        return syntacticParseUPDATE();
    }
    
    else
    {
        string resultantRelationName = possibleQueryType;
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
        // else if (possibleQueryType == "SORT")
        //     return syntacticParseSORT();
        else if (possibleQueryType == "ORDER" && tokenizedQuery[3] == "BY"){
            return syntacticParseORDERBY();
        }
        else if (possibleQueryType == "GROUP" && tokenizedQuery[3] == "BY"){
            return syntacticParseGROUPBY();
        }
        else if (possibleQueryType == "SEARCH"){
            return syntacticParseSEARCH();
        }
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

    this->loadRelationName = "";
    // this->loadMatrixRelationName = "";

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
    this->sortColumnNames = vector<string>{};
    this->sortColumnIndices = vector<int>{};
    this->sortingStrategies = vector<SortingStrategy>{};

    this->groupByResultRelationName = "";
    this->groupByRelationName = "";
    this->groupByAttribute1 = "";
    this->groupByAttribute2 = "";
    
    this->groupByAttribute2FuncName="";
    this->groupByAttribute3FuncName="";
    this->groupByAttribute3="";
    this->aggregateFunctionConditionValue=-1;
    this->groupByBinaryOperator = NO_BINOP_CLAUSE;

    this->searchResultRelationName = "";
    this->searchRelationName = "";
    this->searchColumnName = "";
    this->searchColumnValue = 0;
    this->searchBinaryOperator = "";

    this->insertRelationName = "";
    this->insertColumnNames = vector<string>{};
    this->insertColumnValues = vector<int>{};

    this->deleteBinaryOperator = "";
    this->deleteRelationName = "";
    this->deleteColumnName = "";
    this->deleteColumnValue = 0;

    this->sourceFileName = "";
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
