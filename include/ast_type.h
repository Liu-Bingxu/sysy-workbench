#ifndef __AST_TYPE_H__
#define __AST_TYPE_H__

#include <stdio.h>
#include "dynamic_list.h"

struct BaseAST{
    void (*dump_koopa_text)(struct BaseAST *self, int indent, FILE *outfile);
    void (*dump)(struct BaseAST *self, int indent, FILE *outfile);
    void (*free)(struct BaseAST *self);
};

typedef enum Value_type_enum{
    Value_Integer,
    Value_operation,
}Value_type_enum_t;

typedef enum Value_op_type_enum{
    Value_op_ne,
    Value_op_eq,
    Value_op_gt,
    Value_op_lt,
    Value_op_ge,
    Value_op_le,
    Value_op_add,
    Value_op_sub,
    Value_op_mul,
    Value_op_div,
    Value_op_mod,
    Value_op_and,
    Value_op_or,
    Value_op_xor,
    Value_op_shl,
    Value_op_shr,
    Value_op_sar,
}Value_op_type_enum_t;

struct Value{
    struct BaseAST      base;
    Value_type_enum_t   type;
    // NULL if no name 
    const char          *name;
};

struct Value_Integer{
    struct Value        base;
    int32_t             integer;
};

struct Value_operation{
    struct Value            base;
    Value_op_type_enum_t    op_type;
    struct Value           *left;
    struct Value           *right;
};

struct Stmt{
    struct BaseAST base;
    struct Value   *ret_value;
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

const char *op2str(Value_op_type_enum_t op);
const char *op2printop(Value_op_type_enum_t op);

struct Value_Integer *Value_Integer_alloc(int int_const, const char *name);
struct Value_operation *Value_operation_alloc(struct BaseAST *left, struct BaseAST *right, Value_op_type_enum_t op, const char *name);
struct Stmt *Stmt_alloc(struct BaseAST *value);
struct Block *Block_alloc(struct BaseAST *stmt);
struct FuncType *FuncType_alloc(char *type);
struct FuncDef *FuncDef_alloc(struct BaseAST *functype, char *ident, struct BaseAST *block);
struct CompUnitAST *CompUnit_alloc(struct BaseAST *funcdef);

#endif //AST_TYPE
