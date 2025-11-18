#include "Bangalore_Boys_PA3_translator.h"
#include <stdlib.h>
#include <string.h>

#define INITIAL_SYMBOL_CAPACITY 32
#define MAX_SYMBOL_TABLES 32
#define MAX_QUADS 4096

static struct SymbolTable *symbolTableStack[MAX_SYMBOL_TABLES];
static int symbolTableTop = -1;
static struct SymbolTable *allSymbolTables[MAX_SYMBOL_TABLES];
static unsigned int totalSymbolTables = 0;

static struct Quad quadArray[MAX_QUADS];
static unsigned int quadIndex = 0;

static unsigned int tempCounter = 0;

static struct SymbolTable *allocateSymbolTable(const char *name, struct SymbolTable *parent) {
    struct SymbolTable *table = (struct SymbolTable *)calloc(1, sizeof(struct SymbolTable));
    if (!table) {
        fprintf(stderr, "Out of memory while creating symbol table\n");
        exit(EXIT_FAILURE);
    }
    strncpy(table->name, name ? name : "anonymous", MAX_NAME_LEN - 1);
    table->parent = parent;
    table->capacity = INITIAL_SYMBOL_CAPACITY;
    table->entries = (struct SymbolEntry *)calloc(table->capacity, sizeof(struct SymbolEntry));
    if (!table->entries) {
        fprintf(stderr, "Out of memory while allocating symbol entries\n");
        exit(EXIT_FAILURE);
    }
    if (totalSymbolTables < MAX_SYMBOL_TABLES) {
        allSymbolTables[totalSymbolTables++] = table;
    }
    return table;
}

struct SymbolTable *createSymbolTable(const char *name, struct SymbolTable *parent) {
    return allocateSymbolTable(name, parent);
}

static void ensureCapacity(struct SymbolTable *table) {
    if (table->count < table->capacity) {
        return;
    }
    table->capacity *= 2;
    table->entries = (struct SymbolEntry *)realloc(table->entries, table->capacity * sizeof(struct SymbolEntry));
    if (!table->entries) {
        fprintf(stderr, "Failed to grow symbol table\n");
        exit(EXIT_FAILURE);
    }
}

void pushSymbolTable(struct SymbolTable *table) {
    if (symbolTableTop + 1 >= MAX_SYMBOL_TABLES) {
        fprintf(stderr, "Symbol table stack overflow\n");
        exit(EXIT_FAILURE);
    }
    symbolTableStack[++symbolTableTop] = table;
}

void popSymbolTable(void) {
    if (symbolTableTop >= 0) {
        symbolTableTop--;
    }
}

struct SymbolTable *currentSymbolTable(void) {
    if (symbolTableTop >= 0) {
        return symbolTableStack[symbolTableTop];
    }
    return NULL;
}

struct SymbolTable *globalSymbolTable(void) {
    if (totalSymbolTables > 0) {
        return allSymbolTables[0];
    }
    return NULL;
}

struct SymbolEntry *lookupSymbol(const char *name) {
    struct SymbolTable *table = currentSymbolTable();
    while (table) {
        for (unsigned int i = 0; i < table->count; ++i) {
            if (strcmp(table->entries[i].name, name) == 0) {
                return &table->entries[i];
            }
        }
        table = table->parent;
    }
    return NULL;
}

struct SymbolEntry *declareSymbol(const char *name, const char *type, bool isTemp) {
    struct SymbolTable *table = currentSymbolTable();
    if (!table) {
        fprintf(stderr, "No active symbol table while declaring %s\n", name);
        exit(EXIT_FAILURE);
    }
    if (!isTemp) {
        struct SymbolEntry *existing = lookupSymbol(name);
        if (existing && !existing->isTemp) {
            return existing;
        }
    }
    ensureCapacity(table);
    struct SymbolEntry *entry = &table->entries[table->count++];
    memset(entry, 0, sizeof(*entry));
    strncpy(entry->name, name, MAX_NAME_LEN - 1);
    strncpy(entry->type, type, MAX_TYPE_LEN - 1);
    strncpy(entry->scope, (table == globalSymbolTable()) ? "global" : "local", MAX_TYPE_LEN - 1);
    entry->size = 4;
    entry->offset = table->count * 4;
    entry->isTemp = isTemp;
    snprintf(entry->nested, MAX_NAME_LEN, "%s", "null");
    entry->nestedTable = NULL;
    return entry;
}

