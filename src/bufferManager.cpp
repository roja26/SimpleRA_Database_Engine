#include "global.h"

BufferManager::BufferManager()
{
    logger.log("BufferManager::BufferManager");
}

/**
 * @brief Function called to read a page from the buffer manager. If the page is
 * not present in the pool, the page is read and then inserted into the pool.
 *
 * @param tableName 
 * @param pageIndex 
 * @return Page 
 */
Page BufferManager::getPage(string tableName, int pageIndex)
{
    logger.log("BufferManager::getPage");
    string pageName = "../data/temp/"+tableName + "_Page" + to_string(pageIndex);
    if (this->inPool(pageName))
        return this->getFromPool(pageName);
    else
        return this->insertIntoPool(tableName, pageIndex);
}

// Page BufferManager::readPage(string tableName, string indexName, int colIndex, int pageIndex)
// {
//     logger.log("BufferManager::getIndexPage");
//     // string pageName = "../data/temp/"+tableName + "_Page" + to_string(pageIndex);
//     Page page(tableName, indexName, colIndex, pageIndex);
//     return page;
// }
bool BufferManager::readPage(string indexFilePrefix, int pageIndex, vector<vector<int>> &pageData) {
    logger.log("BufferManager::readIndexPage");

    string pageName = "../data/temp/" + indexFilePrefix + "_Page" + to_string(pageIndex);
    ifstream fin(pageName, ios::in);
    if (!fin.is_open()) {
        // Page doesn't exist
        return false;
    }

    pageData.clear();
    string line;
    while (getline(fin, line)) {
        istringstream iss(line);
        vector<int> row;
        int val;
        while (iss >> val) {
            row.push_back(val);
        }
        if (!row.empty()) {
            pageData.push_back(row);
        }
    }

    fin.close();
    return true;
}

Page BufferManager::getPage(string matrixName, int pageIndex, int size)
{
    logger.log("BufferManager::getPage Matrix");
    string pageName = "../data/temp/"+matrixName + "_Page" + to_string(pageIndex);
    if (this->inPool(pageName))
        return this->getFromPool(pageName);
    else
        return this->insertIntoPool(matrixName, pageIndex, size);
}

/**
 * @brief Checks to see if a page exists in the pool
 *
 * @param pageName 
 * @return true 
 * @return false 
 */
bool BufferManager::inPool(string pageName)
{
    logger.log("BufferManager::inPool");
    for (auto page : this->pages)
    {
        if (pageName == page.pageName)
            return true;
    }
    return false;
}

/**
 * @brief If the page is present in the pool, then this function returns the
 * page. Note that this function will fail if the page is not present in the
 * pool.
 *
 * @param pageName 
 * @return Page 
 */
Page BufferManager::getFromPool(string pageName)
{
    logger.log("BufferManager::getFromPool");
    for (auto page : this->pages)
        if (pageName == page.pageName)
            return page;
}

/**
 * @brief Inserts page indicated by tableName and pageIndex into pool. If the
 * pool is full, the pool ejects the oldest inserted page from the pool and adds
 * the current page at the end. It naturally follows a queue data structure. 
 *
 * @param tableName 
 * @param pageIndex 
 * @return Page 
 */
Page BufferManager::insertIntoPool(string tableName, int pageIndex)
{
    logger.log("BufferManager::insertIntoPool");
    Page page(tableName, pageIndex);
    if (this->pages.size() >= BLOCK_COUNT)
        pages.pop_front();
    pages.push_back(page);
    return page;
}

Page BufferManager::insertIntoPool(string matrixName, int pageIndex, int size)
{
    logger.log("BufferManager::insertIntoPoolMatrix");
    Page page(matrixName, pageIndex, size);
    if (this->pages.size() >= BLOCK_COUNT)
        pages.pop_front();
    pages.push_back(page);
    return page;
}

/**
 * @brief The buffer manager is also responsible for writing pages. This is
 * called when new tables are created using assignment statements.
 *
 * @param tableName 
 * @param pageIndex 
 * @param rows 
 * @param rowCount 
 */
void BufferManager::writePage(string tableName, int pageIndex, vector<vector<int>> rows, int rowCount)
{
    logger.log("BufferManager::writePage");
    Page page(tableName, pageIndex, rows, rowCount);
    page.writePage();
    if(this->inPool(page.pageName)) {
        this->pages.clear();
    }
}

// void BufferManager::updatePage(string tableName, int pageIndex, vector<int> newRow)
// {
//     logger.log("BufferManager::updatePage");
//     Page page(tableName, pageIndex);
//     page.updatePage(newRow);
// }

void BufferManager::writePage(string matrixName, int pageIndex, int size)
{
    logger.log("BufferManager::writePageMatrix");
    Page page(matrixName, pageIndex, size);
    page.writePage();
}

/**
 * @brief Deletes file names fileName
 *
 * @param fileName 
 */
void BufferManager::deleteFile(string fileName)
{
    
    if (remove(fileName.c_str()))
        logger.log("BufferManager::deleteFile: Err");
        else logger.log("BufferManager::deleteFile: Success");
}

/**
 * @brief Overloaded function that calls deleteFile(fileName) by constructing
 * the fileName from the tableName and pageIndex.
 *
 * @param tableName 
 * @param pageIndex 
 */
void BufferManager::deleteFile(string tableName, int pageIndex)
{
    logger.log("BufferManager::deleteFile");
    string fileName = "../data/temp/"+tableName + "_Page" + to_string(pageIndex);
    // add code to delete index here (iterate over all indexes)
    this->deleteFile(fileName);
}

void BufferManager::cleanBufferManager(){
    this->pages.clear();
}

vector<vector<int> > BufferManager::readPage(string matrixName, int pageIndex)
{
    logger.log("BufferManager::readPage");
    Page page;
    return page.readPage(matrixName, pageIndex);
}