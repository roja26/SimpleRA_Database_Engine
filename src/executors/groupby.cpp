#include"global.h"
/**
 * @brief File contains method to process GROUP BY commands.
 * 
 * syntax:
 *  0            1   2    3   4           5    6      7          8                         9          10            11      12                
 * Result-table <- GROUP BY 〈attribute1〉 FROM 〈table〉 HAVING 〈Aggregate-Func1(attribute2)〉 〈bin-op〉 〈attribute-value〉 RETURN 〈Aggregate-Func2(attribute3)〉
 * 
 * sorting_order = ASC | DESC 
 */

bool syntacticParseGROUPBY() {
    logger.log("syntacticParseGROUPBY");
    int n = tokenizedQuery.size();

    if(n < 13 || tokenizedQuery[3] != "BY" || tokenizedQuery[5] != "FROM" || tokenizedQuery[7] != "HAVING" || (tokenizedQuery[9] != "==" && tokenizedQuery[9] != "<" && tokenizedQuery[9] != "<=" && tokenizedQuery[9] != ">" && tokenizedQuery[9] != ">=") || tokenizedQuery[11] != "RETURN") {
        cout << "SYNTAX ERROR: Expected 'BY', 'FROM', 'HAVING', 'RETURN' and one of ==, <, <=, >, >= in the query.\n";
        return false;
    }

    parsedQuery.queryType = GROUP_BY;
    parsedQuery.groupByResultRelationName = tokenizedQuery[0];
    parsedQuery.groupByRelationName = tokenizedQuery[6];
    parsedQuery.groupByAttribute1 = tokenizedQuery[4];

    parsedQuery.groupByBinaryOperator = getBinaryOperator(tokenizedQuery[9]);

    string attribute2 = tokenizedQuery[8];
    string attribute3 = tokenizedQuery[12];

    splitAttribute(attribute2, parsedQuery.groupByAttribute2FuncName, parsedQuery.groupByAttribute2);
    splitAttribute(attribute3, parsedQuery.groupByAttribute3FuncName, parsedQuery.groupByAttribute3);

  
    if (!isNumeric(tokenizedQuery[10])) {
        cout << "SYNTAX ERROR: Expected numeric value in the attribute value.\n";
        return false;
    }
    
    parsedQuery.aggregateFunctionConditionValue = stoi(tokenizedQuery[10]);

    cout << "Parsed query: " << parsedQuery.groupByResultRelationName << " <- GROUP BY " << parsedQuery.groupByAttribute1 << " FROM " << parsedQuery.groupByRelationName << " HAVING " << parsedQuery.groupByAttribute2FuncName << "(" << parsedQuery.groupByAttribute2 << ") " << parsedQuery.groupByBinaryOperator << " " << parsedQuery.aggregateFunctionConditionValue << " RETURN " << parsedQuery.groupByAttribute3FuncName << "(" << parsedQuery.groupByAttribute3 << ")" << endl;

    return true;

}

BinaryOperator getBinaryOperator(string op){
    if(op == "<")
        return LESS_THAN;
    else if(op == ">")
        return GREATER_THAN;
    else if(op == "<=")
        return LEQ;
    else if(op == ">=")
        return GEQ;
    else if(op == "==")
        return EQUAL;
    else
    {
        cout << "SYNTAX ERROR: Not an operator" << endl;
        return NO_BINOP_CLAUSE;
    }
}

bool splitAttribute(string attribute, string &functionName, string &attributeName) {
    int i = 0;
    while(i < attribute.size() && attribute[i] != '(') {
        i++;
    }

    if(i == attribute.size()) {
        cout << "SYNTAX ERROR: Expected '(' in the query.\n";
        return false;
    }

    if (attribute.substr(0, i) != "MAX" && attribute.substr(0, i) != "MIN" && attribute.substr(0, i) != "COUNT" && attribute.substr(0, i) != "SUM" && attribute.substr(0, i) != "AVG") {
        cout << "SYNTAX ERROR: Expected MAX, MIN, COUNT, SUM, AVG in the query.\n";
        return false;
    }

    functionName = attribute.substr(0, i);
    attributeName = attribute.substr(i+1, attribute.size()-i-2);
    return true;
}

bool isNumeric(const std::string& str) {
    try {
        if (str.empty()) return false;  
        std::size_t pos;
        std::stoi(str, &pos); 
        return pos == str.size();  
    } catch (...) {
        return false;  
    }
}

