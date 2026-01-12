#include "global.h"

/**
 * @brief File contains methods to process INSERT commands.
 * 
 * Syntax:
 *  0       1       2     3     4        5      6
 * DELETE FROM table_name WHERE col_name bin_op value
 */


bool syntacticParseDELETE() {
    logger.log("syntacticParseDELETE");
    if (tokenizedQuery.size() != 7 || tokenizedQuery[1] != "FROM") {
        cout << "SYNTAX ERROR: Expected format 'DELETE FROM table_name WHERE col_name bin_op value'\n";
        return false;
    }
    parsedQuery.queryType = DELETE;
    parsedQuery.deleteRelationName = tokenizedQuery[2];
    parsedQuery.deleteColumnName = tokenizedQuery[4];
    parsedQuery.deleteColumnValue = stoi(tokenizedQuery[6]);
    parsedQuery.deleteBinaryOperator = tokenizedQuery[5];
    if (parsedQuery.deleteBinaryOperator == "")
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }
    return true;
}

bool semanticParseDELETE() {
    logger.log("semanticParseDELETE");
    if (!tableCatalogue.isTable(parsedQuery.deleteRelationName)) {
        cout << "SEMANTIC ERROR: Relation doesn't exist" << endl;
        return false;
    }
    if (!tableCatalogue.isColumnFromTable(parsedQuery.deleteColumnName, parsedQuery.deleteRelationName)) {
        cout << "SEMANTIC ERROR: Column doesn't exist in relation" << endl;
        return false;
    }
    return true;
}

void executeDELETE() {
    logger.log("executeDELETE");
    string tableName = parsedQuery.deleteRelationName;
    int searchKey = parsedQuery.deleteColumnValue;
    string columnName = parsedQuery.deleteColumnName;
    string binOp = parsedQuery.deleteBinaryOperator;
    Table* table = tableCatalogue.getTable(tableName);
    if (!table) {
        cout << "ERROR: Table '" << tableName << "' not found." << endl;
        return;
    }
    // Check if column exists
    if (table->getColumnIndex(columnName) == -1) {
        cout << "ERROR: Column '" << columnName << "' not found in table." << endl;
        return;
    }
    // Check if secondary index exists
    if (table->secondaryIndexes.count(columnName) == 0) {
        cout << "ERROR: No secondary index found on column '" << columnName << "'." << endl;
        return;
    }
    SecondaryIndex* index = table->secondaryIndexes[columnName];
    // Perform search using secondary index
    vector<RecordPointer> results = index->search(binOp, searchKey);
    if (results.empty()) {
        cout << "No matching records found." << endl;
        return;
    }
    map<int, vector<int>> books;

    // Delete records from the table
    for (const auto& recordPointer : results) {
        vector<int> altered = books[recordPointer.pageIndex];
        int correction = 0;
        for (int i = 0; i < altered.size(); i++) {
            if (altered[i] < recordPointer.rowIndex) {
                correction++;
            }
        }
        int blockIndex = recordPointer.pageIndex;
        int rowIndex = recordPointer.rowIndex;
        rowIndex -= correction;
        books[recordPointer.pageIndex].push_back(recordPointer.rowIndex);
        Page page = bufferManager.getPage(tableName, blockIndex);
        vector<vector<int>> rowsInPage = page.rows;
        vector<int> rowMatch = rowsInPage[rowIndex]; 
        if (rowIndex < rowsInPage.size()) {
            rowsInPage.erase(rowsInPage.begin() + rowIndex);
            rowsInPage.push_back(vector<int>(table->columnCount, -1));
            // page.rowCount--;

            bufferManager.writePage(tableName, blockIndex, rowsInPage, page.rowCount);
            // page.rowCount--;
            table->rowCount--;
            table->rowsPerBlockCount[blockIndex]--;
        }
        // Update secondary index
        // for(int i=0; i < table->columnCount; i++){
        //     cout << rowMatch[i] << " ";
        // }
        for(int i=0; i < table->columnCount; i++){
            SecondaryIndex* indexNew = table->secondaryIndexes[table->columns[i]];
            RecordPointer recordPointerNew = {(uint)blockIndex, (uint)rowIndex};
            indexNew->remove(rowMatch[i], recordPointerNew);
            uint newRowCount = table->rowsPerBlockCount[blockIndex];
            Page updatedPage = bufferManager.getPage(tableName, blockIndex);
            for (uint j = rowIndex; j < newRowCount; j++) {
                RecordPointer oldPointer = { (uint)blockIndex, j + 1 };
                RecordPointer newPointer = { (uint)blockIndex, j };
                int newValue = updatedPage.rows[j][i];
                indexNew->remove(newValue, oldPointer);
                indexNew->insert(newValue, newPointer);
                indexNew->saveToDisk();
            }
            
        }
        // block.pointers.erase(remove(block.pointers.begin(), block.pointers.end(), recordPointer), block.pointers.end());
    }

    return ;
}
