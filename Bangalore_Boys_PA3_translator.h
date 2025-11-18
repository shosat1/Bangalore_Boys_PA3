#ifndef BANGALORE_BOYS_PA3_TRANSLATOR_H
#define BANGALORE_BOYS_PA3_TRANSLATOR_H

#include <stdbool.h>
#include <stdio.h>

#define MAX_NAME_LEN 64
#define MAX_TYPE_LEN 64

struct SymbolEntry;
struct SymbolTable;
struct Quad;
struct List;
struct Expr;
struct Stmt;
typedef struct NameList {
    unsigned int count;
    char items[64][MAX_NAME_LEN];
} NameList;

struct SymbolEntry {
    char name[MAX_NAME_LEN];
    char type[MAX_TYPE_LEN];
    char scope[MAX_TYPE_LEN];
    char nested[MAX_NAME_LEN];
    unsigned int size;
    unsigned int offset;
    bool isTemp;
    struct SymbolTable *nestedTable;
};

struct SymbolTable {
    char name[MAX_NAME_LEN];
    struct SymbolTable *parent;
    struct SymbolEntry *entries;
    unsigned int count;
    unsigned int capacity;
};

struct Quad {
    char op[MAX_NAME_LEN];
    char arg1[MAX_NAME_LEN];
    char arg2[MAX_NAME_LEN];
    char result[MAX_NAME_LEN];
};

struct List {
    unsigned int index;
    struct List *next;
};

struct Expr {
    char place[MAX_NAME_LEN];
    struct List *truelist;
    struct List *falselist;
    bool isBool;
};

struct Stmt {
    struct List *nextlist;
};

/* Symbol table helpers */
struct SymbolTable *createSymbolTable(const char *name, struct SymbolTable *parent);
void pushSymbolTable(struct SymbolTable *table);
void popSymbolTable(void);
struct SymbolTable *currentSymbolTable(void);
struct SymbolTable *globalSymbolTable(void);
struct SymbolEntry *lookupSymbol(const char *name);
struct SymbolEntry *declareSymbol(const char *name, const char *type, bool isTemp);
struct SymbolEntry *declareFunction(const char *name, const char *type);
struct SymbolEntry *genTemp(const char *type);

/* Quad helpers */
unsigned int emitQuad(const char *op, const char *arg1, const char *arg2, const char *result);
unsigned int emitCopy(const char *result, const char *arg1);
unsigned int emitBinary(const char *result, const char *arg1, const char *op, const char *arg2);
unsigned int emitUnary(const char *result, const char *op, const char *arg1);
unsigned int emitGoto(const char *target);
unsigned int emitIfRelop(const char *relop, const char *arg1, const char *arg2);
unsigned int emitIfTrue(const char *arg1);
unsigned int emitIfFalse(const char *arg1);
unsigned int nextQuad(void);

/* Backpatch utilities */
struct List *makeList(unsigned int index);
struct List *mergeLists(struct List *a, struct List *b);
void backpatch(struct List *list, unsigned int target);

/* Expr/Stmt helpers */
struct Expr *newExpr(void);
struct Stmt *newStmt(void);
void convertExprToBool(struct Expr *expr);

/* Output */
void printSymbolTables(FILE *out);
void printQuads(FILE *out);

/* Translator lifecycle */
void initializeTranslator(void);
void finalizeTranslator(const char *outputPath);

#endif /* BANGALORE_BOYS_PA3_TRANSLATOR_H */
