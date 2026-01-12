#ifndef CURSOR_H
#define CURSOR_H

# include "cursor.h"

#endif
#ifndef MATRIX_H
#define MATRIX_H




// enum IndexingStrategy
// {
//     BTREE,
//     HASH,
//     NOTHING
// };

/**
 * @brief The Table class holds all information related to a loaded table. It
 * also implements methods that interact with the parsers, executors, cursors
 * and the buffer manager. There are typically 2 ways a table object gets
 * created through the course of the workflow - the first is by using the LOAD
 * command and the second is to use assignment statements (SELECT, PROJECT,
 * JOIN, SORT, CROSS and DISTINCT). 
 *
 */
class Matrix
{
    vector<unordered_set<int>> distinctValuesInColumns;

public:
    string sourceFileName = "";
    string matrixName = "";
    uint size = 0;
    // vector<string> columns;
    // vector<uint> distinctValuesPerColumnCount;
    // uint columnCount = 0;
    // long long int rowCount = 0;
    uint blockCount = 0;
    uint maxRowsPerBlock = 0;
    vector<uint> rowsPerBlockCount;
    bool indexed = false;
    // string indexedColumn = "";
    // IndexingStrategy indexingStrategy = NOTHING;
    
    bool extractSize(string firstLine);
    // bool extractColumnNames(string firstLine);
    bool blockify();
    void updateStatistics(vector<int> row);
    Matrix();
    Matrix(string matrixName);
    Matrix(string matrixName, int size);
    bool load();
    // bool isColumn(string columnName);
    void renameMatrix(string prevMatrixname, string newMatrixName);
    void print();
    void makePermanent();
    bool isPermanent();
    void getNextPage(Cursor *cursor);
    Cursor getCursor();
    // int getColumnIndex(string columnName);
    void unload();
    void transpose();
    void rotate();
    void crossTranspose();
    void checkAntiSymmetry();
    void setProperty(int size, int blockCount, int maxRowsPerBlock, vector<uint> rowsPerBlockCount);
    // void rotate();
    // void crossTranspose();
    

    /**
 * @brief Static function that takes a vector of valued and prints them out in a
 * comma seperated format.
 *
 * @tparam T current usaages include int and string
 * @param row 
 */
template <typename T>
void writeRow(vector<T> row, ostream &fout, long long PRINT_COUNT, int flag)
{
    // cout << "*" << endl;
    logger.log("Matrix::printRow");
    uint max_col = 0;
    if (flag == 1){
        max_col = min((long long)PRINT_COUNT, (long long)this->size);
    }
    else if(flag == 0){
        max_col = row.size();
    }
    // uint max_col = min((long long)PRINT_COUNT, (long long)this->size);
    for (int columnCounter = 0; columnCounter < max_col; columnCounter++)
    {
        if (columnCounter != 0)
            fout << ", ";
        fout << row[columnCounter];
    }
    fout << endl;
}

/**
 * @brief Static function that takes a vector of valued and prints them out in a
 * comma seperated format.
 *
 * @tparam T current usaages include int and string
 * @param row 
 */
template <typename T>
void writeRow(vector<T> row)
{
    logger.log("Matrix::printRow");
    ofstream fout(this->sourceFileName, ios::app);
    this->writeRow(row, fout);
    fout.close();
}
};

#endif
