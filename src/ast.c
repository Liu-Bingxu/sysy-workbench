#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "util.h"
#include "ast_type.h"

static struct symbol_list symbol_list;

static int symbol_list_append_global_value(struct Variable *Variable){
    (void)Variable;
    abort();
}

static int symbol_list_append_func(struct FuncDef *funcdef){
    dyn_list_del(&symbol_list.func_value);
    dyn_list_init(&symbol_list.func_value);
    void **objp = NULL;
    dyn_list_for_each(&symbol_list.global_value, objp){
        struct Variable *Variable = (struct Variable *)(*objp);
        if(strcmp(Variable->name, funcdef->ident) == 0){
            printf("Redefinition of '%s' as different kind of symbol clang(redefinition_different_kind)", funcdef->ident);
            abort();
        }
    }
    dyn_list_for_each(&symbol_list.func_list, objp){
        struct FuncDef *FuncDef = (struct FuncDef *)(*objp);
        if(strcmp(FuncDef->ident, funcdef->ident) == 0){
            printf("Redefinition of '%s' clang(redefinition)", funcdef->ident);
            abort();
        }
    }
    dyn_list_push_double(&symbol_list.func_list, funcdef);
    return 0;
}

static int symbol_list_append_value(struct Variable *Variable){
    void **objp = NULL;
    dyn_list_for_each(&symbol_list.global_value, objp){
        struct Variable *var = (struct Variable *)(*objp);
        if(strcmp(var->name, Variable->name) == 0){
            printf("Redefinition of '%s' clang(redefinition)", Variable->name);
            abort();
        }
    }
    dyn_list_for_each(&symbol_list.func_list, objp){
        struct FuncDef *FuncDef = (struct FuncDef *)(*objp);
        if(strcmp(FuncDef->ident, Variable->name) == 0){
            printf("Redefinition of '%s' as different kind of symbol clang(redefinition_different_kind)", Variable->name);
            abort();
        }
    }
    dyn_list_for_each(&symbol_list.func_value, objp){
        struct Variable *var = (struct Variable *)(*objp);
        if(strcmp(var->name, Variable->name) == 0){
            printf("Redefinition of '%s' clang(redefinition)", Variable->name);
            abort();
        }
    }
    dyn_list_push_double(&symbol_list.func_value, Variable);
    return 0;
}

static struct Variable *symbol_list_find_Variable(const char *name){
    void **objp = NULL;
    dyn_list_for_each(&symbol_list.global_value, objp){
        struct Variable *var = (struct Variable *)(*objp);
        if(strcmp(var->name, name) == 0){
            return var;
        }
    }
    dyn_list_for_each(&symbol_list.func_value, objp){
        struct Variable *var = (struct Variable *)(*objp);
        if(strcmp(var->name, name) == 0){
            return var;
        }
    }
    return NULL;
}

static struct Value *Value_calculation(struct Value_operation *exp){
    assert(exp->left->type == Value_Integer);
    assert(exp->right->type == Value_Integer);
    struct Value_Integer *res = NULL;
    struct Value_Integer *left  = (struct Value_Integer *)exp->left;
    struct Value_Integer *right = (struct Value_Integer *)exp->right;
    switch (exp->op_type) {
        case Value_op_ne:
            res = Value_Integer_alloc(left->integer != right->integer);
            break;
        case Value_op_eq:
            res = Value_Integer_alloc(left->integer == right->integer);
            break;
        case Value_op_gt:
            res = Value_Integer_alloc(left->integer > right->integer);
            break;
        case Value_op_lt:
            res = Value_Integer_alloc(left->integer < right->integer);
            break;
        case Value_op_ge:
            res = Value_Integer_alloc(left->integer >= right->integer);
            break;
        case Value_op_le:
            res = Value_Integer_alloc(left->integer <= right->integer);
            break;
        case Value_op_add:
            res = Value_Integer_alloc(left->integer + right->integer);
            break;
        case Value_op_sub:
            res = Value_Integer_alloc(left->integer - right->integer);
            break;
        case Value_op_mul:
            res = Value_Integer_alloc(left->integer * right->integer);
            break;
        case Value_op_div:
            res = Value_Integer_alloc(left->integer / right->integer);
            break;
        case Value_op_mod:
            res = Value_Integer_alloc(left->integer % right->integer);
            break;
        case Value_op_and:
            res = Value_Integer_alloc(left->integer & right->integer);
            break;
        case Value_op_or:
            res = Value_Integer_alloc(left->integer | right->integer);
            break;
        case Value_op_xor:
            res = Value_Integer_alloc(left->integer ^ right->integer);
            break;
        case Value_op_shl:
            res = Value_Integer_alloc(left->integer << right->integer);
            break;
        case Value_op_shr:
            res = Value_Integer_alloc((int)((unsigned int)left->integer >> (unsigned int)right->integer));
            break;
        case Value_op_sar:
            res = Value_Integer_alloc(left->integer >> right->integer);
            break;
        default:
            printf("Unkown type error\n");
            abort();
    }
    if(res == NULL){
        printf("[Value_calculation]: Value_Integer_alloc error\n");
        abort();
    }
    return (struct Value *)res;
}