struct SymbolEntry *declareFunction(const char *name, const char *type) {
    struct SymbolEntry *entry = declareSymbol(name, type, false);
    strncpy(entry->scope, "func", MAX_TYPE_LEN - 1);
    return entry;
}

struct SymbolEntry *genTemp(const char *type) {
    char buffer[MAX_NAME_LEN];
    snprintf(buffer, sizeof(buffer), "t%u", tempCounter++);
    return declareSymbol(buffer, type, true);
}

unsigned int emitQuad(const char *op, const char *arg1, const char *arg2, const char *result) {
    if (quadIndex >= MAX_QUADS) {
        fprintf(stderr, "Quad array overflow\n");
        exit(EXIT_FAILURE);
    }
    struct Quad *q = &quadArray[quadIndex];
    memset(q, 0, sizeof(*q));
    if (op) strncpy(q->op, op, MAX_NAME_LEN - 1);
    if (arg1) strncpy(q->arg1, arg1, MAX_NAME_LEN - 1);
    if (arg2) strncpy(q->arg2, arg2, MAX_NAME_LEN - 1);
    if (result) strncpy(q->result, result, MAX_NAME_LEN - 1);
    return quadIndex++;
}

unsigned int emitCopy(const char *result, const char *arg1) {
    return emitQuad("=", arg1, NULL, result);
}

unsigned int emitBinary(const char *result, const char *arg1, const char *op, const char *arg2) {
    return emitQuad(op, arg1, arg2, result);
}

unsigned int emitUnary(const char *result, const char *op, const char *arg1) {
    return emitQuad(op, arg1, NULL, result);
}

unsigned int emitGoto(const char *target) {
    return emitQuad("goto", NULL, NULL, target);
}

unsigned int emitIfRelop(const char *relop, const char *arg1, const char *arg2) {
    char op[MAX_NAME_LEN];
    snprintf(op, sizeof(op), "if%s", relop);
    return emitQuad(op, arg1, arg2, NULL);
}

unsigned int emitIfTrue(const char *arg1) {
    return emitQuad("if", arg1, NULL, NULL);
}

unsigned int emitIfFalse(const char *arg1) {
    return emitQuad("ifFalse", arg1, NULL, NULL);
}

unsigned int nextQuad(void) {
    return quadIndex;
}

struct List *makeList(unsigned int index) {
    struct List *node = (struct List *)malloc(sizeof(struct List));
    node->index = index;
    node->next = NULL;
    return node;
}

struct List *mergeLists(struct List *a, struct List *b) {
    if (!a) return b;
    struct List *temp = a;
    while (temp->next) {
        temp = temp->next;
    }
    temp->next = b;
    return a;
}

static void patchIndex(unsigned int index, unsigned int target) {
    if (index >= quadIndex) {
        fprintf(stderr, "Invalid quad index to backpatch\n");
        exit(EXIT_FAILURE);
    }
    snprintf(quadArray[index].result, MAX_NAME_LEN, "%u", target);
}

void backpatch(struct List *list, unsigned int target) {
    while (list) {
        patchIndex(list->index, target);
        list = list->next;
    }
}

struct Expr *newExpr(void) {
    struct Expr *expr = (struct Expr *)calloc(1, sizeof(struct Expr));
    return expr;
}

struct Stmt *newStmt(void) {
    struct Stmt *stmt = (struct Stmt *)calloc(1, sizeof(struct Stmt));
    return stmt;
}

void convertExprToBool(struct Expr *expr) {
    if (!expr || expr->isBool) {
        return;
    }
    unsigned int trueIndex = emitIfTrue(expr->place);
    unsigned int gotoIndex = emitGoto(NULL);
    expr->truelist = makeList(trueIndex);
    expr->falselist = makeList(gotoIndex);
    expr->isBool = true;
}

