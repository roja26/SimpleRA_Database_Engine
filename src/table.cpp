#include "global.h"

SecondaryIndex::SecondaryIndex(string tableName, string columnName, int columnIndex, int nextPointerBlockIndex)
    : tableName(tableName), columnName(columnName), columnIndex(columnIndex), nextPointerBlockIndex(0) {
    // this->maxPointersPerBlock = 3;
    // this->maxEntriesPerPage = 3;
    this->maxPointersPerBlock = (BLOCK_SIZE * 1000) / (sizeof(RecordPointer));
    this->maxEntriesPerPage = (BLOCK_SIZE * 1000) / (sizeof(IndexEntry));
    this->indexFilePrefix = "index_" + tableName + "_" + columnName;
}

int SecondaryIndex::allocateNewPointerBlock() {
    // static int nextBlockIndex = 0;
    // return nextBlockIndex++;
    return nextPointerBlockIndex++;
}

void SecondaryIndex::insert(int key, RecordPointer recordPointer) {
    int blockIndex;
    if (!indexMap.count(key)) {
        blockIndex = allocateNewPointerBlock();
        indexMap[key] = blockIndex;
        indexEntries.push_back({key, blockIndex});
        writePointerBlockPage(blockIndex, IndexPointerBlock());
    } else {
        blockIndex = indexMap[key];
    }

    while (true) {
        IndexPointerBlock block = readPointerBlockPage(blockIndex);
        if (block.pointers.size() < maxPointersPerBlock) {
            block.pointers.push_back(recordPointer);
            writePointerBlockPage(blockIndex, block);
            return;
        }
        if (block.nextBlockIndex == -1) {
            int newBlockIndex = allocateNewPointerBlock();
            block.nextBlockIndex = newBlockIndex;
            writePointerBlockPage(blockIndex, block); // save updated current block
            writePointerBlockPage(newBlockIndex, IndexPointerBlock()); // initialize new block
        }
        blockIndex = block.nextBlockIndex;
    }
}

vector<RecordPointer> SecondaryIndex::search(string binOp, int key) {
    vector<RecordPointer> results;
    int pageNum = 0;

    while (true) {
        vector<vector<int>> pageData;
        if (!bufferManager.readPage(indexFilePrefix + "_idx", pageNum, pageData)) break;

        for (auto &entry : pageData) {
            int k = entry[0], blockIndex = entry[1];
            bool match = false;
            if (binOp == "==" && k == key) match = true;
            else if (binOp == "!=" && k != key) match = true;
            else if (binOp == "<" && k < key) match = true;
            else if (binOp == "<=" && k <= key) match = true;
            else if (binOp == ">" && k > key) match = true;
            else if (binOp == ">=" && k >= key) match = true;

            if (!match) continue;

            while (blockIndex != -1) {
                IndexPointerBlock block = readPointerBlockPage(blockIndex);
                results.insert(results.end(), block.pointers.begin(), block.pointers.end());
                blockIndex = block.nextBlockIndex;
            }
        }
        pageNum++;
    }
    return results;
}

void SecondaryIndex::update(int oldKey, int newKey, RecordPointer recordPointer) {
    remove(oldKey, recordPointer);
    insert(newKey, recordPointer);
    saveToDisk();
}

void SecondaryIndex::remove(int key, RecordPointer recordPointer) {
    int pageNum = 0;
    while (true) {
        vector<vector<int>> pageData;
        if (!bufferManager.readPage(indexFilePrefix + "_idx", pageNum, pageData)) break;
        for (auto &entry : pageData) {
            if (entry[0] != key) continue;
            int blockIndex = entry[1];
            while (blockIndex != -1) {
                IndexPointerBlock block = readPointerBlockPage(blockIndex);
                auto it = remove_if(block.pointers.begin(), block.pointers.end(), [&](RecordPointer rp) {
                    return rp.pageIndex == recordPointer.pageIndex && rp.rowIndex == recordPointer.rowIndex;
                });
                block.pointers.erase(it, block.pointers.end());
                writePointerBlockPage(blockIndex, block);
                blockIndex = block.nextBlockIndex;
            }
        }
        pageNum++;
    }
    // Remove the key from indexMap
    indexMap.erase(key);
    // Remove the entry from indexEntries
    indexEntries.erase(remove_if(indexEntries.begin(), indexEntries.end(), [&](const IndexEntry &entry) {
        return entry.key == key;
    }), indexEntries.end());
    // Save the updated index to disk
    saveToDisk();
    // bufferManager.deleteFile(indexFilePrefix + "_idx", pageNum);
    // bufferManager.deleteFile(indexFilePrefix + "_ptr", blockIndex);
    // bufferManager.deleteFile(indexFilePrefix + "_ptr", blockIndex);
}

