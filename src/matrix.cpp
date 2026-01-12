# include "global.h"
# include "matrix.h"

/**
 * @brief Construct a new Table:: Table object
 *
 */
Matrix::Matrix()
{
    logger.log("Matrix::Matrix");
}

/**
 * @brief Construct a new Table:: Table object used in the case where the data
 * file is available and LOAD command has been called. This command should be
 * followed by calling the load function;
 *
 * @param tableName 
 */
Matrix::Matrix(string matrixName)
{
    logger.log("Matrix::Matrix");
    this->sourceFileName = "../data/" + matrixName + ".csv";
    this->matrixName = matrixName;
}

/**
 * @brief Construct a new Table:: Table object used when an assignment command
 * is encountered. To create the table object both the table name and the
 * columns the table holds should be specified.
 *
 * @param tableName 
 * @param columns 
 */
Matrix::Matrix(string matrixName, int size)
{
    logger.log("Matrix::Matrix");
    this->sourceFileName = "../data/temp/" +matrixName + ".csv";
    this->size = size;
    // this->columns = columns;
    // this->columnCount = columns.size();
    this->maxRowsPerBlock = (uint)((BLOCK_SIZE * 40000) / (sizeof(int) * this->size));
    // this->writeRow<string>(columns);
}

void Matrix::setProperty(int size, int blockCount, int maxRowsPerBlock, vector<uint> rowsPerBlockCount)
{
    this->size = size;
    this->blockCount = blockCount;
    this->maxRowsPerBlock = maxRowsPerBlock;
    this->rowsPerBlockCount = rowsPerBlockCount;

}

/**
 * @brief The load function is used when the LOAD command is encountered. It
 * reads data from the source file, splits it into blocks and updates table
 * statistics.
 *
 * @return true if the table has been successfully loaded 
 * @return false if an error occurred 
 */
bool Matrix::load()
{
    logger.log("Matrix::load");
    fstream fin(this->sourceFileName, ios::in);
    string line;
    if (getline(fin, line))
    {
        fin.close();
        if (this->extractSize(line))
            if (this->blockify())
                return true;
    }
    fin.close();
    return false;
}

/**
 * @brief Function extracts column names from the header line of the .csv data
 * file. 
 *
 * @param line 
 * @return true if column names successfully extracted (i.e. no column name
 * repeats)
 * @return false otherwise
 */
bool Matrix::extractSize(string firstLine){

    logger.log("Matrix:extractColumnSize");
    // unordered_set<string> columnNames;
    string word;
    stringstream s(firstLine);
    int columnNumber = 0;
    while (getline(s, word, ','))
    {
        // word.erase(std::remove_if(word.begin(), word.end(), ::isspace), word.end());
        columnNumber++;
    }
    this->size = columnNumber;
    this->maxRowsPerBlock = (uint)((BLOCK_SIZE * 40000) / (sizeof(int) * this->size)); // check if 1000 or something else
    return true;
}

bool Matrix::blockify()
{
    logger.log("Matrix::blockify");
    ifstream fin(this->sourceFileName, ios::in);
    string line, word;
    vector<int> row(this->size, 0);
    vector<vector<int>> rowsInPage(this->maxRowsPerBlock, row);
    int pageCounter = 0;
    unordered_set<int> dummy;
    dummy.clear();
    // this->distinctValuesInColumns.assign(this->columnCount, dummy);
    // this->distinctValuesPerColumnCount.assign(this->columnCount, 0);
    // getline(fin, line);
    while (getline(fin, line))
    {
        stringstream s(line);
        for (int columnCounter = 0; columnCounter < this->size; columnCounter++)
        {
            if (!getline(s, word, ','))
                return false;
            row[columnCounter] = stoi(word);
            rowsInPage[pageCounter][columnCounter] = row[columnCounter];
        }
        pageCounter++;
        // this->updateStatistics(row);
        if (pageCounter == this->maxRowsPerBlock)
        {
            bufferManager.writePage(this->matrixName, this->blockCount, rowsInPage, pageCounter);
            this->blockCount++;
            this->rowsPerBlockCount.emplace_back(pageCounter);
            pageCounter = 0;
        }
    }
    if (pageCounter)
    {
        bufferManager.writePage(this->matrixName, this->blockCount, rowsInPage, pageCounter);
        this->blockCount++;
        this->rowsPerBlockCount.emplace_back(pageCounter);
        pageCounter = 0;
    }

    if (this->size == 0)
        return false;
    // this->distinctValuesInColumns.clear();
    return true;
}

