#include"global.h"
/**
 * @brief File contains method to process SORT commands.
 * 
 * syntax:
 * SORT 〈table-name〉 BY 〈col1〉, 〈col2〉, 〈col3〉 IN 〈ASC|DESC〉, 〈ASC|DESC〉, 〈ASC|DESC〉
 * 
 * sorting_order = ASC | DESC 
 */
bool syntacticParseSORT() {
    logger.log("syntacticParseSORT");
    int n = tokenizedQuery.size();

    if(n < 6 || tokenizedQuery[2] != "BY") {
        cout << "SYNTAX ERROR: Expected 'BY' after relation name.\n";
        return false;
    }

    parsedQuery.queryType = INPLACE_SORT;
    parsedQuery.sortRelationName = tokenizedQuery[1];
    
    int i=3;
    parsedQuery.sortColumnNames.clear();
    parsedQuery.sortColumnIndices.clear();
    parsedQuery.sortingStrategies.clear();

    while(i < n && tokenizedQuery[i] != "IN") {
        parsedQuery.sortColumnNames.push_back(tokenizedQuery[i]);
        i++;
    }

    if(i == n || tokenizedQuery[i] != "IN") {
        cout << "SYNTAX ERROR: Expected 'IN' before sorting order.\n";
        return false;
    }

    i++;

    while(i < n) {
        if(tokenizedQuery[i] == "ASC") {
            parsedQuery.sortingStrategies.push_back(ASC);
        } else if(tokenizedQuery[i] == "DESC") {
            parsedQuery.sortingStrategies.push_back(DESC);
        } else {
            cout << "SYNTAX ERROR: Expected 'ASC' or 'DESC'. Found: " << tokenizedQuery[i] << "\n";
            return false;
        }
        i++;
    }

    if(parsedQuery.sortColumnNames.size() != parsedQuery.sortingStrategies.size()) {
        cout << "SYNTAX ERROR: Mismatch between column names and sorting orders.\n";
        return false;
    }
    
    return true;
}

bool semanticParseSORT() {
    logger.log("semanticParseSORT");

    if(!tableCatalogue.isTable(parsedQuery.sortRelationName)) {
        cout << "SEMANTIC ERROR: Relation doesn't exist\n";
        return false;
    }

    for(int i=0; i<parsedQuery.sortColumnNames.size(); i++) {
        if(!tableCatalogue.isColumnFromTable(parsedQuery.sortColumnNames[i], parsedQuery.sortRelationName)) {
            cout << "SEMANTIC ERROR: Column doesn't exist in relation\n ";
            return false;
        }
    }

    return true;
}

bool rowComp(const vector<int> &row1, const vector<int> &row2) {
    for (int i = 0; i < parsedQuery.sortColumnNames.size(); i++) {
        int colIdx = parsedQuery.sortColumnIndices[i];
        SortingStrategy order = parsedQuery.sortingStrategies[i];

        if (row1[colIdx] != row2[colIdx]) {
            return (order == ASC) ? (row1[colIdx] < row2[colIdx]) : (row1[colIdx] > row2[colIdx]);
        }
    }
    return false;
}

void createTempTable(string tempTableName, Table* table) {
    Table* tempTable = new Table();
    tempTable->tableName = tempTableName;
    tempTable->columns = table->columns;
    tempTable->distinctValuesPerColumnCount = table->distinctValuesPerColumnCount;
    tempTable->columnCount = table->columnCount;
    tempTable->rowCount = table->rowCount;
    tempTable->blockCount = table->blockCount;
    tempTable->maxRowsPerBlock = table->maxRowsPerBlock;
    tempTable->rowsPerBlockCount = table->rowsPerBlockCount;
    tempTable->indexed = table->indexed;
    tempTable->indexedColumn = table->indexedColumn;
    tempTable->indexingStrategy = table->indexingStrategy;
    tableCatalogue.insertTable(tempTable);
}

