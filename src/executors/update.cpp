#include "global.h"

/**
 * @brief File contains methods to process INSERT commands.
 * 
 * Syntax:
 *  0       1        2      3       4      5      6   7       8  9
 * UPDATE table_name WHERE col_name bin_op value SET col_name = value
 */

bool syntacticParseUPDATE() {
    logger.log("syntacticParseUPDATE");
    if (tokenizedQuery.size() != 10 || tokenizedQuery[2] != "WHERE" || tokenizedQuery[6] != "SET") {
        cout << "SYNTAX ERROR: Expected format 'UPDATE table_name WHERE col_name bin_op value SET col_name = value'\n";
        return false;
    }
    parsedQuery.queryType = UPDATE;
    parsedQuery.updateRelationName = tokenizedQuery[1];
    parsedQuery.updateColumnName = tokenizedQuery[3];
    parsedQuery.updateColumnValue = stoi(tokenizedQuery[5]);
    parsedQuery.updateBinaryOperator = tokenizedQuery[4];
    parsedQuery.updateSetColumnName = tokenizedQuery[7];
    parsedQuery.updateSetColumnValue = stoi(tokenizedQuery[9]);
    if (parsedQuery.updateBinaryOperator == "")
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }
    return true;
}

bool semanticParseUPDATE() {
    logger.log("semanticParseUPDATE");
    if (!tableCatalogue.isTable(parsedQuery.updateRelationName)) {
        cout << "SEMANTIC ERROR: Relation doesn't exist" << endl;
        return false;
    }
    if (!tableCatalogue.isColumnFromTable(parsedQuery.updateColumnName, parsedQuery.updateRelationName)) {
        cout << "SEMANTIC ERROR: Column doesn't exist in relation" << endl;
        return false;
    }
    if (!tableCatalogue.isColumnFromTable(parsedQuery.updateSetColumnName, parsedQuery.updateRelationName)) {
        cout << "SEMANTIC ERROR: Column doesn't exist in relation" << endl;
        return false;
    }
    return true;
}

void executeUPDATE() {
    logger.log("executeUPDATE");
    string tableName = parsedQuery.updateRelationName;
    int searchKey = parsedQuery.updateColumnValue;
    string columnName = parsedQuery.updateColumnName;
    string binOp = parsedQuery.updateBinaryOperator;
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
    if (table->secondaryIndexes.find(columnName) == table->secondaryIndexes.end()) {
        cout << "ERROR: No secondary index found on column '" << columnName << "'." << endl;
        return;
    }
    // Perform search using secondary index
    SecondaryIndex* index = table->secondaryIndexes[columnName];
    vector<RecordPointer> results = index->search(binOp, searchKey);
    if (results.empty()) {
        cout << "No matching records found." << endl;
        return;
    }
    cout << "UPDATE: " << results.size() << " records found." << endl;
    // map<int, vector<int>> books; //
    // Update records in the table
    for (const auto& recordPointer : results) {
        int blockIndex = recordPointer.pageIndex;
        int rowIndex = recordPointer.rowIndex;
        // rowIndex -= correction;
        // books[recordPointer.pageIndex].push_back(recordPointer.rowIndex);
        Page page = bufferManager.getPage(tableName, blockIndex);
        vector<vector<int>> rowsInPage = page.rows;
        vector<int> row = rowsInPage[rowIndex];
        int columnIndex = table->getColumnIndex(parsedQuery.updateSetColumnName);
        if (columnIndex == -1) {
            cout << "ERROR: Column '" << parsedQuery.updateSetColumnName << "' not found in table." << endl;
            return;
        }
        int og = row[columnIndex];
        // Update the secondary index
        if (table->secondaryIndexes.find(parsedQuery.updateSetColumnName) != table->secondaryIndexes.end()) {
            SecondaryIndex* index = table->secondaryIndexes[parsedQuery.updateSetColumnName];
            index->update(og, parsedQuery.updateSetColumnValue, recordPointer);
        }
        row[columnIndex] = parsedQuery.updateSetColumnValue;
        rowsInPage[rowIndex] = row;
        bufferManager.writePage(tableName, blockIndex, rowsInPage, page.rowCount);

    }
}
