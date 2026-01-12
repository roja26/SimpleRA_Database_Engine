#include "global.h"

/**
 * @brief File contains methods to process INSERT commands.
 * 
 * Syntax:
 *  0       1       2       3    4  5     6   7  8    9   10   11
 * INSERT INTO table_name ( col1 = val1, col2 = val2, col3 = val3 )
 */


 bool syntacticParseINSERT() {
    logger.log("syntacticParseINSERT");

    int n = tokenizedQuery.size();
    if (n < 6 || tokenizedQuery[1] != "INTO") {
        cout << "SYNTAX ERROR: Expected format 'INSERT INTO table_name (col1 = val1, col2 = val2, col3 = val3)'\n";
        return false;
    }
    parsedQuery.queryType = INSERT;
    parsedQuery.insertRelationName = tokenizedQuery[2];
    parsedQuery.insertColumnNames.clear();
    parsedQuery.insertColumnValues.clear();

    // Extract column names and values from the parentheses
    char firstParanthesis = tokenizedQuery[3][0];
    // last character of the last word in tokenizedQuery
    string lastToken = tokenizedQuery[n-1];
    char lastParanthesis = lastToken[0];

    if (firstParanthesis != '(' || lastParanthesis != ')') {
        cout << "SYNTAX ERROR: Expected format 'INSERT INTO table_name (col1 = val1, col2 = val2, col3 = val3)'\n";
        return false;
    }

    for (int i = 4; i < n - 1; i += 3) {
        string columnName = tokenizedQuery[i];
        string columnValue = tokenizedQuery[i + 2];
        // if (i == 3){
        //     if (columnName[0] == '('){
        //         columnName = columnName.substr(1);
        //     }
        // }

        if (columnValue[columnValue.size() - 1] == ','){
            columnValue = columnValue.substr(0, columnValue.size() - 1);
        }
        // if (columnValue[columnValue.size() - 1] == ')'){
        //     columnValue = columnValue.substr(0, columnValue.size() - 1);
        // }
        int iColumnValue = stoi(columnValue);
        // cout << columnName << "*" << iColumnValue << endl;
        parsedQuery.insertColumnNames.push_back(columnName);
        parsedQuery.insertColumnValues.push_back(iColumnValue);

    }   
    return true;
    
}





bool semanticParseINSERT() {
    logger.log("semanticParseINSERT");
    if (!tableCatalogue.isTable(parsedQuery.insertRelationName))
    {
        cout << "SEMANTIC ERROR: Relation doesn't exist" << endl;
        return false;
    }
    for (int i = 0; i < parsedQuery.insertColumnNames.size(); i++)
    {
        if (!tableCatalogue.isColumnFromTable(parsedQuery.insertColumnNames[i], parsedQuery.insertRelationName))
        {
            cout << "SEMANTIC ERROR: Column doesn't exist in relation" << endl;
            return false;
        }
    }
    return true;
}

void executeINSERT() {
    logger.log("executeINSERT");
    string tableName = parsedQuery.insertRelationName;
    vector<string> columnNames = parsedQuery.insertColumnNames;
    vector<int> columnValues = parsedQuery.insertColumnValues;
    

    Table* table = tableCatalogue.getTable(tableName);
    for (int i = 0; i < table->columns.size(); i++)
    {
        if (find(columnNames.begin(), columnNames.end(), table->columns[i]) == columnNames.end())
        {
            columnNames.push_back(table->columns[i]);
            columnValues.push_back(0);
        }
    }

    // for (int i = 0; i < columnNames.size(); i++)
    // {
    //     // cout << columnNames[i] << "*" << columnValues[i] << endl;
    // }

    // order columnNames and columnValues according to the order of columns in table i.e table->columns
    vector<int> columnValuesOrdered;
    for (int i = 0; i < table->columns.size(); i++)
    {
        auto it = find(columnNames.begin(), columnNames.end(), table->columns[i]);
        if (it != columnNames.end())
        {
            int index = distance(columnNames.begin(), it);
            columnValuesOrdered.push_back(columnValues[index]);
        }
        else
        {
            columnValuesOrdered.push_back(0);
        }
        // cout << columnValuesOrdered[i] << "&" << endl;
    }

    int pageCounter = 0;
    int pageNum = table->blockCount - 1;
    int columnCount = table->columnCount;
    uint rowCounter = 0;
    Page page = bufferManager.getPage(tableName, pageNum);
    pageCounter = page.rowCount ;
    rowCounter = page.rowCount ;
    table->rowCount++;
    if (page.rowCount == table->maxRowsPerBlock) {
        pageNum++;
        vector<vector<int>> rowsInPage;
        rowsInPage.push_back(columnValuesOrdered);
        bufferManager.writePage(table->tableName, pageNum, rowsInPage, 1);
        table->blockCount++;
        table->rowsPerBlockCount.emplace_back(1);
        // for (int i = 0; i < table->rowsPerBlockCount.size(); i++)
        // {
        //     cout << table->rowsPerBlockCount[i] << "he";
        // }
        // cout << endl;
        rowCounter = 0;
    }
    else {
        // page.updatePage(columnValuesOrdered);
        rowCounter++;
        vector<vector<int>> rowsInPage = page.rows;
        for (int i=0; i<columnValuesOrdered.size(); i++){
            rowsInPage[rowCounter-1][i] = columnValuesOrdered[i];
        }
        bufferManager.writePage(table->tableName, pageNum, rowsInPage, rowCounter);
        table->rowsPerBlockCount[table->blockCount - 1]++;
        // for (int i = 0; i < table->rowsPerBlockCount.size(); i++)
        // {
        //     cout << table->rowsPerBlockCount[i] << "he";
        // }
        // cout << endl;
        rowCounter -= 1;

    }
    for (int i = 0; i < columnCount; i++) {
        RecordPointer rp = {table->blockCount -1, rowCounter}; // Record pointer with block/page information
        table->secondaryIndexes[columnNames[i]]->insert(columnValuesOrdered[i], rp);
    }

    
    for (auto &[_, index] : table->secondaryIndexes) {
        index->saveToDisk();
    }
    
    return;
}

