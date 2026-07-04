#ifndef __AST_TYPE_H__
#define __AST_TYPE_H__

#include <stdio.h>
#include "dynamic_list.h"

struct BaseAST{
    void (*dump_koopa_text)(struct BaseAST *self, int indent, FILE *outfile);
    void (*dump)(struct BaseAST *self, int indent, FILE *outfile);
    void (*free)(struct BaseAST *self);
};

struct Stmt{
    struct BaseAST base;
    int            int_const;
};

struct Block{
    struct BaseAST base;
    dynamic_list_t  stmt;
};

struct FuncType{
    struct BaseAST base;
    char          *type;
};

struct FuncDef{
    struct BaseAST  base;
    struct FuncType *type;
    char            *ident;
    struct Block    *block;
};

struct CompUnitAST{
    struct BaseAST base;
    dynamic_list_t funcdef;
};

struct Stmt *Stmt_alloc(int int_const);
struct Block *Block_alloc(struct BaseAST *stmt);
struct FuncType *FuncType_alloc(char *type);
struct FuncDef *FuncDef_alloc(struct BaseAST *functype, char *ident, struct BaseAST *block);
struct CompUnitAST *CompUnit_alloc(struct BaseAST *funcdef);

#endif //AST_TYPE
