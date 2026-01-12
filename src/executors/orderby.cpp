#include"global.h"
/**
 * @brief File contains method to process ORDER BY commands.
 * 
 * syntax:
 *  0            1   2    3    4              5      6   7
 * Result-table <- ORDER BY attribute-name ASC|DESC ON table-name
 * 
 * sorting_order = ASC | DESC 
 */

bool syntacticParseORDERBY() {
    logger.log("syntacticParseORDERBY");
    int n = tokenizedQuery.size();

    if(n != 8 || tokenizedQuery[3] != "BY" || tokenizedQuery[n-2] != "ON") {
        cout << "SYNTAX ERROR: Expected 'BY' and 'ON' in the query.\n";
        return false;
    }

    parsedQuery.queryType = ORDER_BY;
    parsedQuery.sortRelationName = tokenizedQuery[n-1];
    parsedQuery.sortResultRelationName = tokenizedQuery[0];

    int i=4;
    parsedQuery.sortColumnNames.clear();
    parsedQuery.sortColumnIndices.clear();
    parsedQuery.sortingStrategies.clear();

    while(i < n && (tokenizedQuery[i] != "ASC" && tokenizedQuery[i] != "DESC")) {
        parsedQuery.sortColumnNames.push_back(tokenizedQuery[i]);
        i++;
        
    }

    if(i == n || (tokenizedQuery[i] != "ASC" && tokenizedQuery[i] != "DESC")) {
        cout << "SYNTAX ERROR: Expected 'ASC' or 'DESC' before sorting order.\n";
        return false;
    }

    while(i < n-2) {
        if(tokenizedQuery[i] == "ASC") {
            parsedQuery.sortingStrategies.push_back(ASC);
        } 
        else if(tokenizedQuery[i] == "DESC") {
            parsedQuery.sortingStrategies.push_back(DESC);
        } 
        else {
            cout << "SYNTAX ERROR: Expected 'ASC' or 'DESC'. Found: " << tokenizedQuery[i] << " " << i << "\n";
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

bool semanticParseORDERBY() {
    logger.log("semanticParseORDERBY");
    if(!tableCatalogue.isTable(parsedQuery.sortRelationName)) {
        cout << "SEMANTIC ERROR: Relation doesn't exist\n";
        return false;
    }

    if(tableCatalogue.isTable(parsedQuery.sortResultRelationName)) {
        cout << "SEMANTIC ERROR: Result Relation already exists\n";
        return false;
    }

    Table* table = tableCatalogue.getTable(parsedQuery.sortRelationName);
    for(int i=0; i<parsedQuery.sortColumnNames.size(); i++) {
        if(!tableCatalogue.isColumnFromTable(parsedQuery.sortColumnNames[i], parsedQuery.sortRelationName)) {
            cout << "SEMANTIC ERROR: Column doesn't exist in relation\n ";
            return false;
        }
    }

    return true;
}

void executeORDERBY() {
    logger.log("executeORDERBY");
    sortTable(true, parsedQuery.sortResultRelationName);
    return;
}