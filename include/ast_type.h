#ifndef __AST_TYPE_H__
#define __AST_TYPE_H__

#include <stdio.h>
#include "dynamic_list.h"

struct BaseAST{
    int  (*dump_koopa_text)(struct BaseAST *self, FILE *outfile);
    void (*free)(struct BaseAST *self);
};

typedef enum Statement_type_enum{
    Statement_exp,
    Statement_return,
    Statement_assign,
    Statement_break,
    Statement_continue,
    Statement_if_block,
    Statement_sub_block,
    Statement_while_block,
    Statement_Variable,
}Statement_type_enum_t;

typedef enum Variable_type_enum{
    Variable_normal,           // 不带初始化的变量
    Variable_normal_with_init, // 带初始化的变量
    Variable_constant,         // 带初始化的常量（常量必须初始化，并且常量必须能在编译时被计算出来）
}Variable_type_enum_t;

struct Variable{
    struct BaseAST          base;
    Statement_type_enum_t   Statement_type;
    Variable_type_enum_t    type;
    const char              *name;
    int                     repeat;
};

struct Variable_with_init{
    struct Variable         base;
    struct Value           *init_value;
};

typedef enum Value_type_enum{
    Value_Integer,
    Value_Leftvalue,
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
    Value_op_logic_and,
    Value_op_logic_or,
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

struct Value_Leftvalue{
    struct Value     base;
    const char      *name;
    struct Variable *var;
};

struct Value_operation{
    struct Value            base;
    Value_op_type_enum_t    op_type;
    struct Value           *left;
    struct Value           *right;
};

struct Break{
    struct BaseAST          base;
    Statement_type_enum_t   Statement_type;
    struct while_block      *while_block;
};

struct Stmt{
    struct BaseAST          base;
    Statement_type_enum_t   Statement_type;
    struct Value           *use_value;
};

struct sub_block{
    struct BaseAST          base;
    Statement_type_enum_t   Statement_type;
    struct Block           *sub_block;
};

struct if_block{
    struct BaseAST          base;
    Statement_type_enum_t   Statement_type;
    struct Value           *exp;
    struct Stmt            *if_Stmt;
    struct Stmt            *else_Stmt;
};

struct while_block{
    struct BaseAST          base;
    Statement_type_enum_t   Statement_type;
    struct Value           *exp;
    struct Stmt            *while_Stmt;
    uint32_t                while_index;
};

struct assign{
    struct Stmt     base;
    struct Value  *lvalue;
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

int reduce_ast(struct BaseAST *ast);

struct Value_Integer *Value_Integer_alloc(int int_const);
struct Value_Leftvalue *Value_Leftvalue_alloc(const char *name);
struct Value_operation *Value_operation_alloc(struct BaseAST *left, struct BaseAST *right, Value_op_type_enum_t op);

struct Variable *Variable_alloc(const char *name);
struct Variable_with_init *Variable_with_init_alloc(const char *name, struct BaseAST *exp);
struct Variable_with_init *Variable_constant_alloc(const char *name, struct BaseAST *exp);

struct Stmt *Stmt_exp_alloc(struct BaseAST *value);
struct Stmt *Stmt_return_alloc(struct BaseAST *value);
struct assign *assign_alloc(struct BaseAST *lvalue, struct BaseAST *exp);
struct if_block *if_block_alloc(struct BaseAST *exp, struct BaseAST *if_Stmt);
struct if_block *if_else_block_alloc(struct BaseAST *exp, struct BaseAST *if_Stmt, struct BaseAST *else_Stmt);
struct sub_block *sub_block_alloc(struct BaseAST *sub_block);
struct while_block *while_block_alloc(struct BaseAST *exp, struct BaseAST *while_Stmt);

struct Break *Break_alloc(void);
struct Break *continue_alloc(void);

struct Block *Block_alloc(void);
int           Block_append_Decl(struct BaseAST *self, dynamic_list_t *decl_list);
int           Block_append_Stmt(struct BaseAST *self, struct BaseAST *stmt);

struct FuncType *FuncType_alloc(char *type);
struct FuncDef *FuncDef_alloc(struct BaseAST *functype, char *ident, struct BaseAST *block);
struct CompUnitAST *CompUnit_alloc(struct BaseAST *funcdef);

#endif //AST_TYPE