static void printSingleSymbolTable(FILE *out, struct SymbolTable *table) {
    fprintf(out, "-------------------ST:%s, Parent:%s\n", table->name, table->parent ? table->parent->name : "null");
    for (unsigned int i = 0; i < table->count; ++i) {
        struct SymbolEntry *entry = &table->entries[i];
        if (entry->isTemp) continue;
        fprintf(out, "%s, %s, %s, %s\n", entry->name, entry->type, entry->scope, entry->nestedTable ? entry->nestedTable->name : "null");
    }
    fprintf(out, "-------------------\n");
}

void printSymbolTables(FILE *out) {
    for (unsigned int i = 0; i < totalSymbolTables; ++i) {
        printSingleSymbolTable(out, allSymbolTables[i]);
    }
}

void printQuads(FILE *out) {
    for (unsigned int i = 0; i < quadIndex; ++i) {
        struct Quad *q = &quadArray[i];
        fprintf(out, "%u:\t", i);
        if (strcmp(q->op, "=") == 0) {
            fprintf(out, "%s = %s\n", q->result, q->arg1);
        } else if (strcmp(q->op, "goto") == 0) {
            fprintf(out, "goto %s\n", q->result);
        } else if (strncmp(q->op, "if", 2) == 0) {
        if (strcmp(q->op, "ifFalse") == 0) {
            fprintf(out, "ifFalse %s goto %s\n", q->arg1, q->result);
        } else if (strcmp(q->op, "if") == 0) {
            fprintf(out, "if %s goto %s\n", q->arg1, q->result);
        } else {
                fprintf(out, "%s %s %s goto %s\n", q->op, q->arg1, q->arg2, q->result);
            }
        } else if (strcmp(q->op, "param") == 0) {
            fprintf(out, "param %s\n", q->arg1);
        } else if (strcmp(q->op, "call") == 0) {
            if (q->result[0] != '\0') {
                fprintf(out, "%s = call %s, %s\n", q->result, q->arg1, q->arg2);
            } else {
                fprintf(out, "call %s, %s\n", q->arg1, q->arg2);
            }
        } else if (strcmp(q->op, "return") == 0) {
            fprintf(out, "return %s\n", q->arg1);
        } else if (strcmp(q->op, "print") == 0 || strcmp(q->op, "read") == 0) {
            fprintf(out, "%s %s\n", q->op, q->arg1);
        } else if (strcmp(q->op, "stop") == 0) {
            fprintf(out, "stop\n");
        } else {
            fprintf(out, "%s = %s %s %s\n", q->result, q->arg1, q->op, q->arg2);
        }
    }
}

void initializeTranslator(void) {
    totalSymbolTables = 0;
    symbolTableTop = -1;
    quadIndex = 0;
    tempCounter = 0;
    struct SymbolTable *global = createSymbolTable("global", NULL);
    pushSymbolTable(global);
}

void finalizeTranslator(const char *outputPath) {
    FILE *out = stdout;
    FILE *fileOut = NULL;
    if (outputPath) {
        fileOut = fopen(outputPath, "w");
        if (!fileOut) {
            perror("fopen");
        }
    }
    FILE *targets[2] = { out, fileOut };
    for (int i = 0; i < 2; ++i) {
        if (!targets[i]) continue;
        printSymbolTables(targets[i]);
        printQuads(targets[i]);
    }
    if (fileOut) {
        fclose(fileOut);
    }
}
extern int yyparse(void);
extern FILE *yyin;

int main(int argc, char **argv) {
    initializeTranslator();
    if (argc > 1) {
        yyin = fopen(argv[1], "r");
        if (!yyin) {
            perror("fopen");
            return EXIT_FAILURE;
        }
    }
    int rc = yyparse();
    finalizeTranslator("Bangalore_Boys_PA3_quads.out");
    if (yyin && yyin != stdin) {
        fclose(yyin);
    }
    return rc;
}
