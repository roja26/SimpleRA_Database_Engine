# PROJECT PHASE 1 REPORT: Matrix Handling in SimpleRA

## Implementation Details

### 1. SOURCE Command
- The `SOURCE` command reads a file containing multiple queries and executes them sequentially. The filename is provided without the `.ra` extension, which is appended internally.
- No specific paging involved since this command works at the query level.
- Added code in `void executeSOURCE()`, in `executors/source.cpp`, with required error logging.
- Here the `SOURCE` command was already implemented as an executor, but in other cases(below) the following files needed changes to make it a terminal command
    - In `/src`:
        - `syntacticParser.cpp`
        - `syntacticParser.h`
        - `semanticParser.cpp`
        - `semanticParser.h`
        - `executor.cpp`
        - `executor.h`
    - In `/executors`: Created new `<command>.cpp` files as required.

### 2. LOAD MATRIX
- The `LOAD MATRIX` command reads a `.csv` file from the `/data` directory, parses each row as a matrix row, and stores the data as blocks in the `/data/temp` directory.
- Paging structure: Each block (page) contains a set of rows. The number of rows per block is dynamic based on `maxRowsPerBlock`, and the number of columns per block equals `n` (size of the given matrix).
- For eg. 

A 4x4 Matrix:

|  A11  |  A12  |  A13  |  A14  |
|-------|-------|-------|-------|
|  A21  |  A22  |  A23  |  A24  |
|  A31  |  A32  |  A33  |  A34  |
|  A41  |  A42  |  A43  |  A44  |

Paging if `maxRowsPerBlock = 2`:

Page 0:
|  A11  |  A12  |  A13  |  A14  |
|-------|-------|-------|-------|
|  A21  |  A22  |  A23  |  A24  |

Page 0:
|  A31  |  A32  |  A33  |  A34  |
|-------|-------|-------|-------|
|  A41  |  A42  |  A43  |  A44  |

- Created new classes for matrix in:
    - In `/src`:
        - `matrix.cpp` (implemented `extractColumnSize()` and `blockify()` functions for matrix logic)
        - `matrix.h`
        - `matrixCatalogue.cpp`
        - `matrixCatalogue.h`
- For the load command, added code in `semanticParseLOADMATRIX()`, `syntacticParseLOADMATRIX()`, and `executeLOADMATRIX()` in `executors/load.cpp`. Made corresponding changes in parser files.
- Handled error cases (e.g., empty files) and implemented error logging.

### 3. PRINT MATRIX
- `PRINT MATRIX` Retrieves matrix data and prints it. If the matrix size exceeds 20, only the first 20 rows and columns are displayed.
- Reads relevant blocks from the `/data/temp` directory.
- Added functions for matrix in the following files in `/src`:
    - `cursor.cpp`
    - `cursor.h`
    - `page.cpp`
    - `page.h`
    - `bufferManager.cpp`
    - `bufferManager.h`
- Modified `writeRow()` in `matrix.h` to handle line number constraints.
- Added code for the print command in `semanticParsePRINTMATRIX()`, `syntacticParsePRINTMATRIX()`, and `executePRINTMATRIX()` in `executors/print.cpp`. Made required changes in parser files.
- Handles error cases such as empty files.

### 4. EXPORT MATRIX
- The `EXPORT MATRIX` command converts the in-memory matrix representation back to a `.csv` file in the `/data` directory.
- Reads data from each block and appends it to the output file by sequentially reading all matrix blocks.
- Implemented in `makePermanent()` in `matrix.cpp`:
    - Saves the current matrix to a permanent CSV file in the `/data/` directory.
    - Deletes the old source file if the matrix isn't already permanent.
    - Writes the matrix data row by row using a `cursor` to read and `writeRow` to output the data.
- Added code for the export command in `semanticParseEXPORTMATRIX()`, `syntacticParseEXPORTMATRIX()`, and `executeEXPORTMATRIX()` in `executors/export.cpp`. Made necessary changes in parser files.
- Checks for existing file conflicts.