static struct Value *Value_dup(struct Value *value){
    struct Value *new_value = NULL;
    switch (value->type) {
        case Value_Integer:
            new_value = (struct Value *)Value_Integer_alloc(((struct Value_Integer *)value)->integer);
            if(new_value == NULL){
                printf("[Value_dup]: Value_Integer_alloc error\n");
                abort();
            }
            break;
        case Value_Leftvalue:
            new_value = (struct Value *)Value_Leftvalue_alloc(strdup(((struct Value_Leftvalue *)value)->name));
            if(new_value == NULL){
                printf("[Value_dup]: Value_Leftvalue_alloc error\n");
                abort();
            }
            break;
        case Value_operation:
            new_value = (struct Value *)Value_operation_alloc((struct BaseAST *)((struct Value_operation *)value)->left, 
                    (struct BaseAST *)((struct Value_operation *)value)->right, ((struct Value_operation *)value)->op_type);
            if(new_value == NULL){
                printf("[Value_dup]: Value_operation_alloc error\n");
                abort();
            }
            ((struct Value_operation *)new_value)->left  = Value_dup(((struct Value_operation *)new_value)->left);
            if(((struct Value_operation *)new_value)->left == NULL){
                printf("[Value_dup]: left dup error\n");
                abort();
            }
            ((struct Value_operation *)new_value)->right = Value_dup(((struct Value_operation *)new_value)->right);
            if(((struct Value_operation *)new_value)->right == NULL){
                printf("[Value_dup]: right dup error\n");
                abort();
            }
            break;
        default:
            printf("Unkown type error\n");
            abort();
    }
    return new_value;
}

static struct Value *Value_reduce(struct Value *exp){
    switch (exp->type) {
        case Value_Integer:
            return exp;
        case Value_Leftvalue:;
            struct Variable *value_int = symbol_list_find_Variable(((struct Value_Leftvalue *)exp)->name);
            if(value_int == NULL){
                printf("left value not define but use\n");
                abort();
            }
            if(value_int->type == Variable_constant){
                exp->base.free((struct BaseAST *)exp);
                return Value_dup(((struct Variable_with_init *)value_int)->init_value);
            }
            return exp;
        case Value_operation:;
            struct Value_operation *Value_operation = (struct Value_operation *)exp;
            Value_operation->left  = Value_reduce(Value_operation->left);
            Value_operation->right = Value_reduce(Value_operation->right);
            if((Value_operation->left->type == Value_Integer) && (Value_operation->right->type == Value_Integer)){
                struct Value *value = Value_calculation(Value_operation);
                if(value == NULL){
                    printf("[Value_reduce]: Value_calculation error\n");
                    abort();
                }
                Value_operation->base.base.free((struct BaseAST *)Value_operation);
                return value;
            }
            return exp;
        default:
            printf("Unkown type error\n");
            abort();
    }
}

