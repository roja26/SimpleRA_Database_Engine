# Phase 3 - Report

### Assumptions:
- We ensure we can store a maximum of 10 blocks worth of memory
at any given time, by changing `uint BLOCK_COUNT = 10; // 2` in `server.cpp`

## **Indexing Structure: Secondary Index on Non-Key, Non-Ordering Columns**

We implemented a **non-dense secondary index** on every column during the `blockify()` process in `table.cpp`. Each column is assigned a `SecondaryIndex` object at load time.

#### **Index Construction**
- Each index entry maps a column value (key) to a pointer block containing record pointers.
- If multiple pointers share a key, they are chained using `nextBlockIndex` across multiple pointer blocks.

```cpp
SecondaryIndex::SecondaryIndex(tableName, columnName, columnIndex)
```
Initializes the index with a calculated maximum number of entries/pointers per block based on `BLOCK_SIZE`.

#### **Core Operations**
- **Insert**: Adds a `RecordPointer` to the index, allocating and chaining pointer blocks as needed.
- **Search**: Supports binary operations (==, !=, <, <=, >, >=) by scanning the index entries and collecting all matching record pointers.
- **Update**: Replaces a record pointer’s key by deleting and reinserting.
- **Remove**: Erases a specific record pointer from the associated pointer block chain.
- **saveToDisk()**: Serializes and stores index entries and pointer blocks as paged files.

#### **Integration in `blockify()`**
- During CSV parsing, for each row:
  - Data is added to the in-memory page buffer.
  - Record pointers are inserted into column-wise secondary indexes.
- Once a page is full or all rows are processed, it's written to disk.
- All constructed indexes are saved to disk at the end.

This design enables efficient **value-based searches and range queries** across non-key attributes, even for large tables exceeding memory capacity.

## Operations
- We added required code to files `syntacticParser.h`, `syntacticParser.c`, `semanticParser.h`, `semanticParser.c`, `executors.h`, `executors.c` and to `/executors` to create the required commands.
- Then the operations insert, delete and update were done to the table and the index and required adjustments were made.

## 1. SEARCH Operation (Using Secondary Index)

### Goal:  
Retrieve records from a table that satisfy a condition on a column using a **secondary index** and store the result in a new table.

### Algorithm Flow:

#### 1. **Syntactic Parsing (`syntacticParseSEARCH`)**
   - Validate query format:  
     Syntax expected: `R <- SEARCH FROM table_name WHERE col_name bin_op value`
   - Extract and store:
     - Result relation name (`R`)
     - Table to search (`table_name`)
     - Target column (`col_name`)
     - Comparison operator (`bin_op`)
     - Value to compare (`value`)

#### 2. **Semantic Parsing (`semanticParseSEARCH`)**
   - Check:
     - Result table `R` doesn't already exist.
     - Search table exists in the catalog.
     - Column exists in the specified table.

#### 3. **Execution (`executeSEARCH`)**
   - Retrieve the table object from the catalog.
   - Check for existence of a secondary index on `col_name`.
   - Use the index's `search(binOp, value)` method to get matching `RecordPointer`s.
   - For each `RecordPointer`:
     - Load the page from disk using `BufferManager`.
     - Retrieve the row and store it into a new `resultTable`.
   - Finally, `blockify()` and insert `resultTable` into the catalog if it's non-empty.

## 2. INSERT Operation

### Goal:
Insert a new row into a table and update all relevant **secondary indexes**.

### Algorithm Flow:

#### 1. **Syntactic Parsing (`syntacticParseINSERT`)**
   - Format:  
     `INSERT INTO table_name (col1 = val1, col2 = val2, ...)`
   - Parse column names and values.
   - Handle parentheses and commas properly.
   - Populate `parsedQuery.insertColumnNames` and `insertColumnValues`.

#### 2. **Semantic Parsing (`semanticParseINSERT`)**
   - Verify that:
     - Table exists.
     - All specified columns exist in the table.

#### 3. **Execution (`executeINSERT`)**
   - Retrieve table metadata.
   - Ensure all columns are accounted for (fill missing with 0s).
   - Reorder values to match the order of `table->columns`.
   - Check the last page:
     - If full, create a new page and insert.
     - If space remains, append to current page and overwrite.
   - Update row and block count.
   - **For each column**:
     - Construct a `RecordPointer`.
     - Insert entry into the corresponding secondary index.
   - Persist updated indexes to disk.

## 3. DELETE

### Goal:  
Delete all rows from a table satisfying a condition on a column, using **secondary indexing** for efficient matching.

### Algorithm Flow:

### 1. **Syntactic Parsing (`syntacticParseDELETE`)**
   - Format:  
     `DELETE FROM table_name WHERE col bin_op val`
   - Parse:
     - Table name
     - WHERE clause column, operator, and value

### 2. **Semantic Parsing (`semanticParseDELETE`)**
   - Check if:
     - Table exists
     - Column in WHERE clause exists

### 3. **Execution (`executeDELETE`)**
   - Retrieve the table and verify secondary index on the WHERE clause column.
   - Use the index to get matching `RecordPointer`s.
   - For each match:
     - Adjust for any prior deletions in the block (row shifting).
     - Load the page, remove the matching row, append a dummy row (`-1`s).
     - Write the modified page back to disk.
     - Update all secondary indexes:
       - Remove the deleted row's entries.
       - Shift entries for subsequent rows and update their pointers.
   - Persist all updated indexes to disk.


## 4. UPDATE Operation

### Goal:
Update values in a column for all rows satisfying a condition on another column, using **secondary indexing** for efficient matching.

### Algorithm Flow:

#### 1. **Syntactic Parsing (`syntacticParseUPDATE`)**
   - Format:  
     `UPDATE table_name WHERE col bin_op val SET col = new_val`
   - Parse:
     - Table name
     - WHERE clause column, operator, and value
     - SET clause column and new value

#### 2. **Semantic Parsing (`semanticParseUPDATE`)**
   - Check if:
     - Table exists.
     - Columns in WHERE and SET clauses exist.

#### 3. **Execution (`executeUPDATE`)**
   - Get target table and columns.
   - Ensure a secondary index exists on the WHERE clause column.
   - Retrieve matching `RecordPointer`s using the index's `search(...)`.
   - For each match:
     - Load page from disk.
     - Retrieve and update the row.
     - Write the updated page back.
     - If SET column has an index:
       - Delete old index entry.
       - Insert new value with updated `RecordPointer`.

   - Persist all modified indexes back to disk.


### Contrubtions of Members

- Roja: Implementing Indexing & Search
- Nikhita: Insert 
- Aayush: Remove & Update