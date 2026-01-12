# PROJECT PHASE 2 REPORT


## Assumptions:

1. ORDER BY takes only one column input
2. GROUP BY also takes only one column to group by
3. The smaller table in JOIN, fits completely in memory. (Mentioned in method for partition hash join in Elmasri Navasthe)

## 1. SORT

### Syntactic Parsing
- Extracts table name and column names.
- Checks if `BY` and `IN` keywords exist in expected positions.
- Parses sorting order (`ASC` or `DESC`).
- Ensures the number of sorting orders matches the number of columns.

### Semantic Parsing
- Verifies if the table exists in `tableCatalogue`.
- Ensures all specified columns belong to the given table.

### Sorting Logic (`sort.cpp`)
#### Sorting Strategy
- Uses an external **k-way merge sort** with a priority queue for merging runs.
- Sorting happens in multiple passes:

#### Initial Pass:
- Reads table data in chunks within memory buffer constraints.
- Sorts chunks using an in-memory sorting function.
- Writes sorted chunks back as temporary tables.

#### Merging Passes:
- Uses a priority queue to merge sorted chunks iteratively.
- Writes the merged results back to disk as new temporary tables.

#### Final Merge:
- Merges the last temporary table into the final sorted table.
- Deletes intermediate temporary tables.

---

## 2. ORDERBY

### Syntactic Parsing (`syntacticParseORDERBY`)
- Validates the query structure, ensuring the presence of `BY` and `ON`.
- Extracts sorting columns and their respective sorting orders (`ASC` or `DESC`).
- Ensures each column has a corresponding sorting order.
- Returns an error if syntax rules are violated.

### Semantic Parsing (`semanticParseORDERBY`)
- Checks if the input table exists.
- Ensures the result table does not already exist.
- Verifies that all specified sorting columns exist in the input table.
- Returns an error if semantic inconsistencies are found.

### Execution (`executeORDERBY`, `orderby.cpp`)
- Calls `sortTable` to perform sorting.
- Stores sorted data in `parsedQuery.sortResultRelationName`.

---

## 3. GROUP BY

### Syntactic Parsing (`syntacticParseGROUPBY`)
#### Extracts Query Components:
- Identifies result table name.
- Extracts the column to group by.
- Identifies the table from which data is fetched.
- Parses the `HAVING` clause condition (aggregate function, column, comparison operator, and value).
- Parses the `RETURN` clause (aggregation function and column to return).

#### Validates Query Structure:
- Ensures the presence of `BY`, `FROM`, `HAVING`, and `RETURN` keywords in expected positions.
- Checks for a valid binary operator (`==`, `<`, `<=`, `>`, `>=`).
- Verifies that attributes within aggregate functions follow correct syntax.
- Ensures the comparison value in the `HAVING` clause is numeric.

### Semantic Parsing (`semanticParseGROUPBY`)
#### Table and Column Verification:
- Ensures the input table exists in `tableCatalogue`.
- Validates that the `GROUP BY` column exists in the specified table.
- Checks that the columns used in aggregate functions are part of the table.
- Ensures the result table does not already exist.

#### Error Handling:
- Returns appropriate semantic error messages if conditions are not met.

### Execution Logic (`groupByTable`)
#### Data Grouping:
- Reads the table in blocks to stay within memory constraints.
- Groups rows based on the `GROUP BY` column.
- Stores values separately for:
  - The `HAVING` condition aggregate column.
  - The `RETURN` aggregate column.

#### Applying HAVING Clause:
- Computes aggregate function on the `HAVING` column (`SUM`, `AVG`, `MAX`, `MIN`, `COUNT`).
- Filters groups that meet the condition.

#### Computing Return Aggregation:
- Computes the specified aggregate function (`SUM`, `AVG`, `MAX`, `MIN`, `COUNT`) on the `RETURN` column only for filtered groups.

#### Storing Results:
- Creates a new table with:
  - The `GROUP BY` column.
  - The aggregated result column.
- Writes grouped results to disk using an optimized block-based storage mechanism.
- Inserts the resulting table into `tableCatalogue`.

### Execution (`executeGROUPBY`)
- Calls `groupByTable` to process the operation.
- Outputs confirmation of successful execution.

---

## 4. JOIN (Partitioned Hash Join)

### Syntactic Parsing (`syntacticParseJOIN`)
- Extracts the result table name, input tables, and join columns.
- Ensures the presence of keywords `JOIN` and `ON` at expected positions.
- Validates that exactly two tables and two columns are specified.
- Trims leading and trailing spaces from table and column names.
- Returns an error if syntax rules are violated.

### Semantic Parsing (`semanticParseJOIN`)
- Checks if both input tables exist in `tableCatalogue`.
- Ensures that the specified join columns exist in their respective tables.
- Verifies that the result table does not already exist in `tableCatalogue`.
- Returns appropriate semantic error messages if conditions are not met.

### Partitioning Logic (`partitionRelation`)
- Divides each input table into partitions based on the join column.
- Uses a hash function to distribute rows into `numPartitions` partitions.
- Reads table rows using a `Cursor` and assigns each row to the corresponding partition.
- Combines partitioned data into a structured format for further processing.

### Execution Logic (`executeJOIN`)
- Retrieves table metadata and determines column indices for the join attributes.
- Calls `partitionRelation` to split both input tables into partitions.
- Uses a hash table to store partitioned rows from the first table.
- Probes the hash table with rows from the second table and performs the join.
- Merges matching rows from both tables into a new table.
- Writes the result into the final output table and inserts it into `tableCatalogue`.
- Outputs confirmation of successful execution.

---

## Additional Modifications
- Also included modifications to:
  - `syntacticParser.cpp`
  - `syntacticParser.h`
  - `semanticParser.cpp`
  - `semanticParser.h`
  - `executor.cpp`
  - `executor.h`

## Individual contributions
- Roja: Implemented SORT, ORDER BY
- Nikhita: Implemented GROUP BY
- Aayush: Implemented JOIN