/**
 * @brief Function prints the first few rows of the table. If the table contains
 * more rows than PRINT_COUNT, exactly PRINT_COUNT rows are printed, else all
 * the rows are printed.
 *
 */
void Matrix::print()
{
    logger.log("Matrix::print");
    uint count = min((long long)PRINT_COUNT, (long long)this->size);

    //print headings
    // this->writeRow(this->size, cout);
    Cursor cursor(this->matrixName, 0, this->size);
    // cout << this->size << " " << this->blockCount << " " << this->maxRowsPerBlock << endl;
    vector<int> row;
    for (int rowCounter = 0; rowCounter < count; rowCounter++)
    {
        // cout << row[0] << endl;
        row = cursor.getNextMatrix();
        int flag = 1;
        this->writeRow(row, cout, PRINT_COUNT, flag);
        // row = cursor.getNext();
    }
    printRowCount(this->size);
}

/**
 * @brief The unload function removes the table from the database by deleting
 * all temporary files created as part of this table
 *
 */
void Matrix::unload(){
    logger.log("Matrix::~unload");
    for (int pageCounter = 0; pageCounter < this->blockCount; pageCounter++)
        bufferManager.deleteFile(this->matrixName, pageCounter);
    if (!isPermanent())
        bufferManager.deleteFile(this->sourceFileName);
}

/**
 * @brief Function to check if table is already exported
 *
 * @return true if exported
 * @return false otherwise
 */
bool Matrix::isPermanent()
{
    logger.log("Matrix::isPermanent");
    if (this->sourceFileName == "../data/" + this->matrixName + ".csv")
    return true;
    return false;
}

/**
 * @brief This function returns one row of the table using the cursor object. It
 * returns an empty row is all rows have been read.
 *
 * @param cursor 
 * @return vector<int> 
 */
void Matrix::getNextPage(Cursor *cursor)
{
    logger.log("Matrix::getNext");
        if (cursor->pageIndex < this->blockCount - 1)
        {   
            cursor->nextPageMatrix(cursor->pageIndex+1, this->size);
        }
    return;
}

/**
 * @brief called when EXPORT command is invoked to move source file to "data"
 * folder.
 *
 */
void Matrix::makePermanent()
{
    logger.log("Matrix::makePermanent");
    if(!this->isPermanent())
        bufferManager.deleteFile(this->sourceFileName);
    string newSourceFile = "../data/" + this->matrixName + ".csv";
    ofstream fout(newSourceFile, ios::out);

    //print headings
    // this->writeRow(this->columns, fout, this->size);

    Cursor cursor(this->matrixName, 0, this->size);
    vector<int> row;
    for (int rowCounter = 0; rowCounter < this->size; rowCounter++)
    {
        row = cursor.getNextMatrix();
        int flag = 0;
        this->writeRow(row, fout, PRINT_COUNT, flag);
    }
    fout.close();
}

