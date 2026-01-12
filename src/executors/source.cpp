#include "global.h"
# include <iostream>
/**
 * @brief 
 * SYNTAX: SOURCE filename
 */
bool syntacticParseSOURCE()
{
    logger.log("syntacticParseSOURCE");
    if (tokenizedQuery.size() != 2)
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }
    parsedQuery.queryType = SOURCE;
    parsedQuery.sourceFileName = tokenizedQuery[1];
    return true;
}

bool semanticParseSOURCE()
{
    logger.log("semanticParseSOURCE");
    if (!isQueryFile(parsedQuery.sourceFileName))
    {
        cout << "SEMANTIC ERROR: File doesn't exist" << endl;
        return false;
    }

    return true;
}

void executeSOURCE()
{
    logger.log("executeSOURCE");
    // * // * // * //
    ifstream source_file("../data/" + parsedQuery.sourceFileName + ".ra");

    if(!source_file.is_open()) {
        logger.log("\nERROR: Error opening file!");
        cout << "ERROR: Error opening file!\n";
        return;
    }

    regex delim("[^\\s,]+");
    string command;

    while(getline(source_file, command)) {
        tokenizedQuery.clear();
        parsedQuery.clear();
        logger.log("\nReading New Command: ");
        logger.log(command);

        if (command.empty()) {
            cout << "ERROR: EMPTY" << endl;
            continue;
        }

        auto words_start = sregex_iterator(command.begin(), command.end(), delim);
        auto words_end = sregex_iterator();

        for (auto i = words_start; i != words_end; ++i)
            tokenizedQuery.emplace_back((*i).str());


        if (tokenizedQuery.empty())
        {
            cout << "ERROR: EMPTY" << endl;
            continue;
        }

        if (tokenizedQuery.size() == 1){
         if (tokenizedQuery.front() == "QUIT") {
            break;
         }
         cout << "SYNTAX ERROR" << endl;
         continue;
        }

        logger.log("doCommand");
        if (syntacticParse() && semanticParse())
            executeCommand();
    }

    source_file.close();
    // * // * // * //
    return;
}