void SecondaryIndex::saveToDisk() {
    sort(indexEntries.begin(), indexEntries.end(), [](const IndexEntry &a, const IndexEntry &b) {
        return a.key < b.key;
    });

    int totalPages = (indexEntries.size() + maxEntriesPerPage - 1) / maxEntriesPerPage;
    for (int i = 0; i < totalPages; i++) {
        int start = i * maxEntriesPerPage;
        int end = min((int)indexEntries.size(), start + maxEntriesPerPage);
        vector<vector<int>> pageData;
        for (int j = start; j < end; j++) {
            pageData.push_back({indexEntries[j].key, indexEntries[j].pointerBlockIndex});
        }
        bufferManager.writePage(indexFilePrefix + "_idx", i, pageData, pageData.size());
    }
}

void SecondaryIndex::writePointerBlockPage(int blockIndex, const IndexPointerBlock &block) {
    vector<vector<int>> pageData;
    for (const auto &rp : block.pointers)
        pageData.push_back({(int)rp.pageIndex, (int)rp.rowIndex});
    pageData.push_back({block.nextBlockIndex, -1});
    bufferManager.writePage(indexFilePrefix + "_ptr", blockIndex, pageData, pageData.size());
}

IndexPointerBlock SecondaryIndex::readPointerBlockPage(int blockIndex) {
    IndexPointerBlock block;
    vector<vector<int>> pageData;
    if (!bufferManager.readPage(indexFilePrefix + "_ptr", blockIndex, pageData))
        return block;
    for (int i = 0; i < pageData.size(); i++) {
        if (i == pageData.size() - 1 && pageData[i][1] == -1) {
            block.nextBlockIndex = pageData[i][0];
        } else {
            block.pointers.push_back({(uint)pageData[i][0], (uint)pageData[i][1]});
        }
    }
    return block;
}


/**
 * @brief Construct a new Table:: Table object
 *
 */
Table::Table()
{
    logger.log("Table::Table");
}

/**
 * @brief Construct a new Table:: Table object used in the case where the data
 * file is available and LOAD command has been called. This command should be
 * followed by calling the load function;
 *
 * @param tableName 
 */
Table::Table(string tableName)
{
    logger.log("Table::Table");
    this->sourceFileName = "../data/" + tableName + ".csv";
    this->tableName = tableName;
}

/**
 * @brief Construct a new Table:: Table object used when an assignment command
 * is encountered. To create the table object both the table name and the
 * columns the table holds should be specified.
 *
 * @param tableName 
 * @param columns 
 */
Table::Table(string tableName, vector<string> columns)
{
    logger.log("Table::Table");
    this->sourceFileName = "../data/temp/" + tableName + ".csv";
    this->tableName = tableName;
    this->columns = columns;
    this->columnCount = columns.size();
    this->maxRowsPerBlock = (uint)((BLOCK_SIZE * 1000) / (sizeof(int) * columnCount)); // 1000
    this->writeRow<string>(columns);
}

/**
 * @brief The load function is used when the LOAD command is encountered. It
 * reads data from the source file, splits it into blocks and updates table
 * statistics.
 *
 * @return true if the table has been successfully loaded 
 * @return false if an error occurred 
 */
