#include "global.h"

Cursor::Cursor(string tableName, int pageIndex)
{
    logger.log("Cursor::Cursor");
    this->page = bufferManager.getPage(tableName, pageIndex);
    this->pagePointer = 0;
    this->tableName = tableName;
    this->pageIndex = pageIndex;
}

Cursor::Cursor(string matrixName, int pageIndex, int size)
{
    logger.log("Cursor::Cursor Matrix");
    this->page = bufferManager.getPage(matrixName, pageIndex, size);
    this->pagePointer = 0;
    this->matrixName = matrixName;
    this->pageIndex = pageIndex;
}

/**
 * @brief This function reads the next row from the page. The index of the
 * current row read from the page is indicated by the pagePointer(points to row
 * in page the cursor is pointing to).
 *
 * @return vector<int> 
 */
vector<int> Cursor::getNext()
{
    logger.log("Cursor::getNext");
    // cout << this->page.rowCount << "yo" << endl;
    vector<int> result = this->page.getRow(this->pagePointer);
    
    this->pagePointer++;
    if(result.empty()){
        // cout << this->tableName << endl;
        tableCatalogue.getTable(this->tableName)->getNextPage(this);
        if(!this->pagePointer){
            result = this->page.getRow(this->pagePointer);
            this->pagePointer++;
        }
    }
    return result;
}

vector<int> Cursor::getNextMatrix()
{
    logger.log("Cursor::geNextMatrix");
    vector<int> result = this->page.getRow(this->pagePointer);
    this->pagePointer++;
    if(result.empty()){
        // cout << this->matrixName << endl; // passing as empty
        matrixCatalogue.getMatrix(this->matrixName)->getNextPage(this);
        if(!this->pagePointer){
            result = this->page.getRow(this->pagePointer);
            this->pagePointer++;
        }
    }
    return result;
}

/**
 * @brief Function that loads Page indicated by pageIndex. Now the cursor starts
 * reading from the new page.
 *
 * @param pageIndex 
 */
void Cursor::nextPage(int pageIndex)
{
    logger.log("Cursor::nextPage");
    this->page = bufferManager.getPage(this->tableName, pageIndex);
    this->pageIndex = pageIndex;
    this->pagePointer = 0;
}

void Cursor::nextPageMatrix(int pageIndex, int size)
{
    logger.log("Cursor::nextPageMatrix");
    this->page = bufferManager.getPage(this->matrixName, pageIndex, size);
    this->pageIndex = pageIndex;
    this->pagePointer = 0;
}