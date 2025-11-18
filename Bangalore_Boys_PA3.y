%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Bangalore_Boys_PA3_translator.h"

extern int yylex(void);
void yyerror(const char *s);

static void emit_params(NameList *list) {
    if (!list) return;
    for (unsigned int i = 0; i < list->count; ++i) {
        emitQuad("param", list->items[i], NULL, NULL);
    }
}

static NameList *create_name_list(const char *name) {
    NameList *list = (NameList *)calloc(1, sizeof(NameList));
    if (name) {
        strncpy(list->items[list->count++], name, MAX_NAME_LEN - 1);
    }
    return list;
}

static NameList *append_name(NameList *list, const char *name) {
    if (!list) {
        return create_name_list(name);
    }
    if (list->count < 64 && name) {
        strncpy(list->items[list->count++], name, MAX_NAME_LEN - 1);
    }
    return list;
}

static void declare_name_list(NameList *list, const char *type) {
    if (!list) return;
    for (unsigned int i = 0; i < list->count; ++i) {
        declareSymbol(list->items[i], type, false);
    }
}

static const char *ensure_place(struct Expr *expr) {
    if (!expr) return "";
    if (expr->isBool) {
        struct SymbolEntry *t = genTemp("int");
        unsigned int trueTarget = nextQuad();
        emitCopy(t->name, "1");
        unsigned int skipFalse = emitGoto(NULL);
        unsigned int falseTarget = nextQuad();
        emitCopy(t->name, "0");
        unsigned int afterFalse = nextQuad();
        backpatch(expr->truelist, trueTarget);
        backpatch(expr->falselist, falseTarget);
        backpatch(makeList(skipFalse), afterFalse);
        strncpy(expr->place, t->name, MAX_NAME_LEN - 1);
        expr->isBool = false;
        expr->truelist = expr->falselist = NULL;
    }
    return expr->place;
}

static struct Expr *make_rel_expr(struct Expr *lhs, const char *op, struct Expr *rhs) {
    struct Expr *expr = newExpr();
    const char *left = ensure_place(lhs);
    const char *right = ensure_place(rhs);
    expr->truelist = makeList(emitIfRelop(op, left, right));
    expr->falselist = makeList(emitGoto(NULL));
    expr->isBool = true;
    return expr;
}
%}

%code requires {
#include "Bangalore_Boys_PA3_translator.h"
}

%define parse.error verbose

%union {
    char *text;
    struct Expr *expr;
    struct Stmt *stmt;
    NameList *names;
    unsigned int quadIndex;
    struct List *list;
}

%token LEQ GEQ ASSIGN NEQ EQEQ
%token MUL DIVIDE PLUS MINUS LT GT EQUAL COLON LPAREN RPAREN COMMA SEMI DOT
%token PROGRAM FUNCTION VAR INTEGER STRING WHILE DO IF THEN ELSE BEGIN_KW END_KW READ PRINT
%token <text> IDENTIFIER CONSTANT STRING_LITERAL

%nonassoc LOWER_THAN_ELSE
%nonassoc ELSE

%type <expr> expression simple_expression term factor
%type <stmt> statement matched_statement unmatched_statement basic_statement compound_statement iteration_statement statement_list program
%type <names> argument_values variable_list parameter_list parameter_decl
%type <text> type
%type <quadIndex> M

%right ASSIGN
%left PLUS MINUS
%left MUL DIVIDE

%start program

%%

program:
    PROGRAM IDENTIFIER SEMI declaration_list function_declaration_list_opt compound_statement DOT
        {
            emitQuad("stop", NULL, NULL, NULL);
            $$ = $6;
        }
    ;

declaration_list:
      /* empty */
    | declaration_list VAR variable_list COLON type SEMI
        {
            declare_name_list($3, $5);
        }
    ;

function_declaration_list_opt:
      /* empty */
    | function_declaration_list
    ;

function_declaration_list:
      function_declaration SEMI
    | function_declaration_list function_declaration SEMI
    ;

function_declaration:
    function_header declaration_list compound_statement
        {
            popSymbolTable();
        }
    ;

function_header:
    FUNCTION IDENTIFIER
        {
            declareFunction($2, "func");
            struct SymbolTable *fnTable = createSymbolTable($2, currentSymbolTable());
            struct SymbolEntry *fnEntry = lookupSymbol($2);
            fnEntry->nestedTable = fnTable;
            strncpy(fnEntry->nested, fnTable->name, MAX_NAME_LEN - 1);
            pushSymbolTable(fnTable);
        }
    LPAREN parameter_list RPAREN COLON type SEMI
        { }
    ;

parameter_list:
      /* empty */
        { $$ = NULL; }
    | parameter_decl
        { $$ = $1; }
    | parameter_list SEMI parameter_decl
        { $$ = NULL; }
    ;

parameter_decl:
    variable_list COLON type
        {
            declare_name_list($1, $3);
            $$ = NULL;
        }
    ;

variable_list:
      IDENTIFIER
        { $$ = create_name_list($1); }
    | variable_list COMMA IDENTIFIER
        { $$ = append_name($1, $3); }
    ;

compound_statement:
    BEGIN_KW statement_list END_KW
        { $$ = $2; }
    ;

statement_list:
      statement
        { $$ = $1; }
    | statement_list SEMI M statement
        {
            if ($1) backpatch($1->nextlist, $3);
            $$ = $4;
        }
    | statement_list SEMI
        { $$ = $1; }
    | /* empty */
        { $$ = newStmt(); }
    ;

statement:
      matched_statement
    | unmatched_statement
    ;