// In-place Transpose Function
void Matrix::transpose() {
    logger.log("Matrix::transpose");

    for (int i = 0; i < this->size; i++) {
        int page_i = i / this->maxRowsPerBlock;        // Determine the page for row i
        int row_in_page_i = i % this->maxRowsPerBlock; // Row index within the page
        bufferManager.cleanBufferManager();
        // Load page containing row i
        Page page_i_obj = bufferManager.getPage(this->matrixName, page_i, this->size);
        vector<int> row_i = page_i_obj.getRow(row_in_page_i);

        for (int j = i + 1; j < this->size; j++) {
            int page_j = j / this->maxRowsPerBlock;        // Determine the page for row j
            int row_in_page_j = j % this->maxRowsPerBlock; // Row index within the page
            if (page_j == page_i) {
                vector<int> row_j = page_i_obj.getRow(row_in_page_j);

                // Swap elements (i, j) and (j, i)
                swap(row_i[j], row_j[i]);

                // Write modified rows back to their pages
                // page_i_obj.updateRow(row_i, row_in_page_i);
                // page_i_obj.updateRow(row_j, row_in_page_j);

                vector<vector<int>> updateRows = bufferManager.readPage(this->matrixName, page_i);
                updateRows[row_in_page_i] = row_i;
                updateRows[row_in_page_j] = row_j;
                // Persist changes to disk
                bufferManager.writePage(this->matrixName, page_i, updateRows, updateRows.size());
            }
            else {
                // Load page containing row j
                Page page_j_obj = bufferManager.getPage(matrixName, page_j, this->size);
                vector<int> row_j = page_j_obj.getRow(row_in_page_j);

                // Swap elements (i, j) and (j, i)
                swap(row_i[j], row_j[i]);

                // Write modified rows back to their pages
                // page_i_obj.updateRow(row_i, row_in_page_i);
                // page_j_obj.updateRow(row_j, row_in_page_j);

                // // Persist changes to disk
                // page_i_obj.writePage();
                // page_j_obj.writePage();

                vector<vector<int>> rows_in_page_i = bufferManager.readPage(this->matrixName, page_i);
                vector<vector<int>> rows_in_page_j = bufferManager.readPage(this->matrixName, page_j);

                rows_in_page_i[row_in_page_i] = row_i;
                rows_in_page_j[row_in_page_j] = row_j;

                bufferManager.writePage(this->matrixName, page_i, rows_in_page_i, rows_in_page_i.size());
                bufferManager.writePage(this->matrixName, page_j, rows_in_page_j, rows_in_page_j.size());
            }
        }
    }
}

void Matrix::rotate() {
    // Use the transpose function to rotate the matrix
    this->transpose();

    // Reverse the rows of the matrix
    for (int i = 0; i < this->size; i++) {
        int page_i = i / this->maxRowsPerBlock;        // Determine the page for row i
        int row_in_page_i = i % this->maxRowsPerBlock; // Row index within the page
        bufferManager.cleanBufferManager();
        // Load page containing row i
        Page page_i_obj = bufferManager.getPage(this->matrixName, page_i, this->size);
        vector<int> row_i = page_i_obj.getRow(row_in_page_i);

        reverse(row_i.begin(), row_i.end());

        // Write modified row back to the page
        // page_i_obj.updateRow(row_i, row_in_page_i);

        // Persist changes to disk
        // page_i_obj.writePage();

        vector< vector <int> > rows_in_page_i = bufferManager.readPage(this->matrixName, page_i);

        rows_in_page_i[row_in_page_i] = row_i;

        bufferManager.writePage(this->matrixName, page_i, rows_in_page_i, rows_in_page_i.size());
    }
}

// /**
//  * @brief Checks if the given column is present in this table.
//  *
//  * @param columnName 
//  * @return true 
//  * @return false 
//  */
// bool Table::isColumn(string columnName)
// {
//     logger.log("Table::isColumn");
//     for (auto col : this->columns)
//     {
//         if (col == columnName)
//         {
//             return true;
//         }
//     }
//     return false;
// }

/**
//  * @brief Renames the column indicated by fromColumnName to toColumnName. It is
//  * assumed that checks such as the existence of fromColumnName and the non prior
//  * existence of toColumnName are done.
//  *
//  * @param fromColumnName 
//  * @param toColumnName 
//  */
// void Table::renameColumn(string fromColumnName, string toColumnName)
// {
//     logger.log("Table::renameColumn");
//     for (int columnCounter = 0; columnCounter < this->columnCount; columnCounter++)
//     {
//         if (columns[columnCounter] == fromColumnName)
//         {
//             columns[columnCounter] = toColumnName;
//             break;
//         }
//     }
//     return;
// }

// /**
//  * @brief Function that returns a cursor that reads rows from this table
//  * 
//  * @return Cursor 
//  */
// Cursor Table::getCursor()
// {
//     logger.log("Table::getCursor");
//     Cursor cursor(this->tableName, 0);
//     return cursor;
// }
// /**
//  * @brief Function that returns the index of column indicated by columnName
//  * 
//  * @param columnName 
//  * @return int 
//  */
// int Table::getColumnIndex(string columnName)
// {
//     logger.log("Table::getColumnIndex");
//     for (int columnCounter = 0; columnCounter < this->columnCount; columnCounter++)
//     {
//         if (this->columns[columnCounter] == columnName)
//             return columnCounter;
//     }
// }
