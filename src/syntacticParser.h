#include "tableCatalogue.h"
#include "matrixCatalogue.h"

using namespace std;

enum QueryType
{
    CLEAR,
    CROSS,
    DISTINCT,
    EXPORT,
    INDEX,
    JOIN,
    LIST,
    LOAD,
    PRINT,
    PROJECTION,
    RENAME,
    SELECTION,
    SORT,
    SOURCE,
    LOAD_MATRIX,
    PRINT_MATRIX,
    EXPORT_MATRIX,
    TRANSPOSE,
    ROTATE,
    CHECKANTISYM,
    CROSSTRANSPOSE,
    UNDETERMINED,
    INPLACE_SORT,
    ORDER_BY,
    GROUP_BY,
    SEARCH,
    INSERT,
    DELETE,
    UPDATE,
};

enum BinaryOperator
{
    LESS_THAN,
    GREATER_THAN,
    LEQ,
    GEQ,
    EQUAL,
    NOT_EQUAL,
    NO_BINOP_CLAUSE
};

enum SortingStrategy
{
    ASC,
    DESC,
    NO_SORT_CLAUSE
};

enum SelectType
{
    COLUMN,
    INT_LITERAL,
    NO_SELECT_CLAUSE
};

class ParsedQuery
{

public:
    QueryType queryType = UNDETERMINED;

    string clearRelationName = "";

    string crossResultRelationName = "";
    string crossFirstRelationName = "";
    string crossSecondRelationName = "";

    string antiSymFirstRelationName = "";
    string antiSymSecondRelationName = "";

    string crossTransFirstRelationName = "";
    string crossTransSecondRelationName = "";

    string distinctResultRelationName = "";
    string distinctRelationName = "";

    string exportRelationName = "";

    IndexingStrategy indexingStrategy = NOTHING;
    string indexColumnName = "";
    string indexRelationName = "";

    BinaryOperator joinBinaryOperator = NO_BINOP_CLAUSE;
    string joinResultRelationName = "";
    string joinFirstRelationName = "";
    string joinSecondRelationName = "";
    string joinFirstColumnName = "";
    string joinSecondColumnName = "";

    string loadRelationName = "";
    // string loadMatrixRelationName = "";

    string printRelationName = "";

    string projectionResultRelationName = "";
    vector<string> projectionColumnList;
    string projectionRelationName = "";

    string renameFromColumnName = "";
    string renameToColumnName = "";
    string renameRelationName = "";

    SelectType selectType = NO_SELECT_CLAUSE;
    BinaryOperator selectionBinaryOperator = NO_BINOP_CLAUSE;
    string selectionResultRelationName = "";
    string selectionRelationName = "";
    string selectionFirstColumnName = "";
    string selectionSecondColumnName = "";
    int selectionIntLiteral = 0;

    SortingStrategy sortingStrategy = NO_SORT_CLAUSE;
    string sortResultRelationName = "";
    string sortColumnName = "";
    string sortRelationName = "";
    vector<string> sortColumnNames;
    vector<int> sortColumnIndices;
    vector<SortingStrategy> sortingStrategies;

    string groupByResultRelationName = "";
    string groupByRelationName = "";
    string groupByAttribute1 = "";
    string groupByAttribute2 = "";
    
    string groupByAttribute2FuncName="";
    string groupByAttribute3FuncName="";
    string groupByAttribute3="";
    int aggregateFunctionConditionValue=-1;
    BinaryOperator groupByBinaryOperator = NO_BINOP_CLAUSE;

    string sourceFileName = "";

    string joinFirstRelation = "";
    string joinSecondRelation = "";
    string joinFirstAttribute = "";
    string joinSecondAttribute = "";

    string searchResultRelationName = "";
    string searchRelationName = "";
    string searchColumnName = "";
    int searchColumnValue = 0;
    string searchBinaryOperator = "";

    string insertRelationName = "";
    vector<string> insertColumnNames;
    vector<int> insertColumnValues;

    string deleteRelationName = "";
    string deleteColumnName = "";
    string deleteBinaryOperator = "";
    int deleteColumnValue = 0;

    string updateRelationName = "";
    string updateColumnName = "";
    string updateBinaryOperator = "";
    int updateColumnValue = 0;
    string updateSetColumnName = "";
    int updateSetColumnValue = 0;

    ParsedQuery();
    void clear();
};

bool syntacticParse();
bool syntacticParseCLEAR();
bool syntacticParseCROSS();
bool syntacticParseDISTINCT();
bool syntacticParseEXPORT();
bool syntacticParseEXPORTMATRIX();
bool syntacticParseINDEX();
bool syntacticParseJOIN();
bool syntacticParseLIST();
bool syntacticParseLOAD();
bool syntacticParseLOADMATRIX();
bool syntacticParsePRINT();
bool syntacticParsePRINTMATRIX();
bool syntacticParsePROJECTION();
bool syntacticParseRENAME();
bool syntacticParseSELECTION();
bool syntacticParseSORT();
bool syntacticParseSOURCE();
bool syntacticParseTRANSPOSE();
bool syntacticParseROTATE();
bool syntacticParseCHECKANTISYM();
bool syntacticParseCROSSTRANSPOSE();
bool syntacticParseORDERBY();
bool syntacticParseGROUPBY();
bool syntacticParseSEARCH();
bool syntacticParseINSERT();
bool syntacticParseDELETE();
bool syntacticParseUPDATE();
bool isFileExists(string tableName);
bool isQueryFile(string fileName);
