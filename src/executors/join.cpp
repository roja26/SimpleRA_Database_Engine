#include "global.h"

/**
 * @brief File contains methods to process JOIN commands using Partitioned Hash Join.
 * 
 * Syntax:
 *  0            1      2       3        4    5
 * Result-Table <- JOIN 〈table1〉, 〈table2〉 ON 〈col1〉, 〈col2〉
 */

std::vector<std::string> split(const std::string &s, char delimiter) {
    std::vector<std::string> tokens;
    std::stringstream ss(s);
    std::string token;

    while (getline(ss, token, delimiter)) {
        tokens.push_back(token);
    }

    return tokens;
}

// Function to trim leading and trailing spaces
std::string trim(const std::string &s) {
    size_t start = s.find_first_not_of(" \t\n\r");
    size_t end = s.find_last_not_of(" \t\n\r");

    return (start == std::string::npos) ? "" : s.substr(start, end - start + 1);
}

bool syntacticParseJOIN() {
    logger.log("syntacticParseJOIN");

    if (tokenizedQuery.size() != 8 || tokenizedQuery[2] != "JOIN" || 
        tokenizedQuery[5] != "ON" ) {
        cout << "SYNTAX ERROR: Expected format 'Result-table <- JOIN table1, table2 ON col1, col2'\n";
        return false;
    }

    parsedQuery.queryType = JOIN;
    parsedQuery.joinResultRelationName = tokenizedQuery[0];

    vector<string> tables;
    vector<string> columns;
    tables.push_back(tokenizedQuery[3]);
    tables.push_back(tokenizedQuery[4]);
    columns.push_back(tokenizedQuery[6]);
    columns.push_back(tokenizedQuery[7]);

    if (tables.size() != 2 || columns.size() != 2) {
        cout << "SYNTAX ERROR: Expected two tables and two columns.\n";
        return false;
    }

    parsedQuery.joinFirstRelation = trim(tables[0]);
    parsedQuery.joinSecondRelation = trim(tables[1]);
    parsedQuery.joinFirstAttribute = trim(columns[0]);
    parsedQuery.joinSecondAttribute = trim(columns[1]);

    return true;
}

bool semanticParseJOIN() {
    logger.log("semanticParseJOIN");

    if (!tableCatalogue.isTable(parsedQuery.joinFirstRelation) || !tableCatalogue.isTable(parsedQuery.joinSecondRelation)) {
        cout << "SEMANTIC ERROR: One or both relations do not exist.\n";
        return false;
    }

    if (!tableCatalogue.isColumnFromTable(parsedQuery.joinFirstAttribute, parsedQuery.joinFirstRelation)) {
        cout << "SEMANTIC ERROR: Join attribute does not exist in the first relation.\n";
        return false;
    }

    if (!tableCatalogue.isColumnFromTable(parsedQuery.joinSecondAttribute, parsedQuery.joinSecondRelation)) {
        cout << "SEMANTIC ERROR: Join attribute does not exist in the second relation.\n";
        return false;
    }

    if (tableCatalogue.isTable(parsedQuery.joinResultRelationName)) {
        cout << "SEMANTIC ERROR: Result relation already exists.\n";
        return false;
    }

    return true;
}

vector<vector<int>> partitionRelation(Table *table, int keyIndex, int numPartitions) {
    vector<vector<vector<int>>> partitions(numPartitions);

    Cursor cursor(table->tableName, 0);
    vector<int> row;
    while (!(row = cursor.getNext()).empty()) {
        int partitionIdx = hash<int>{}(row[keyIndex]) % numPartitions;
        partitions[partitionIdx].push_back(row);
    }

    vector<vector<int>> partitionedData;
    for (int i = 0; i < numPartitions; i++) {
        for (auto &r : partitions[i]) {
            partitionedData.push_back(r);
        }
    }

    return partitionedData;
}

void executeJOIN() {
    logger.log("executeJOIN");

    Table *table1 = tableCatalogue.getTable(parsedQuery.joinFirstRelation);
    Table *table2 = tableCatalogue.getTable(parsedQuery.joinSecondRelation);

    int leftIndex = table1->getColumnIndex(parsedQuery.joinFirstAttribute);
    int rightIndex = table2->getColumnIndex(parsedQuery.joinSecondAttribute);

    int numPartitions = 4; 

    vector<vector<int>> leftPartitions = partitionRelation(table1, leftIndex, numPartitions);
    vector<vector<int>> rightPartitions = partitionRelation(table2, rightIndex, numPartitions);

    vector<vector<int>> joinedData;
    vector<string> joinedColumnNames = table1->columns;
    joinedColumnNames.insert(joinedColumnNames.end(), table2->columns.begin(), table2->columns.end());


    unordered_map<int, vector<vector<int>>> hashTable;
    
    for (auto &row : leftPartitions) {
        int key = row[leftIndex];
        hashTable[key].push_back(row);
    }

    for (auto &row : rightPartitions) {
        int key = row[rightIndex];
        if (hashTable.find(key) != hashTable.end()) {
            for (auto &match : hashTable[key]) {
                vector<int> combinedRow = match;
                combinedRow.insert(combinedRow.end(), row.begin(), row.end());
                joinedData.push_back(combinedRow);
            }
        }
    }
    

    Table *joinedTable = new Table(parsedQuery.joinResultRelationName, joinedColumnNames);
    for (auto &row : joinedData) {
        joinedTable->writeRow(row);
    }
    joinedTable->blockify();
    tableCatalogue.insertTable(joinedTable);

    cout << "Join operation completed successfully. Result stored in: " << parsedQuery.joinResultRelationName << endl;
}
