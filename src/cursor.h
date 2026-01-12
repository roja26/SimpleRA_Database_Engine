#ifndef BUFFER_H
#define BUFFER_H

#include"bufferManager.h"

#endif
/**
 * @brief The cursor is an important component of the system. To read from a
 * table, you need to initialize a cursor. The cursor reads rows from a page one
 * at a time.
 *
 */
class Cursor{
    public:
    Page page;
    int pageIndex;
    string tableName;
    string matrixName;
    int pagePointer;

    public:
    Cursor(string tableName, int pageIndex);
    Cursor(string matrixName, int pageIndex, int size);
    vector<int> getNext();
    vector<int> getNextMatrix();
    void nextPage(int pageIndex);
    void nextPageMatrix(int pageIndex, int size);
};