int reduce_ast(struct BaseAST *ast){
    struct CompUnitAST *CompUnit = (struct CompUnitAST *)ast;
    dyn_list_init(&symbol_list.global_value);
    dyn_list_init(&symbol_list.func_list);
    dyn_list_init(&symbol_list.func_value);
    void **objp = NULL;
    dyn_list_for_each(&CompUnit->funcdef, objp){
        struct FuncDef *funcdef = (struct FuncDef *)(*objp);
        symbol_list_append_func(funcdef);
        void **objp2 = NULL;
        dyn_list_for_each(&funcdef->block->stmt, objp2){
            struct Stmt *Stmt = (struct Stmt *)(*objp2);
            struct Variable *Variable = (struct Variable *)(*objp2);
            switch(Variable->Statement_type){
                case Statement_Variable:
                    switch (Variable->type) {
                        case Variable_normal:
                            printf("Unsupport type error\n");
                            abort();
                        case Variable_normal_with_init:
                            printf("Unsupport type error\n");
                            abort();
                        case Variable_constant:
                            ((struct Variable_with_init *)Variable)->init_value = Value_reduce(((struct Variable_with_init *)Variable)->init_value);
                            // 常量一定可以编译期求值
                            assert(((struct Variable_with_init *)Variable)->init_value);
                            assert(((struct Variable_with_init *)Variable)->init_value->type == Value_Integer);
                            break;
                        default:
                            printf("Unsupport type error\n");
                            abort();
                    }
                    symbol_list_append_value(Variable);
                    break;
                case Statement_return:
                    Stmt->ret_value = Value_reduce(Stmt->ret_value);
                    assert(Stmt->ret_value);
                    break;
                default:
                    printf("Unsupport type error\n");
                    abort();
            }
        }
    }
    dyn_list_del(&symbol_list.global_value);
    dyn_list_del(&symbol_list.func_list);
    dyn_list_del(&symbol_list.func_value);
    return 0;
}

static int get_temp_label_num(void){
    static int num = -1;
    num++;
    return num;
}

static const char *koopa_type_str(char *type){
    if(strcmp(type, "int") == 0)
        return "i32";
    fprintf(stderr, "Unkown type: %s\n", type);
    assert(0);
    return NULL;
}

static void dump_indent(FILE *outfile, int indent){
    for(; indent > 0; indent--)
        fprintf(outfile, "    ");
}

const char *op2str(Value_op_type_enum_t op){
    #define _op2str(code) [Value_op_##code] = #code
    static const char *op2str_table[] = {
        _op2str(ne),
        _op2str(eq),
        _op2str(gt),
        _op2str(lt),
        _op2str(ge),
        _op2str(le),
        _op2str(add),
        _op2str(sub),
        _op2str(mul),
        _op2str(div),
        _op2str(mod),
        _op2str(and),
        _op2str(or),
        _op2str(xor),
        _op2str(shl),
        _op2str(shr),
        _op2str(sar),
    };
    return op2str_table[op];
}

const char *op2printop(Value_op_type_enum_t op){
    #define _op2printop(code) [Value_op_##code]
    static const char *op2printop_table[] = {
        _op2printop(ne) = "!=",
        _op2printop(eq) = "==",
        _op2printop(gt) = ">",
        _op2printop(lt) = "<",
        _op2printop(ge) = ">=",
        _op2printop(le) = "<=",
        _op2printop(add) = "+",
        _op2printop(sub) = "-",
        _op2printop(mul) = "*",
        _op2printop(div) = "/",
        _op2printop(mod) = "%",
        _op2printop(and) = "&",
        _op2printop(or)  = "|",
        _op2printop(xor) = "^",
        _op2printop(shl) = "<<",
        _op2printop(shr) = ">>",
        _op2printop(sar) = ">>>",
    };
    return op2printop_table[op];
}

static void Value_Integer_dump_koopa_text(struct BaseAST *self, int indent, FILE *outfile){
    struct Value_Integer *value = (struct Value_Integer *)self;
    if(!value->base.name){
        char *str = (char *)koopa_num2str(get_temp_label_num());
        value->base.name = koopa_copy_name(temp_symbol, str);
        free(str);
    }
    dump_indent(outfile, indent); fprintf(outfile, "%s = %d\n", value->base.name, value->integer);
}