bool semanticParseGROUPBY() {
    logger.log("semanticParseGROUPBY");

    if(!tableCatalogue.isTable(parsedQuery.groupByRelationName)) {
        cout << "SEMANTIC ERROR: Relation doesn't exist.\n";
        return false;
    }

    if(!tableCatalogue.isColumnFromTable(parsedQuery.groupByAttribute1, parsedQuery.groupByRelationName)) {
        cout << "SEMANTIC ERROR: Attribute 1 doesn't exist in the relation.\n" << parsedQuery.groupByAttribute1 << endl;
        return false;
    }

    if(parsedQuery.groupByAttribute2FuncName != "" && !tableCatalogue.isColumnFromTable(parsedQuery.groupByAttribute2, parsedQuery.groupByRelationName)) {
        cout << "SEMANTIC ERROR: Attribute 2 doesn't exist in the relation.\n";
        return false;
    }

    if(parsedQuery.groupByAttribute3FuncName != "" && !tableCatalogue.isColumnFromTable(parsedQuery.groupByAttribute3, parsedQuery.groupByRelationName)) {
        cout << "SEMANTIC ERROR: Attribute 3 doesn't exist in the relation.\n";
        return false;
    }

    if (tableCatalogue.isTable(parsedQuery.groupByResultRelationName)) {
        cout << "SEMANTIC ERROR: Result relation already exists.\n";
        return false;
    }

    return true;

}


void groupByTable() {
    logger.log("groupByTable");

    Table* table = tableCatalogue.getTable(parsedQuery.groupByRelationName);
    int groupByColIdx = table->getColumnIndex(parsedQuery.groupByAttribute1);
    int conditionColIdx = table->getColumnIndex(parsedQuery.groupByAttribute2);
    int returnColIdx = table->getColumnIndex(parsedQuery.groupByAttribute3);

    unordered_map<int, vector<int>> conditionGroups; 
    unordered_map<int, vector<int>> returnGroups; 

    for (int i = 0; i < table->blockCount; i++) {
        Cursor cursor(table->tableName, i);
        for (int rowIdx = 0; rowIdx < table->rowsPerBlockCount[i]; rowIdx++) {
            vector<int> row = cursor.getNext();
            if (!row.empty()) {
                int key = row[groupByColIdx];
                conditionGroups[key].push_back(row[conditionColIdx]);
                returnGroups[key].push_back(row[returnColIdx]);
            }
        }
    }

    unordered_map<int, int> filteredGroups;

    // Apply HAVING condition based on `groupByAttribute2`
    for (auto& [key, values] : conditionGroups) {
        int conditionValue = 0;
        if (parsedQuery.groupByAttribute2FuncName == "SUM") {
            conditionValue = accumulate(values.begin(), values.end(), 0);
        } else if (parsedQuery.groupByAttribute2FuncName == "AVG") {
            conditionValue = accumulate(values.begin(), values.end(), 0) / values.size();
        } else if (parsedQuery.groupByAttribute2FuncName == "MAX") {
            conditionValue = *max_element(values.begin(), values.end());
        } else if (parsedQuery.groupByAttribute2FuncName == "MIN") {
            conditionValue = *min_element(values.begin(), values.end());
        } else if (parsedQuery.groupByAttribute2FuncName == "COUNT") {
            conditionValue = values.size();
        }

        if (evaluateBinOp(conditionValue, parsedQuery.aggregateFunctionConditionValue, parsedQuery.groupByBinaryOperator)) {
            filteredGroups[key] = conditionValue;
        }
    }

    unordered_map<int, int> finalResults; 

    // Compute aggregation on `groupByAttribute3` only for filtered groups
    for (auto& [key, _] : filteredGroups) {
        vector<int>& returnValues = returnGroups[key];

        int result = 0;
        if (parsedQuery.groupByAttribute3FuncName == "SUM") {
            result = accumulate(returnValues.begin(), returnValues.end(), 0);
        } else if (parsedQuery.groupByAttribute3FuncName == "AVG") {
            result = accumulate(returnValues.begin(), returnValues.end(), 0) / returnValues.size();
        } else if (parsedQuery.groupByAttribute3FuncName == "MAX") {
            result = *max_element(returnValues.begin(), returnValues.end());
        } else if (parsedQuery.groupByAttribute3FuncName == "MIN") {
            result = *min_element(returnValues.begin(), returnValues.end());
        } else if (parsedQuery.groupByAttribute3FuncName == "COUNT") {
            result = returnValues.size();
        }

        finalResults[key] = result;
    }

    Table* groupedTable = new Table(parsedQuery.groupByResultRelationName);
    groupedTable->columns = {
        parsedQuery.groupByAttribute1,
        parsedQuery.groupByAttribute3FuncName + "(" + parsedQuery.groupByAttribute3 + ")"
    };
    groupedTable->sourceFileName = "../data/temp/" + groupedTable->tableName + ".csv";
    groupedTable->columnCount = 2;
    groupedTable->maxRowsPerBlock = (uint)((BLOCK_SIZE * 1000) / (sizeof(int) * groupedTable->columnCount)); // 1000
    groupedTable->writeRow<string>(groupedTable->columns);

    for (const auto& [key, value] : finalResults) {
        groupedTable->writeRow<int>({key, value});
    }
    groupedTable->blockify();
    tableCatalogue.insertTable(groupedTable);
}



void executeGROUPBY() {
    logger.log("executeGROUPBY");
    groupByTable();
    cout << "Group By operation completed successfully. Result stored in: " << parsedQuery.groupByResultRelationName << endl;
    return ;

}

