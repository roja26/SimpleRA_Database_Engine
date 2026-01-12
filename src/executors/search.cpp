#include "global.h"
/**
 * @brief 
 *         0  1  2      3       4        5    6         7     8
 * SYNTAX: R <- SEARCH FROM table_name WHERE col_name bin_op value
 */

bool syntacticParseSEARCH(){
    logger.log("syntacticParseSEARCH");
    if (tokenizedQuery.size() != 9 || tokenizedQuery[3] != "FROM")
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }
    parsedQuery.queryType = SEARCH;
    parsedQuery.searchResultRelationName = tokenizedQuery[0];
    parsedQuery.searchRelationName = tokenizedQuery[4];
    parsedQuery.searchColumnName = tokenizedQuery[6];
    parsedQuery.searchColumnValue = stoi(tokenizedQuery[8]);
    parsedQuery.searchBinaryOperator = tokenizedQuery[7];
    if (parsedQuery.searchBinaryOperator == "")
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }
    return true;
}

bool semanticParseSEARCH(){
    logger.log("semanticParseSEARCH");
    if (tableCatalogue.isTable(parsedQuery.searchResultRelationName))
    {
        cout << "SEMANTIC ERROR: Resultant relation already exists" << endl;
        return false;
    }
    if (!tableCatalogue.isTable(parsedQuery.searchRelationName))
    {
        cout << "SEMANTIC ERROR: Relation doesn't exist" << endl;
        return false;
    }
    if (!tableCatalogue.isColumnFromTable(parsedQuery.searchColumnName, parsedQuery.searchRelationName))
    {
        cout << "SEMANTIC ERROR: Column doesn't exist in relation" << endl;
        return false;
    }
    return true;
}

void executeSEARCH() {
    logger.log("executeSEARCH");

    string tableName = parsedQuery.searchRelationName;
    int searchKey = parsedQuery.searchColumnValue;
    string resultRelationName = parsedQuery.searchResultRelationName;
    string columnName = parsedQuery.searchColumnName;
    string binOp = parsedQuery.searchBinaryOperator;

    Table* table = tableCatalogue.getTable(tableName);
    if (!table) {
        cout << "ERROR: Table '" << tableName << "' not found." << endl;
        return;
    }

    int colIndex = table->getColumnIndex(columnName);
    if (colIndex == -1) {
        cout << "ERROR: Column '" << columnName << "' not found in table." << endl;
        return;
    }

    // Check if secondary index exists
    if (table->secondaryIndexes.count(columnName) == 0) {
        cout << "ERROR: No secondary index found on column '" << columnName << "'." << endl;
        return;
    }

    SecondaryIndex* index = table->secondaryIndexes[columnName];

    // Convert BinaryOperator to string
    // string binOp;
    // switch (binOp) {
    //     case LESS_THAN: opStr = "<"; break;
    //     case LEQ: opStr = "<="; break;
    //     case GREATER_THAN: opStr = ">"; break;
    //     case GEQ: opStr = ">="; break;
    //     case EQUAL: opStr = "=="; break;
    //     case NOT_EQUAL: opStr = "!="; break;
    //     default:
    //         cout << "ERROR: Unsupported binary operator." << endl;
    //         return;
    // }

    // Perform search using secondary index
    vector<RecordPointer> matches = index->search(binOp, searchKey);

    if (matches.empty()) {
        cout << "Empty Table*" << endl;
        return;
    }

    cout << "Found " << matches.size() << " matching records." << endl;
    // print matches
    for (const auto& rp : matches) {
        // cout << "Page: " << rp.pageIndex << ", Row: " << rp.rowIndex << endl;
    }
    // Create result table
    Table* resultTable = new Table(resultRelationName, table->columns);

    for (const auto& rp : matches) {

        Page dataPage = bufferManager.getPage(tableName, rp.pageIndex);
        if (rp.rowIndex < dataPage.rowCount) {
            vector<int> dataRow = dataPage.getRow(rp.rowIndex);
            resultTable->writeRow<int>(dataRow);
        }
        else {
        }
    }

    if (resultTable->blockify()) {
        tableCatalogue.insertTable(resultTable);
    } else {
        cout << "Empty Table" << endl;
        // resultTable->unload();
        // delete resultTable;
    }
}