static void Value_Integer_free(struct BaseAST *self){
    struct Value_Integer *value = (struct Value_Integer *)self;
    if(value->base.name)
        free((void *)value->base.name);
    free(value);
}

static void Value_Leftvalue_dump_koopa_text(struct BaseAST *self, int indent, FILE *outfile){
    struct Value_Leftvalue *value = (struct Value_Leftvalue *)self;
    // TODO  现在左值只有常量
    (void)value;
    (void)indent;
    (void)outfile;
}

static void Value_Leftvalue_free(struct BaseAST *self){
    struct Value_Leftvalue *value = (struct Value_Leftvalue *)self;
    free((void *)value->base.name);
    free((void *)value->name);
    free(value);
}

static void Value_operation_dump_koopa_text(struct BaseAST *self, int indent, FILE *outfile){
    struct Value_operation *value = (struct Value_operation *)self;
    if(!value->base.name){
        char *str = (char *)koopa_num2str(get_temp_label_num());
        value->base.name = koopa_copy_name(temp_symbol, str);
        free(str);
    }
    if(value->left->type != Value_Integer)
        value->left->base.dump_koopa_text((struct BaseAST *)value->left, indent, outfile);
    if(value->right->type != Value_Integer)
        value->right->base.dump_koopa_text((struct BaseAST *)value->right, indent, outfile);
    dump_indent(outfile, indent); 
    fprintf(outfile, "%s = %s ", value->base.name, op2str(value->op_type));
    if(value->left->type == Value_Integer)
        fprintf(outfile, "%d, ", ((struct Value_Integer *)value->left)->integer);
    else
        fprintf(outfile, "%s, ", value->left->name);
    if(value->right->type == Value_Integer)
        fprintf(outfile, "%d\n", ((struct Value_Integer *)value->right)->integer);
    else
        fprintf(outfile, "%s\n", value->right->name);
}

static void Value_operation_free(struct BaseAST *self){
    struct Value_operation *value = (struct Value_operation *)self;
    value->left->base.free((struct BaseAST *)value->left);
    value->right->base.free((struct BaseAST *)value->right);
    if(value->base.name)
        free((void *)value->base.name);
    free(value);
}

static void Variable_constant_dump_koopa_text(struct BaseAST *self, int indent, FILE *outfile){
    // 常量已经编译期消除了，没必要输出任何东西
    (void)self;
    (void)indent;
    (void)outfile;
}

static void Variable_constant_free(struct BaseAST *self){
    struct Variable_with_init *var = (struct Variable_with_init *)self;
    var->init_value->base.free((struct BaseAST *)var->init_value);
    free((void *)var->base.name);
    free(var);
}

static void Stmt_dump_koopa_text(struct BaseAST *self, int indent, FILE *outfile){
    struct Stmt *Stmt = (struct Stmt *)self;
    switch (Stmt->ret_value->type) {
        case Value_Integer:
            dump_indent(outfile, indent); fprintf(outfile, "ret %d\n", ((struct Value_Integer *)Stmt->ret_value)->integer);
            break;
        case Value_Leftvalue:
            dump_indent(outfile, indent); fprintf(outfile, "ret %s\n", Stmt->ret_value->name);
            break;
        case Value_operation:
            Stmt->ret_value->base.dump_koopa_text((struct BaseAST *)Stmt->ret_value, indent, outfile);
            dump_indent(outfile, indent); fprintf(outfile, "ret %s\n", Stmt->ret_value->name);
            break;
        default:
            printf("Unkown type error\n");
            abort();
            break;
    }
}

static void Stmt_free(struct BaseAST *self){
    struct Stmt *Stmt = (struct Stmt *)self;
    Stmt->ret_value->base.free((struct BaseAST *)Stmt->ret_value);
    free(Stmt);
}

