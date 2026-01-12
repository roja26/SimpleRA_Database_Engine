#include "global.h"

/**
 * @brief 
 * SYNTAX: R <- CROSS relation_name relation_name
 */
bool syntacticParseCROSSTRANSPOSE()
{
    logger.log("syntacticParseCROSS");
    if (tokenizedQuery.size() != 3)
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }
    parsedQuery.queryType = CROSSTRANSPOSE;
    parsedQuery.crossTransFirstRelationName = tokenizedQuery[1];
    parsedQuery.crossTransSecondRelationName = tokenizedQuery[2];
    return true;
}

bool semanticParseCROSSTRANSPOSE()
{
    logger.log("semanticParseCROSSTRANSPOSE");
    //Both matrices must exist 

    if (!matrixCatalogue.isMatrix(parsedQuery.crossTransFirstRelationName) || !matrixCatalogue.isMatrix(parsedQuery.crossTransSecondRelationName ))
    {
        cout << "SEMANTIC ERROR:  Relations don't exist" << endl;
        return false;
    }
    return true;
}

void executeCROSSTRANSPOSE()
{
    logger.log("executeCROSSTRANSPOSE");

    Matrix matrix1 = *(matrixCatalogue.getMatrix(parsedQuery.crossTransFirstRelationName));
    Matrix matrix2 = *(matrixCatalogue.getMatrix(parsedQuery.crossTransSecondRelationName));

    
    matrix1.transpose();
    matrix2.transpose();

    int t1 = matrix1.size;
    int t2 = matrix2.size;

    int r1 = matrix1.maxRowsPerBlock;
    int r2 = matrix2.maxRowsPerBlock;

    int b1 = matrix1.blockCount;   
    int b2 = matrix2.blockCount;

    matrix1.size = t2;
    matrix2.size = t1;

    matrix1.blockCount = b2;
    matrix2.blockCount = b1;

    matrix1.maxRowsPerBlock = r2;
    matrix2.maxRowsPerBlock = r1;

    // matrix1.setProperty(t2, b2, r2, matrix2.rowsPerBlockCount);
    // matrix2.setProperty(t1, b1, r1, matrix1.rowsPerBlockCount);

    // cout << matrix1.size << " " << matrix1.blockCount << " " << matrix1.maxRowsPerBlock << endl;

    int max_size = max(matrix1.blockCount, matrix2.blockCount);
    
    for (int i = 0; i < max_size; i++) {
        // Swap blocks
        vector<vector<int>> rows1;
        vector<vector<int>> rows2;
        if (i < b1) {
            
            rows1 = bufferManager.readPage(matrix1.matrixName, i);
        }
        if (i < b2) {
            
            rows2 = bufferManager.readPage(matrix2.matrixName, i);
        }
        if (i < b1) {
            
            bufferManager.writePage(matrix2.matrixName, i, rows1, rows1.size());
        }
        if (i < b2) {
            
            bufferManager.writePage(matrix1.matrixName, i, rows2, rows2.size());
        }
    }
    
    if (b1 > b2) {
        // Delete extra blocks
        for (int i = b2; i < b1; i++) {
            bufferManager.deleteFile(matrix1.matrixName, i);
        }
    }
    if (b2 > b1) {
        // Delete extra blocks
        for (int i = b1; i < b2; i++) {
            bufferManager.deleteFile(matrix2.matrixName, i);
        }
    }
    Matrix& matrix3 = *(matrixCatalogue.getMatrix(parsedQuery.crossTransFirstRelationName));
    Matrix& matrix4 = *(matrixCatalogue.getMatrix(parsedQuery.crossTransSecondRelationName));

    matrix3.size = t2;
    matrix4.size = t1;

    matrix3.blockCount = b2;
    matrix4.blockCount = b1;

    matrix3.maxRowsPerBlock = r2;
    matrix4.maxRowsPerBlock = r1;

    // Swap rowsperblockcount
    vector<unsigned> temp = matrix3.rowsPerBlockCount;
    matrix3.rowsPerBlockCount = matrix4.rowsPerBlockCount;
    matrix4.rowsPerBlockCount = temp;


    return ;
}