bool Table::load()
{
    logger.log("Table::load");
    fstream fin(this->sourceFileName, ios::in);
    string line;
    if (getline(fin, line))
    {
        fin.close();
        if (this->extractColumnNames(line))
            if (this->blockifyIndex())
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
bool Table::extractColumnNames(string firstLine)
{
    logger.log("Table::extractColumnNames");
    unordered_set<string> columnNames;
    string word;
    stringstream s(firstLine);
    while (getline(s, word, ','))
    {
        word.erase(std::remove_if(word.begin(), word.end(), ::isspace), word.end());
        if (columnNames.count(word))
            return false;
        columnNames.insert(word);
        this->columns.emplace_back(word);
    }
    this->columnCount = this->columns.size();
    this->maxRowsPerBlock = (uint)((BLOCK_SIZE * 1000) / (sizeof(int) * this->columnCount)); // 1000
    return true;
}

bool Table::blockify() {
    logger.log("Table::blockify");

    ifstream fin(this->sourceFileName, ios::in);
    string line, word;
    vector<int> row(this->columnCount, 0);
    vector<vector<int>> rowsInPage(this->maxRowsPerBlock, row);
    int pageCounter = 0;
    unordered_set<int> dummy;
    dummy.clear();
    this->distinctValuesInColumns.assign(this->columnCount, dummy);
    this->distinctValuesPerColumnCount.assign(this->columnCount, 0);

    // Skip the header row (if any)
    getline(fin, line);

    // Process each line (row) from the CSV file
    while (getline(fin, line)) {
        stringstream s(line);

        // Read each column's value into the row
        for (int columnCounter = 0; columnCounter < this->columnCount; columnCounter++) {
            if (!getline(s, word, ',')) return false; // Error if not enough columns
            row[columnCounter] = stoi(word);
            rowsInPage[pageCounter][columnCounter] = row[columnCounter];
        }

        // Update statistics for the row
        this->updateStatistics(row);

        pageCounter++;

        // If the page is full, write it to disk
        if (pageCounter == this->maxRowsPerBlock) {
            bufferManager.writePage(this->tableName, this->blockCount, rowsInPage, pageCounter);
            this->blockCount++;
            this->rowsPerBlockCount.emplace_back(pageCounter);
            pageCounter = 0;
        }
    }

    // Write any remaining rows in the last page (if any)
    if (pageCounter > 0) {
        bufferManager.writePage(this->tableName, this->blockCount, rowsInPage, pageCounter);
        this->blockCount++;
        this->rowsPerBlockCount.emplace_back(pageCounter);
    }

    // If no rows were processed, return false
    if (this->rowCount == 0) return false;

    // Clear the distinct values for the columns after processing
    this->distinctValuesInColumns.clear();
    return true;
}

bool Table::blockifyIndex() {
    logger.log("Table::blockifyIndex");

    ifstream fin(this->sourceFileName, ios::in);
    string line, word;
    vector<int> row(this->columnCount, 0);
    vector<vector<int>> rowsInPage(this->maxRowsPerBlock, row);
    uint pageCounter = 0;
    unordered_set<int> dummy;
    dummy.clear();
    this->distinctValuesInColumns.assign(this->columnCount, dummy);
    this->distinctValuesPerColumnCount.assign(this->columnCount, 0);

    // Initialize secondary indexes for each column
    for (int i = 0; i < columnCount; i++) {
        string col = columns[i];
        this->secondaryIndexes[col] = new SecondaryIndex(this->tableName, col, i, 0);
    }

    // Skip the header row (if any)
    getline(fin, line);

    // Process each line (row) from the CSV file
    while (getline(fin, line)) {
        stringstream s(line);

        // Read each column's value into the row
        for (int columnCounter = 0; columnCounter < this->columnCount; columnCounter++) {
            if (!getline(s, word, ',')) return false; // Error if not enough columns
            row[columnCounter] = stoi(word);
            rowsInPage[pageCounter][columnCounter] = row[columnCounter];
        }

        // Insert the row into the secondary index for each column
        for (int i = 0; i < columnCount; i++) {
            RecordPointer rp = {this->blockCount, pageCounter}; // Record pointer with block/page information
            this->secondaryIndexes[columns[i]]->insert(row[i], rp);
        }

        // Update statistics for the row
        this->updateStatistics(row);

        pageCounter++;

        // If the page is full, write it to disk
        if (pageCounter == this->maxRowsPerBlock) {
            bufferManager.writePage(this->tableName, this->blockCount, rowsInPage, pageCounter);
            this->blockCount++;
            this->rowsPerBlockCount.emplace_back(pageCounter);
            pageCounter = 0;
        }
    }

    // Write any remaining rows in the last page (if any)
    if (pageCounter > 0) {
        bufferManager.writePage(this->tableName, this->blockCount, rowsInPage, pageCounter);
        this->blockCount++;
        this->rowsPerBlockCount.emplace_back(pageCounter);
    }

    // Save each secondary index to disk
    for (auto &[_, index] : this->secondaryIndexes) {
        index->saveToDisk();
    }

    // If no rows were processed, return false
    if (this->rowCount == 0) return false;

    // Clear the distinct values for the columns after processing
    this->distinctValuesInColumns.clear();
    return true;
}


/**
 * @brief Given a row of values, this function will update the statistics it
 * stores i.e. it updates the number of rows that are present in the column and
 * the number of distinct values present in each column. These statistics are to
 * be used during optimisation.
 *
 * @param row 
 */
void Table::updateStatistics(vector<int> row)
{
    this->rowCount++;
    for (int columnCounter = 0; columnCounter < this->columnCount; columnCounter++)
    {
        if (!this->distinctValuesInColumns[columnCounter].count(row[columnCounter]))
        {
            this->distinctValuesInColumns[columnCounter].insert(row[columnCounter]);
            this->distinctValuesPerColumnCount[columnCounter]++;
        }
    }
}

/**
 * @brief Checks if the given column is present in this table.
 *
 * @param columnName 
 * @return true 
 * @return false 
 */
bool Table::isColumn(string columnName)
{
    logger.log("Table::isColumn");
    for (auto col : this->columns)
    {
        if (col == columnName)
        {
            return true;
        }
    }
    return false;
}

/**
 * @brief Renames the column indicated by fromColumnName to toColumnName. It is
 * assumed that checks such as the existence of fromColumnName and the non prior
 * existence of toColumnName are done.
 *
 * @param fromColumnName 
 * @param toColumnName 
 */
void Table::renameColumn(string fromColumnName, string toColumnName)
{
    logger.log("Table::renameColumn");
    for (int columnCounter = 0; columnCounter < this->columnCount; columnCounter++)
    {
        if (columns[columnCounter] == fromColumnName)
        {
            columns[columnCounter] = toColumnName;
            break;
        }
    }
    return;
}

/**
 * @brief Function prints the first few rows of the table. If the table contains
 * more rows than PRINT_COUNT, exactly PRINT_COUNT rows are printed, else all
 * the rows are printed.
 *
 */
void Table::print()
{
    logger.log("Table::print");
    uint count = min((long long)PRINT_COUNT, this->rowCount);

    

    //print headings
    this->writeRow(this->columns, cout);

    Cursor cursor(this->tableName, 0);

    // cout << "*" << cursor.page.rowCount << endl;

    vector<int> row;
    for (int rowCounter = 0; rowCounter < count; rowCounter++)
    {
        row = cursor.getNext();
        // cout << row.size() << endl;
        // cout << row[0] << " " << row[1] << endl;
        if (row.empty())
        {
            rowCounter--;
            continue;
        }
        this->writeRow(row, cout);
    }
    printRowCount(this->rowCount);
}



/**
 * @brief This function returns one row of the table using the cursor object. It
 * returns an empty row is all rows have been read.
 *
 * @param cursor 
 * @return vector<int> 
 */
void Table::getNextPage(Cursor *cursor)
{
    logger.log("Table::getNext");
        // cout << cursor->pageIndex << "*" << this->blockCount -1 << endl;
        if (cursor->pageIndex < this->blockCount - 1)
        {
            cursor->nextPage(cursor->pageIndex+1);
        }
        else {
            cout << "hehe" << endl;
        }
}



/**
 * @brief called when EXPORT command is invoked to move source file to "data"
 * folder.
 *
 */
void Table::makePermanent()
{
    logger.log("Table::makePermanent");
    if(!this->isPermanent())
        bufferManager.deleteFile(this->sourceFileName);
    string newSourceFile = "../data/" + this->tableName + ".csv";
    ofstream fout(newSourceFile, ios::out);

    //print headings
    this->writeRow(this->columns, fout);

    Cursor cursor(this->tableName, 0);
    vector<int> row;
    for (int rowCounter = 0; rowCounter < this->rowCount; rowCounter++)
    {
        row = cursor.getNext();
        this->writeRow(row, fout);
    }
    fout.close();
}

/**
 * @brief Function to check if table is already exported
 *
 * @return true if exported
 * @return false otherwise
 */
bool Table::isPermanent()
{
    logger.log("Table::isPermanent");
    if (this->sourceFileName == "../data/" + this->tableName + ".csv")
    return true;
    return false;
}

/**
 * @brief The unload function removes the table from the database by deleting
 * all temporary files created as part of this table
 *
 */
void Table::unload(){
    logger.log("Table::~unload");
    for (int pageCounter = 0; pageCounter < this->blockCount; pageCounter++){
        bufferManager.deleteFile(this->tableName, pageCounter);
    }
    if (!isPermanent())
        bufferManager.deleteFile(this->sourceFileName);
}

/**
 * @brief Function that returns a cursor that reads rows from this table
 * 
 * @return Cursor 
 */
Cursor Table::getCursor()
{
    logger.log("Table::getCursor");
    Cursor cursor(this->tableName, 0);
    return cursor;
}
/**
 * @brief Function that returns the index of column indicated by columnName
 * 
 * @param columnName 
 * @return int 
 */
int Table::getColumnIndex(string columnName)
{
    logger.log("Table::getColumnIndex");
    for (int columnCounter = 0; columnCounter < this->columnCount; columnCounter++)
    {
        if (this->columns[columnCounter] == columnName)
            return columnCounter;
    }
}