static void Block_dump_koopa_text(struct BaseAST *self, int indent, FILE *outfile){
    struct Block *Block = (struct Block *)self;
    // TODO 现在认为只有一个基本块
    dump_indent(outfile, indent); fprintf(outfile, "%%entry:\n");
    void **objp = NULL;
    dyn_list_for_each(&Block->stmt, objp){
        struct Stmt *stmt = (struct Stmt *)(*objp);
        stmt->base.dump_koopa_text((struct BaseAST *)stmt, indent + 1, outfile);
    }
}

static void Block_free(struct BaseAST *self){
    struct Block *Block = (struct Block *)self;
    void **objp = NULL;
    dyn_list_for_each(&Block->stmt, objp){
        struct Stmt *stmt = (struct Stmt *)(*objp);
        stmt->base.free((struct BaseAST *)stmt);
    }
    dyn_list_del(&Block->stmt);
    free(Block);
}

static void FuncType_dump_koopa_text(struct BaseAST *self, int indent, FILE *outfile){
    (void)indent;
    struct FuncType *FuncType = (struct FuncType *)self;
    fprintf(outfile, "%s", koopa_type_str(FuncType->type));
}

static void FuncType_free(struct BaseAST *self){
    struct FuncType *FuncType = (struct FuncType *)self;
    free(FuncType->type);
    free(FuncType);
}

static void FuncDef_dump_koopa_text(struct BaseAST *self, int indent, FILE *outfile){
    struct FuncDef *FuncDef = (struct FuncDef *)self;
    dump_indent(outfile, indent); fprintf(outfile, "fun @%s(): ", FuncDef->ident);
    FuncDef->type->base.dump_koopa_text((struct BaseAST *)FuncDef->type, indent + 1, outfile);
    fprintf(outfile, "{\n");
    FuncDef->block->base.dump_koopa_text((struct BaseAST *)FuncDef->block, indent + 1, outfile);
    dump_indent(outfile, indent); fprintf(outfile, "}\n");
}

static void FuncDef_free(struct BaseAST *self){
    struct FuncDef *FuncDef = (struct FuncDef *)self;
    FuncDef->type->base.free((struct BaseAST *)FuncDef->type);
    free(FuncDef->ident);
    FuncDef->block->base.free((struct BaseAST *)FuncDef->block);
    free(FuncDef);
}

static void CompUnit_dump_koopa_text(struct BaseAST *self, int indent, FILE *outfile){
    struct CompUnitAST *CompUnitAST = (struct CompUnitAST *)self;
    void **FuncDef_objp = NULL;
    dyn_list_for_each(&CompUnitAST->funcdef, FuncDef_objp){
        struct FuncDef *funcdef = (struct FuncDef *)(*FuncDef_objp);
        funcdef->base.dump_koopa_text((struct BaseAST *)funcdef, indent, outfile);
    }
}

static void CompUnit_free(struct BaseAST *self){
    struct CompUnitAST *CompUnitAST = (struct CompUnitAST *)self;
    void **FuncDef_objp = NULL;
    dyn_list_for_each(&CompUnitAST->funcdef, FuncDef_objp){
        struct FuncDef *funcdef = (struct FuncDef *)(*FuncDef_objp);
        funcdef->base.free((struct BaseAST *)funcdef);
    }
    dyn_list_del(&CompUnitAST->funcdef);
    free(CompUnitAST);
}

struct Value_Integer *Value_Integer_alloc(int int_const){
    struct Value_Integer *Value = malloc(sizeof(struct Value_Integer));
    if(Value == NULL)
        return NULL;
    Value->base.base.dump_koopa_text = Value_Integer_dump_koopa_text;
    Value->base.base.free   = Value_Integer_free;
    Value->base.type        = Value_Integer;
    Value->base.name        = NULL;
    Value->integer          = int_const;
    return Value;
}

struct Value_Leftvalue *Value_Leftvalue_alloc(const char *name){
    struct Value_Leftvalue *Value = malloc(sizeof(struct Value_Leftvalue));
    if(Value == NULL)
        return NULL;
    Value->base.base.dump_koopa_text = Value_Leftvalue_dump_koopa_text;
    Value->base.base.free   = Value_Leftvalue_free;
    Value->base.type        = Value_Leftvalue;
    Value->base.name        = koopa_copy_name(name_symbol, name);
    Value->name             = name;
    return Value;
}