### 5. ROTATE
- `ROTATE` Rotates the matrix 90 degrees clockwise in-place using a layer-by-layer approach.
- Reads and writes data within the same blocks or across adjacent blocks using Efficient in-place swapping of matrix elements within and across pages.
- Our logic involves transposing the matrix and then reversing the elements on each row.
- Implemented in `matrix.cpp`
    - `transpose()`
        - Swaps elements across the diagonal of the matrix to transpose it without using extra space. 
        - For each element `(i, j)` above the diagonal, it identifies the corresponding pages and rows using `maxRowsPerBlock`, then swaps it with the element `(j, i)`. 
        - If both elements are in the same page, it updates the page once; otherwise, it loads both pages, swaps the elements, and writes the updated pages back to disk using `bufferManager`.
    - `rotate()`:  
        - first transposing it using the `transpose()` function.
        -  It then reads each row from the corresponding page, reverses the elements, and writes the updated row back to disk using the `bufferManager`.
- Added code for the rotate command in `semanticParseROTATE()`, `syntacticParseROTATE()`, and `executeROTATE()` in `executors/rotate.cpp`. Made required changes in parser files.

### 6. CROSS TRANSPOSE
- `CROSS TRANSPOSE` individually transposes two matrices and swaps them in-place.
- Reads pages row-wise and writes the transposed data back, swapping the matrices.
- Optimized to minimize page reads/writes during swapping.
- Performs this operation for matrices of different size as well.
- Implemented in `executeCROSSTRANSPOSE()` in `executors/crossTrans.cpp` as need to take two matrix input:
    - It first transposes both matrices, swaps their size-related properties (`size`, `blockCount`, `maxRowsPerBlock`), and then swaps their data blocks using the `bufferManager`. 
    - For both marices, unused blocks are deleted and necessary blocks are created.
    - Finally, the original matrix references(ensuring original matrices in `matrixCatalogue` are updated) are updated with the new properties, including swapping `rowsPerBlockCount`.
- Added code for the cross transpose command in `semanticParseCROSSTRANSPOSE()` and `syntacticParseCROSSTRANSPOSE()` in `executors/crossTrans.cpp`. Made necessary changes in parser files.

### 7. CHECK ANTI-SYMMETRY
- `CHECKANTISYM` compares two matrices to verify if one is the negative transpose of the other.
- Compares corresponding elements after transposing one matrix virtually.
- Implemented in `executeCHECKANTISYM()` in `executors/antiSym.cpp` as need to take two matrix input:
    - It first verifies that both matrices have the same size, then transposes the second matrix.
    - It iterates through corresponding elements of both matrices, checking if the sum of each pair is zero. 
    - If any pair doesn't satisfy this condition, it returns false; otherwise, it returns true.
- Added code for the check anti-symmetry command in `semanticParseCHECKANTISYM()` and `syntacticParseCHECKANTISYM()` in `executors/antiSym.cpp`. Made required parser changes.
- Validates matrix dimensions.


## Assumptions & Information
- Matrices are square with dimensions up to 10000 x 10000 (modifiable via `n * BLOCK_SIZE` in `src/matrix.cpp`).
- All matrix values are integers.
- Files are stored in `/data` and temporary blocks in `/data/temp`.
- Data we tested on in `/data` is `M.csv`, `M'.csv`, `try.ra`, `try'.ra`.


## Contributions
- **Roja:** Implemented `SOURCE`, `LOAD MATRIX`, `PRINT MATRIX`, `CHECKANTISYM`, `EXPORT MATRIX`, `CROSS_TRANSPOSE`. Handled complex in-place matrix operations, optimized buffer management, and ensured proper error handling.
- **Aayush:** Implemented `LOAD MATRIX`, `PRINT MATRIX`, `TRANSPOSE`, `ROTATE`, `CROSS TRANSPOSE`. Worked on buffer optimization. Focused on handling matrix property swaps and efficient data block management.
- **Nikhita** Implemented `LOAD MATRIX`, `PRINT MATRIX`, `TRANSPOSE`, `ROTATE`, `EXPORT MATRIX`. Ensured proper query parsing, optimized output constraints, and managed error logging across commands.

