#ifndef __KOOPA_SELF_H__
#define __KOOPA_SELF_H__

// 自己写的koopa ir库
#include <stdint.h>
#include "ast_type.h"

enum Koopa_type_enum{
    /// 32-bit integer.
    KOOPA_SELF_RTT_INT32,
    /// Unit (void).
    KOOPA_SELF_RTT_UNIT,
    /// Array (with base type and length).
    KOOPA_SELF_RTT_ARRAY,
    /// Pointer (with base type).
    KOOPA_SELF_RTT_POINTER,
};

struct Koopa_type{
    enum Koopa_type_enum type;
};

struct Koopa_type_array{
    enum Koopa_type_enum type;
    struct Koopa_type    *basic_type;
    uint64_t             len;
};

struct Koopa_type_point{
    enum Koopa_type_enum type;
    struct Koopa_type    *basic_type;
};

struct Koopa_Paramter{
    struct Koopa_type   *type;
    const char          *name;
    struct Koopa_Value  *value;
};

enum Koopa_Value_kind{
    /// Integer constant.
    KOOPA_SELF_RVT_INTEGER,
    /// Zero initializer.
    KOOPA_SELF_RVT_ZERO_INIT,
    /// Undefined value.
    KOOPA_SELF_RVT_UNDEF,
    /// Aggregate constant.
    KOOPA_SELF_RVT_AGGREGATE,
    /// Function argument reference.
    KOOPA_SELF_RVT_FUNC_ARG_REF,
    /// Basic block argument reference.
    KOOPA_SELF_RVT_BLOCK_ARG_REF,
    /// Local memory allocation.
    KOOPA_SELF_RVT_ALLOC,
    /// Global memory allocation.
    KOOPA_SELF_RVT_GLOBAL_ALLOC,
    /// Memory load.
    KOOPA_SELF_RVT_LOAD,
    /// Memory store.
    KOOPA_SELF_RVT_STORE,
    /// Pointer calculation.
    KOOPA_SELF_RVT_GET_PTR,
    /// Element pointer calculation.
    KOOPA_SELF_RVT_GET_ELEM_PTR,
    /// Binary operation.
    KOOPA_SELF_RVT_BINARY,
    /// Conditional branch.
    KOOPA_SELF_RVT_BRANCH,
    /// Unconditional jump.
    KOOPA_SELF_RVT_JUMP,
    /// Function call.
    KOOPA_SELF_RVT_CALL,
    /// Function return.
    KOOPA_SELF_RVT_RETURN,
};

struct Koopa_Integer{
    int32_t value;
};

struct Koopa_aggregate {
    dynamic_list_t sub_list;
};

struct Koopa_alloc{
    struct Koopa_type *type;
    int repeat;
};

struct Koopa_global_alloc{
    struct Koopa_type *type;
    struct Koopa_Value *init;
};

struct Koopa_load{
    struct Koopa_Value *src;
};

struct Koopa_store{
    struct Koopa_Value *dest;
    struct Koopa_Value *value;
    enum Koopa_Value_kind store_kind;
};

struct Koopa_getptr {
    struct Koopa_Value *src;
    struct Koopa_Value *index;
    enum Koopa_Value_kind index_kind;
};

struct Koopa_getelemptr {
    struct Koopa_Value *src;
    struct Koopa_Value *index;
    enum Koopa_Value_kind index_kind;
};

struct Koopa_Operation{
    Value_op_type_enum_t op_type;
    struct Koopa_Value *left;
    enum Koopa_Value_kind left_kind;
    struct Koopa_Value *right;
    enum Koopa_Value_kind right_kind;
};

struct Koopa_Branch{
    struct Koopa_Value       *br_value;
    struct Koopa_Basic_block *true_Basic_block;
    struct Koopa_Basic_block *false_Basic_block;
};

struct Koopa_Jump{
    struct Koopa_Basic_block *Basic_block;
};

struct Koopa_Call{
    struct Koopa_Function *call_func;
    dynamic_list_t         paramter_list;
    dynamic_list_t         paramter_kind_list;
};

struct Koopa_Return{
    struct Koopa_Value *value;
    enum Koopa_Value_kind ret_kind;
};

struct Koopa_Value{
    enum Koopa_Value_kind kind;
    const char            *name;
    union{
        struct Koopa_Integer Integer;
        struct Koopa_aggregate aggregate;
        struct Koopa_alloc alloc;
        struct Koopa_global_alloc global_alloc;
        struct Koopa_Operation Operation;
        struct Koopa_load load;
        struct Koopa_store store;
        struct Koopa_getptr getptr;
        struct Koopa_getelemptr getelemptr;
        struct Koopa_Branch branch;
        struct Koopa_Jump jump;
        struct Koopa_Call call;
        struct Koopa_Return  Return;
    }data;
};

struct Koopa_Basic_block{
    const char          *name;
    dynamic_list_t      value_dyn_list;
};

struct Koopa_Function{
    char                *name;
    struct Koopa_type   *type;
    dynamic_list_t      paramter_dyn_list;
    dynamic_list_t      block_dyn_list;
};

struct Koopa_Func_list{
    dynamic_list_t      func_dyn_list;
};

struct Koopa_Global_Values{
    dynamic_list_t      value_dyn_list;
};

struct Koopa_Program{
    struct Koopa_Global_Values global_value;
    struct Koopa_Func_list     func_list;
};

int  Koopa_self_Program_parser(struct CompUnitAST *ast, struct Koopa_Program **Programp);
void Koopa_self_Program_destory(struct Koopa_Program *Program);
void Koopa_self_Program_dump(struct Koopa_Program *Program, FILE *outfile);

#endif // KOOPA_SELF
