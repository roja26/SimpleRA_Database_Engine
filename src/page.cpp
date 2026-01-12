#include "global.h"
/**
 * @brief Construct a new Page object. Never used as part of the code
 *
 */
Page::Page()
{
    this->pageName = "";
    this->tableName = "";
    this->pageIndex = -1;
    this->rowCount = 0;
    this->columnCount = 0;
    this->rows.clear();
}

/**
 * @brief Construct a new Page:: Page object given the table name and page
 * index. When tables are loaded they are broken up into blocks of BLOCK_SIZE
 * and each block is stored in a different file named
 * "<tablename>_Page<pageindex>". For example, If the Page being loaded is of
 * table "R" and the pageIndex is 2 then the file name is "R_Page2". The page
 * loads the rows (or tuples) into a vector of rows (where each row is a vector
 * of integers).
 *
 * @param tableName 
 * @param pageIndex 
 */
Page::Page(string tableName, int pageIndex)
{
    logger.log("Page::Page");
    this->tableName = tableName;
    this->pageIndex = pageIndex;
    this->pageName = "../data/temp/" + this->tableName + "_Page" + to_string(pageIndex);
    Table table = *tableCatalogue.getTable(tableName);
    this->columnCount = table.columnCount;
    uint maxRowCount = table.maxRowsPerBlock;
    vector<int> row(columnCount, 0);
    this->rows.assign(maxRowCount, row);

    ifstream fin(pageName, ios::in);
    this->rowCount = table.rowsPerBlockCount[pageIndex];
    int number;
    for (uint rowCounter = 0; rowCounter < this->rowCount; rowCounter++)
    {
        for (int columnCounter = 0; columnCounter < columnCount; columnCounter++)
        {
            // cout << number << endl;
            fin >> number;
            this->rows[rowCounter][columnCounter] = number;
        }
    }
    fin.close();
}


// Page::Page(string tableName, string indexName, int colIndex, int pageIndex){
//     logger.log("Page::IndexPage");
//     this->tableName = indexName;
//     this->pageIndex = pageIndex;
//     this->pageName = "../data/temp/" + indexName + "_Page" + to_string(pageIndex);
//     this->columnCount = 3;
//     Table table = *tableCatalogue.getTable(tableName);
//     uint maxRowCount = table.bptreeIndexManagers[0].maxKeysPerNode;
//     vector<int> row(columnCount, 0);
//     this->rows.assign(maxRowCount, row);

//     ifstream fin(pageName, ios::in);
//     this->rowCount = table.bptreeIndexManagers[colIndex].rowsPerBlockCount[pageIndex];
//     int number;
//     for (uint rowCounter = 0; rowCounter < this->rowCount; rowCounter++)
//     {
//         for (int columnCounter = 0; columnCounter < columnCount; columnCounter++)
//         {
//             // cout << number << endl;
//             fin >> number;
//             this->rows[rowCounter][columnCounter] = number;
//         }
//     }
//     fin.close();
// }

Page::Page(string matrixName, int pageIndex, int size)
{
    logger.log("Page::Page for Matrix");
    this->tableName = matrixName;
    this->pageIndex = pageIndex;
    this->pageName = "../data/temp/" + matrixName + "_Page" + to_string(pageIndex);
    // Table table = *tableCatalogue.getTable(tableName);
    Matrix matrix = *matrixCatalogue.getMatrix(matrixName);
    this->columnCount = matrix.size;
    // this->rowCount = matrix.size;
    uint maxRowCount = matrix.maxRowsPerBlock;
    vector<int> row(columnCount, 0);
    this->rows.assign(maxRowCount, row);
    
    ifstream fin(pageName, ios::in);
    this->rowCount = matrix.rowsPerBlockCount[pageIndex];
    int number;
    for (uint rowCounter = 0; rowCounter < this->rowCount; rowCounter++)
    {
        for (int columnCounter = 0; columnCounter < this->columnCount; columnCounter++)
        {
            // cout << number << endl;
            fin >> number;
            this->rows[rowCounter][columnCounter] = number;
        }
    }
    fin.close();
    // cout << "yay" << endl;
}

/**
 * @brief Get row from page indexed by rowIndex
 * 
 * @param rowIndex 
 * @return vector<int> 
 */
vector<int> Page::getRow(int rowIndex)
{
    logger.log("Page::getRow");
    // cout << rowIndex << "**" << this->rowCount << endl;
    vector<int> result;
    result.clear();
    if (rowIndex >= this->rowCount)
        return result;
    // cout << this->rows[rowIndex].size() << "*" << endl;
    return this->rows[rowIndex];
}

// void Page::updateRow(vector<int> newRow, int rowIndex){
//     logger.log("Page::updateRow");
//     this->rows[rowIndex] = newRow;
//     return;

// }

Page::Page(string tableName, int pageIndex, vector<vector<int>> rows, int rowCount)
{
    logger.log("Page::PageNew");
    this->tableName = tableName;
    this->pageIndex = pageIndex;
    this->rows = rows;
    this->rowCount = rowCount;
    this->columnCount = rows[0].size();
    this->pageName = "../data/temp/"+this->tableName + "_Page" + to_string(pageIndex);
}

/**
 * @brief writes current page contents to file.
 * 
 */
void Page::writePage()
{
    logger.log("Page::writePage");
    ofstream fout(this->pageName, ios::trunc);
    for (int rowCounter = 0; rowCounter < this->rowCount; rowCounter++)
    {
        for (int columnCounter = 0; columnCounter < this->columnCount; columnCounter++)
        {
            if (columnCounter != 0)
                fout << " ";
            fout << this->rows[rowCounter][columnCounter];
        }
        fout << endl;
    }
    fout.close();
}

// void Page::updatePage(vector<int> newRow) {
//     logger.log("Page::updatePage");
//     this->rowCount += 1;
//     for (int i=0; i<newRow.size(); i++){
//         this->rows[this->rowCount-1][i] = newRow[i];
//     }
//     ofstream fout(this->pageName, ios::app);
//     for (int columnCounter = 0; columnCounter < this->columnCount; columnCounter++)
//     {
//         if (columnCounter != 0)
//             fout << " ";
//         fout << newRow[columnCounter];
//     }  
//     fout << endl;
//     fout.close();
//     cout << "Page Row Count: " << this->rowCount  << endl;
//     for (int i=0; i<this->rowCount; i++){
//         for (int j=0; j<this->columnCount; j++){
//             cout << this->rows[i][j] << " ";
//         }
//         cout << endl;
//     }
// }

vector<vector<int> > Page::readPage(string matrixName, int pageIndex) {
    logger.log("Page::readPage");
    this->pageName = "../data/temp/" + matrixName + "_Page" + to_string(pageIndex);
    ifstream fin(this->pageName);
    Matrix *matrix = matrixCatalogue.getMatrix(matrixName);
    this->rowCount = matrix->rowsPerBlockCount[pageIndex];
    // cout << rowCount << endl;
    // this->columnCount = matrix->columnPerBlockCount[rowIndex][colIndex];
    this->rows = vector<vector<int> >(this->rowCount, vector<int>(matrix->size));
    // cout << "m" << endl;
    for(int i=0; i<this->rowCount; i++) {
        for(int j=0; j<matrix->size; j++) {
            // cout << i << j << endl;
            fin >> this->rows[i][j];
            

        }
    }
    fin.close();

    return this->rows;
}
