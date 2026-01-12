#ifndef LOGGER_H
#define LOGGER_H

#include"logger.h"

#endif
/**
 * @brief The Page object is the main memory representation of a physical page
 * (equivalent to a block). The page class and the page.h header file are at the
 * bottom of the dependency tree when compiling files. 
 *<p>
 * Do NOT modify the Page class. If you find that modifications
 * are necessary, you may do so by posting the change you want to make on Moodle
 * or Teams with justification and gaining approval from the TAs. 
 *</p>
 */

class Page{

    public:

    string pageName = "";
    // string matrixName = "";
    Page();
    Page(string tableName, int pageIndex);
    Page(string tableName, int pageIndex, vector<vector<int>> rows, int rowCount);
    Page(string matrixName, int pageIndex, int size);
    // Page(string tableName, string indexName, int colIndex, int pageIndex);
    vector<int> getRow(int rowIndex);
    void writePage();
    void updatePage(vector<int> newRow);
    // void updateRow(vector<int> newRow, int rowIndex);
    vector<vector<int> > readPage(string matrixName, int pageIndex);
    int rowCount;
    vector<vector<int>> rows;
    string tableName;
    string pageIndex;
    int columnCount;
    
};