void copySortedTable(string sortedTableName, string tableName, bool isNewTable) {
    logger.log("copySortedTable");
    Table* sortedTable = tableCatalogue.getTable(sortedTableName);
    if(isNewTable) {
        createTempTable(tableName, sortedTable);
    }

    for(int pageIdx=0; pageIdx<sortedTable->blockCount; pageIdx++) {
        vector<vector<int> > rows;
        Cursor cursor(sortedTableName, pageIdx);

        for(int rowIdx=0; rowIdx<sortedTable->rowsPerBlockCount[pageIdx]; rowIdx++) {
            rows.push_back(cursor.getNext());
        }

        bufferManager.writePage(tableName, pageIdx, rows, rows.size());
    }

    tableCatalogue.deleteTable(sortedTableName);
}

void sortTable(bool isNewTable, string newTableName) {
    logger.log("sortTable");
    Table *table = tableCatalogue.getTable(parsedQuery.sortRelationName);
    
    for (int i = 0; i < parsedQuery.sortColumnNames.size(); i++) {
        int colIdx = table->getColumnIndex(parsedQuery.sortColumnNames[i]);
        parsedQuery.sortColumnIndices.push_back(colIdx);
    }
    
    string tempTableName = table->tableName + "_temp0";
    createTempTable(tempTableName, table);
    
    int numPages = table->blockCount;
    int bufferLimit = 10;
    vector<vector<int>> buffer;
    
    for (int i = 0; i < numPages; i += bufferLimit) {
        int loadCount = min(bufferLimit, numPages - i);
        buffer.clear();
        
        for (int j = 0; j < loadCount; j++) {
            Cursor cursor(table->tableName, i + j);
            for (int rowIdx = 0; rowIdx < table->rowsPerBlockCount[i + j]; rowIdx++) {
                buffer.push_back(cursor.getNext());
            }
        }
        
        sort(buffer.begin(), buffer.end(), rowComp);
        
        for (int j = 0; j < loadCount; j++) {
            vector<vector<int>> rows(buffer.begin() + j * table->maxRowsPerBlock, buffer.begin() + min((j + 1) * table->maxRowsPerBlock, (uint)buffer.size()));
            bufferManager.writePage(tempTableName, i + j, rows, rows.size());
        }
    }
    
    int runSize = bufferLimit;
    int iteration = 0;
    while (runSize < numPages) {
        iteration++;
        string prevTempTable = table->tableName + "_temp" + to_string(iteration - 1);
        string newTempTable = table->tableName + "_temp" + to_string(iteration);
        createTempTable(newTempTable, table);
        
        for (int i = 0; i < numPages; i += runSize * bufferLimit) {
            vector<Cursor> cursors;
            vector<vector<int>> heap;
            vector<int> pageIndices;
            auto pqComp = [](const pair<vector<int>, int> &a, const pair<vector<int>, int> &b) {
                return rowComp(a.first, b.first);
            };
            
            priority_queue<pair<vector<int>, int>, vector<pair<vector<int>, int>>, decltype(pqComp)> pq(pqComp);
            
            for (int j = 0; j < bufferLimit && (i + j * runSize) < numPages; j++) {
                int startPage = i + j * runSize;
                cursors.push_back(Cursor(prevTempTable, startPage));
                pageIndices.push_back(startPage);
                vector<int > temp = cursors[j].page.getRow(cursors[j].pagePointer);

                if (!temp.empty()) {
                    pq.push({cursors[j].getNext(), j});
                }
            }
            
            vector<vector<int>> sortedRows;
            while (!pq.empty()) {
                auto [row, idx] = pq.top(); pq.pop();
                sortedRows.push_back(row);
                vector<int > temp = cursors[idx].page.getRow(cursors[idx].pagePointer);
                if (!temp.empty()) {
                    pq.push({cursors[idx].getNext(), idx});
                }
                
                if (sortedRows.size() == table->maxRowsPerBlock) {
                    bufferManager.writePage(newTempTable, i, sortedRows, sortedRows.size());
                    sortedRows.clear();
                }
            }
            
            if (!sortedRows.empty()) {
                bufferManager.writePage(newTempTable, i, sortedRows, sortedRows.size());
            }
        }
        
        tableCatalogue.deleteTable(prevTempTable);
        runSize *= bufferLimit;
    }
    
    copySortedTable(tempTableName, newTableName, isNewTable);
}


void executeSORT(){
    logger.log("executeSORT");
    sortTable(false, parsedQuery.sortRelationName);
    return;
}