struct Value_operation *Value_operation_alloc(struct BaseAST *left, struct BaseAST *right, Value_op_type_enum_t op){
    struct Value_operation *Value = malloc(sizeof(struct Value_operation));
    if(Value == NULL)
        return NULL;
    Value->base.base.dump_koopa_text = Value_operation_dump_koopa_text;
    Value->base.base.free   = Value_operation_free;
    Value->base.type        = Value_operation;
    Value->base.name        = NULL;
    Value->left             = (struct Value *)left;
    Value->right            = (struct Value *)right;
    Value->op_type          = op;
    return Value;
}

struct Variable_with_init *Variable_constant_alloc(const char *name, struct BaseAST *exp){
    struct Variable_with_init *constant = malloc(sizeof(struct Variable_with_init));
    constant->base.base.dump_koopa_text = Variable_constant_dump_koopa_text;
    constant->base.base.free = Variable_constant_free;
    constant->base.name = name;
    constant->base.Statement_type = Statement_Variable;
    constant->base.type = Variable_constant;
    constant->init_value = (struct Value *)exp;
    return constant;
}

struct Stmt *Stmt_alloc(struct BaseAST *value){
    struct Stmt *Stmt = malloc(sizeof(struct Stmt));
    if(Stmt == NULL)
        return NULL;
    Stmt->base.dump_koopa_text = Stmt_dump_koopa_text;
    Stmt->base.free = Stmt_free;
    Stmt->ret_value = (struct Value *)value;
    Stmt->Statement_type = Statement_return;
    return Stmt;
}

struct Block *Block_alloc(void){
    struct Block *Block = malloc(sizeof(struct Block));
    if(Block == NULL)
        return NULL;
    Block->base.dump_koopa_text = Block_dump_koopa_text;
    Block->base.free = Block_free;
    dyn_list_init(&Block->stmt);
    return Block;
}

int Block_append_Decl(struct BaseAST *self, dynamic_list_t *decl_list){
    struct Block *Block = (struct Block *)self;
    void **objp = NULL;
    dyn_list_for_each(decl_list, objp){
        dyn_list_push_linear(&Block->stmt, (*objp), 1);
    }
    dyn_list_del(decl_list);
    free(decl_list);
    return 0;
}

int Block_append_Stmt(struct BaseAST *self, struct BaseAST *stmt){
    struct Block *Block = (struct Block *)self;
    dyn_list_push_linear(&Block->stmt, stmt, 1);
    return 0;
}

struct FuncType *FuncType_alloc(char *type){
    struct FuncType *FuncType = malloc(sizeof(struct FuncType));
    if(FuncType == NULL)
        return NULL;
    FuncType->base.dump_koopa_text = FuncType_dump_koopa_text;
    FuncType->base.free = FuncType_free;
    FuncType->type      = type;
    return FuncType;
}

struct FuncDef *FuncDef_alloc(struct BaseAST *functype, char *ident, struct BaseAST *block){
    struct FuncDef *FuncDef = malloc(sizeof(struct FuncDef));
    if(FuncDef == NULL)
        return NULL;
    FuncDef->base.dump_koopa_text = FuncDef_dump_koopa_text;
    FuncDef->base.free = FuncDef_free;
    FuncDef->block     = (struct Block *)block;
    FuncDef->type      = (struct FuncType *)functype;
    FuncDef->ident     = ident;
    return FuncDef;
}

struct CompUnitAST *CompUnit_alloc(struct BaseAST *funcdef){
    struct CompUnitAST *CompUnitAST = malloc(sizeof(struct CompUnitAST));
    if(CompUnitAST == NULL)
        return NULL;
    CompUnitAST->base.dump_koopa_text = CompUnit_dump_koopa_text;
    CompUnitAST->base.free = CompUnit_free;
    dyn_list_init(&CompUnitAST->funcdef);
    dyn_list_push_linear(&CompUnitAST->funcdef, funcdef, 1);
    return CompUnitAST;
}
