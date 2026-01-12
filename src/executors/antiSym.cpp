#include "global.h"

/**
 * @brief 
 * SYNTAX: R <- CROSS relation_name relation_name
 */
bool syntacticParseCHECKANTISYM()
{
    logger.log("syntacticParseCROSS");
    if (tokenizedQuery.size() != 3)
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }
    parsedQuery.queryType = CHECKANTISYM;
    parsedQuery.antiSymFirstRelationName = tokenizedQuery[1];
    parsedQuery.antiSymSecondRelationName = tokenizedQuery[2];
    return true;
}

bool semanticParseCHECKANTISYM()
{
    logger.log("semanticParseCHECKANTISYM");
    //Both matrices must exist 

    if (!matrixCatalogue.isMatrix(parsedQuery.antiSymFirstRelationName) || !matrixCatalogue.isMatrix(parsedQuery.antiSymSecondRelationName ))
    {
        cout << "SEMANTIC ERROR:  Relations don't exist" << endl;
        return false;
    }
    return true;
}

bool executeCHECKANTISYM()
{
    logger.log("executeCHECKANTISYM");

    Matrix matrix1 = *(matrixCatalogue.getMatrix(parsedQuery.antiSymFirstRelationName));
    Matrix matrix2 = *(matrixCatalogue.getMatrix(parsedQuery.antiSymSecondRelationName));

    vector<string> columns;

    if (matrix1.size != matrix2.size){
        cout << "False" << endl;
        return false;
    }

    matrix2.transpose();

    
    for (int i = 0; i < matrix2.size; i++) {
        int page = i / matrix2.maxRowsPerBlock;        // Determine the page for row i
        int row_in_page = i % matrix2.maxRowsPerBlock; // Row index within the page
        bufferManager.cleanBufferManager();

        // Load page containing row i
        Page page_2_obj = bufferManager.getPage(matrix2.matrixName, page, matrix2.size);
        Page page_1_obj = bufferManager.getPage(matrix1.matrixName, page, matrix1.size);
        
        vector<int> row_1 = page_1_obj.getRow(row_in_page);
        vector<int> row_2 = page_2_obj.getRow(row_in_page);

        for (int j = 0; j<matrix2.size; j++){
            if(row_1[j] + row_2[j] != 0){
                cout << "False" << endl;
                return false;
            }
        }
    }
    
    cout << "True" << endl;
    return true;
}