matched_statement:
      basic_statement
        { $$ = $1; }
    | IF expression THEN M matched_statement ELSE M matched_statement
        {
            convertExprToBool($2);
            backpatch($2->truelist, $4);
            backpatch($2->falselist, $7);
            $$ = newStmt();
            $$->nextlist = mergeLists($5 ? $5->nextlist : NULL, $8 ? $8->nextlist : NULL);
        }
    ;

unmatched_statement:
      IF expression THEN M statement %prec LOWER_THAN_ELSE
        {
            convertExprToBool($2);
            backpatch($2->truelist, $4);
            $$ = newStmt();
            $$->nextlist = mergeLists($2->falselist, $5 ? $5->nextlist : NULL);
        }
    | IF expression THEN M matched_statement ELSE M unmatched_statement
        {
            convertExprToBool($2);
            backpatch($2->truelist, $4);
            backpatch($2->falselist, $7);
            $$ = newStmt();
            $$->nextlist = mergeLists($5 ? $5->nextlist : NULL, $8 ? $8->nextlist : NULL);
        }
    ;

basic_statement:
      IDENTIFIER ASSIGN expression
        {
            const char *place = ensure_place($3);
            declareSymbol($1, "int", false);
            emitCopy($1, place);
            $$ = newStmt();
        }
    | compound_statement
        { $$ = $1; }
    | iteration_statement
        { $$ = $1; }
    | READ IDENTIFIER
        {
            declareSymbol($2, "int", false);
            emitQuad("read", $2, NULL, NULL);
            $$ = newStmt();
        }
    | PRINT expression
        {
            const char *place = ensure_place($2);
            emitQuad("print", place, NULL, NULL);
            $$ = newStmt();
        }
    | IDENTIFIER LPAREN argument_values RPAREN
        {
            emit_params($3);
            char argCount[16];
            snprintf(argCount, sizeof(argCount), "%u", $3 ? $3->count : 0);
            emitQuad("call", $1, argCount, NULL);
            $$ = newStmt();
        }
    ;

iteration_statement:
    WHILE M expression DO M statement
        {
            convertExprToBool($3);
            backpatch($6 ? $6->nextlist : NULL, $2);
            backpatch($3->truelist, $5);
            unsigned int backIdx = emitGoto(NULL);
            backpatch(makeList(backIdx), $2);
            $$ = newStmt();
            $$->nextlist = $3->falselist;
        }
    ;

expression:
      simple_expression
        { $$ = $1; }
    | simple_expression LT simple_expression
        { $$ = make_rel_expr($1, "<", $3); }
    | simple_expression GT simple_expression
        { $$ = make_rel_expr($1, ">", $3); }
    | simple_expression LEQ simple_expression
        { $$ = make_rel_expr($1, "<=", $3); }
    | simple_expression GEQ simple_expression
        { $$ = make_rel_expr($1, ">=", $3); }
    | simple_expression EQUAL simple_expression
        { $$ = make_rel_expr($1, "=", $3); }
    | simple_expression NEQ simple_expression
        { $$ = make_rel_expr($1, "!=", $3); }
    ;

simple_expression:
      term
        { $$ = $1; }
    | simple_expression PLUS term
        {
            struct SymbolEntry *t = genTemp("int");
            emitBinary(t->name, ensure_place($1), "+", ensure_place($3));
            $$ = newExpr(); strncpy($$->place, t->name, MAX_NAME_LEN - 1);
        }
    | simple_expression MINUS term
        {
            struct SymbolEntry *t = genTemp("int");
            emitBinary(t->name, ensure_place($1), "-", ensure_place($3));
            $$ = newExpr(); strncpy($$->place, t->name, MAX_NAME_LEN - 1);
        }
    ;

term:
      factor
        { $$ = $1; }
    | term MUL factor
        {
            struct SymbolEntry *t = genTemp("int");
            emitBinary(t->name, ensure_place($1), "*", ensure_place($3));
            $$ = newExpr(); strncpy($$->place, t->name, MAX_NAME_LEN - 1);
        }
    | term DIVIDE factor
        {
            struct SymbolEntry *t = genTemp("int");
            emitBinary(t->name, ensure_place($1), "/", ensure_place($3));
            $$ = newExpr(); strncpy($$->place, t->name, MAX_NAME_LEN - 1);
        }
    ;

factor:
      IDENTIFIER
        {
            declareSymbol($1, "int", false);
            $$ = newExpr(); strncpy($$->place, $1, MAX_NAME_LEN - 1);
        }
    | CONSTANT
        {
            $$ = newExpr(); strncpy($$->place, $1, MAX_NAME_LEN - 1);
        }
    | STRING_LITERAL
        {
            $$ = newExpr(); strncpy($$->place, $1, MAX_NAME_LEN - 1);
        }
    | LPAREN expression RPAREN
        { $$ = $2; }
    | IDENTIFIER LPAREN argument_values RPAREN
        {
            emit_params($3);
            char argCount[16];
            snprintf(argCount, sizeof(argCount), "%u", $3 ? $3->count : 0);
            struct SymbolEntry *t = genTemp("int");
            emitQuad("call", $1, argCount, t->name);
            $$ = newExpr(); strncpy($$->place, t->name, MAX_NAME_LEN - 1);
        }
    ;

argument_values:
      expression
        { $$ = create_name_list(ensure_place($1)); }
    | argument_values COMMA expression
        { $$ = append_name($1, ensure_place($3)); }
    | /* empty */
        { $$ = NULL; }
    ;

M:
    /* empty */
        { $$ = nextQuad(); }
    ;

type:
      INTEGER { $$ = "int"; }
    | STRING  { $$ = "string"; }
    ;

%%

void yyerror(const char *s) {
    fprintf(stderr, "%s\n", s);
}
