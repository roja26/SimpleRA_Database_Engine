#include "global.h"
/**
 * @brief 
 * SYNTAX: TRANSPOSE relation_name
 */
bool syntacticParseROTATE()
{
    logger.log("syntacticParseROTATE");
    if (tokenizedQuery.size() != 2)
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }
    parsedQuery.queryType = ROTATE;
    parsedQuery.printRelationName = tokenizedQuery[1];
    return true;
}

bool semanticParseROTATE()
{
    logger.log("semanticParseROTATE");
    if (!matrixCatalogue.isMatrix(parsedQuery.printRelationName))
    {
        cout << "SEMANTIC ERROR: Relation doesn't exist" << endl;
        return false;
    }
    return true;
}

void executeROTATE()
{
    logger.log("executeROTATE");
    Matrix* matrix = matrixCatalogue.getMatrix(parsedQuery.printRelationName);
    matrix->rotate();
    return;
}