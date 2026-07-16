#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "util.h"
#include "ast_type.h"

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
        case Value_op_logic_and:
            res = Value_Integer_alloc(left->integer && right->integer);
            break;
        case Value_op_logic_or:
            res = Value_Integer_alloc(left->integer || right->integer);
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
        case Value_call:
        case Value_Leftvalue:
            abort();
        case Value_Integer:
            new_value = (struct Value *)Value_Integer_alloc(((struct Value_Integer *)value)->integer);
            if(new_value == NULL){
                printf("[Value_dup]: Value_Integer_alloc error\n");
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
        case Value_call:;
            void **objp = NULL;
            dyn_list_for_each(&((struct Value_call *)exp)->param_list, objp){
                struct Value *param_exp = (struct Value *)(*objp);
                param_exp = Value_reduce(param_exp);
                (*(struct Value **)objp) = param_exp;
                assert(param_exp);
            }
            ((struct Value_call *)exp)->func = symbol_list_find_func(((struct Value_call *)exp)->func_name);
            if(((struct Value_call *)exp)->func == NULL){
                printf("[%s]: symbol_list_find_func error\n", __func__);
                abort();
            }
        case Value_Integer:
            return exp;
        case Value_Leftvalue:;
            struct Variable *value_int = symbol_list_find_Variable(((struct Value_Leftvalue *)exp)->name);
            if(value_int == NULL){
                printf("left value not define but use\n");
                abort();
            }
            ((struct Value_Leftvalue *)exp)->var = value_int;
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
            else if((Value_operation->left->type == Value_Integer) && (Value_operation->op_type == Value_op_logic_and) && (((struct Value_Integer *)Value_operation->left)->integer == 0)){
                struct Value_Integer *Value_Integer = Value_Integer_alloc(0);
                Value_operation->base.base.free((struct BaseAST *)Value_operation);
                return (struct Value *)Value_Integer;
            }
            else if((Value_operation->left->type == Value_Integer) && (Value_operation->op_type == Value_op_logic_or) && (((struct Value_Integer *)Value_operation->left)->integer != 0)){
                struct Value_Integer *Value_Integer = Value_Integer_alloc(1);
                Value_operation->base.base.free((struct BaseAST *)Value_operation);
                return (struct Value *)Value_Integer;
            }
            return exp;
        default:
            printf("Unkown type error\n");
            abort();
    }
}

static int reduce_block(struct Block *block, struct while_block **pwhile_block);

static int reduce_Variable(struct Variable *Variable, int (*symbol_list_append_func)(void *data, const char *name)){
    switch (Variable->type) {
        case Variable_normal:
        case Global_Variable_normal:
            break;
        case Variable_normal_with_init:
        case Global_Variable_normal_with_init:
            ((struct Variable_with_init *)Variable)->init_value = Value_reduce(((struct Variable_with_init *)Variable)->init_value);
            assert(((struct Variable_with_init *)Variable)->init_value);
            break;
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
    Variable->repeat = symbol_list_append_func(Variable, Variable->name);
    if(Variable->repeat < 0){
        printf("[%s]: symbol_list_append_value error\n", __func__);
        abort();
    }
    return 0;
}

static int reduce_stmt(struct Stmt *Stmt, void **objp, struct while_block **pwhile_block){
    struct Break *Break = (struct Break *)Stmt;
    struct assign *assign = (struct assign *)Stmt;
    struct Variable *Variable = (struct Variable *)Stmt;
    struct if_block *if_block = (struct if_block *)Stmt;
    struct sub_block *sub_block = (struct sub_block *)Stmt;
    struct while_block *while_block = (struct while_block *)Stmt;
    int ret = 0;
    switch(Variable->Statement_type){
        case Statement_break:;
        case Statement_continue:;
            Break->while_block = (*pwhile_block);
            break;
        case Statement_while_block:;
            while_block->exp = Value_reduce(while_block->exp);
            assert(while_block->exp);
            struct while_block *temp_while_block = (*pwhile_block);
            (*pwhile_block) = while_block;
            if(while_block->while_Stmt)
                reduce_stmt(while_block->while_Stmt, (void **)&while_block->while_Stmt, pwhile_block);
            (*pwhile_block) = temp_while_block;
            break;
        case Statement_if_block:;
            if_block->exp = Value_reduce(if_block->exp);
            assert(if_block->exp);
            if(if_block->if_Stmt)
                reduce_stmt(if_block->if_Stmt, (void **)&if_block->if_Stmt, pwhile_block);
            if(if_block->else_Stmt)
                reduce_stmt(if_block->else_Stmt, (void **)&if_block->else_Stmt, pwhile_block);
            break;
        case Statement_sub_block:;
            ret = symbol_list_append_sub_block();
            if(ret != 0){
                printf("[%s]: symbol_list_append_sub_block error\n", __func__);
                abort();
            }
            ret = reduce_block(sub_block->sub_block, pwhile_block);
            if(ret != 0){
                printf("[%s]: reduce_block error\n", __func__);
                abort();
            }
            ret = symbol_list_del_sub_block();
            if(ret != 0){
                printf("[%s]: symbol_list_del_sub_block error\n", __func__);
                abort();
            }
            break;
        case Statement_Variable:
            ret = reduce_Variable(Variable, symbol_list_append_value);
            if(ret != 0){
                printf("[%s]: reduce_Variable error\n", __func__);
                abort();
            }
            break;
        case Statement_exp:
            Stmt->use_value = Value_reduce(Stmt->use_value);
            assert(Stmt->use_value);
            if(Stmt->use_value->type == Value_Integer){
                struct Variable_with_init *constant = Variable_constant_alloc(NULL, (struct BaseAST *)Stmt->use_value);
                free(Stmt);
                *objp = constant;
            }
            break;
        case Statement_assign:
            assign->lvalue = Value_reduce(assign->lvalue);
            assert(assign->lvalue->type == Value_Leftvalue);
        case Statement_return:
            if(Stmt->use_value){
                Stmt->use_value = Value_reduce(Stmt->use_value);
                assert(Stmt->use_value);
            }
            break;
        default:
            printf("Unsupport type error\n");
            abort();
    }
    return 0;
}

static int reduce_block(struct Block *block, struct while_block **pwhile_block){
    void **objp = NULL;
    dyn_list_for_each(&block->stmt, objp){
        struct Stmt *Stmt = (struct Stmt *)(*objp);
        int ret = reduce_stmt(Stmt, objp, pwhile_block);
        if(ret != 0){
            printf("[%s]: reduce_block error\n", __func__);
            abort();
        }
    }
    return 0;
}

static int reduce_funcdef(struct FuncDef *funcdef){
    int ret = symbol_list_append_func(funcdef, funcdef->name);
    if(ret != 0){
        printf("[%s]: symbol_list_append_func error\n", __func__);
        abort();
    }
    void **objp = NULL;
    dyn_list_for_each(&funcdef->parameter, objp){
        struct parameter *parameter = (struct parameter *)(*objp);
        struct Value_Leftvalue *lvalue = Value_Leftvalue_alloc(strdup(parameter->name));
        parameter->var = (struct Variable *)Variable_with_init_alloc(strdup(parameter->name), (struct BaseAST *)lvalue);
        parameter->var->repeat = symbol_list_append_value(parameter->var, parameter->name);
        if(parameter->var->repeat < 0){
            printf("[%s]: symbol_list_append_value error\n", __func__);
            abort();
        }
        lvalue->var = parameter->var;
    }
    if(!funcdef->block)
        return 0;
    struct while_block *while_block = NULL;
    return reduce_block(funcdef->block, &while_block);
}

int append_lib_func(struct BaseAST *CompUnit){
    int ret = CompUnit_append_func(CompUnit, (struct BaseAST *)FuncDef_alloc((struct BaseAST *)FuncType_i32_alloc(), 
                                strdup("getint"), NULL, NULL));
    assert(!ret);
    ret = CompUnit_append_func(CompUnit, (struct BaseAST *)FuncDef_alloc((struct BaseAST *)FuncType_i32_alloc(), 
                                strdup("getch"), NULL, NULL));
    assert(!ret);
    dynamic_list_t *getarray_param_list = malloc(sizeof(dynamic_list_t));
    if(getarray_param_list == NULL){
        printf("[%s]: malloc error\n", __func__);
        abort();
    }
    dyn_list_init(getarray_param_list);
    dyn_list_push_linear(getarray_param_list, parameter_alloc((struct BaseAST *)FuncType_point_alloc((struct BaseAST *)FuncType_i32_alloc()), strdup("a")), 1);
    ret = CompUnit_append_func(CompUnit, (struct BaseAST *)FuncDef_alloc((struct BaseAST *)FuncType_i32_alloc(), 
                                strdup("getarray"), getarray_param_list, NULL));
    assert(!ret);
    dynamic_list_t *putint_param_list = malloc(sizeof(dynamic_list_t));
    if(putint_param_list == NULL){
        printf("[%s]: malloc error\n", __func__);
        abort();
    }
    dyn_list_init(putint_param_list);
    dyn_list_push_linear(putint_param_list, parameter_alloc((struct BaseAST *)FuncType_i32_alloc(), strdup("a")), 1);
    ret = CompUnit_append_func(CompUnit, (struct BaseAST *)FuncDef_alloc((struct BaseAST *)FuncType_void_alloc(), 
                                strdup("putint"), putint_param_list, NULL));
    assert(!ret);
    dynamic_list_t *putch_param_list = malloc(sizeof(dynamic_list_t));
    if(putch_param_list == NULL){
        printf("[%s]: malloc error\n", __func__);
        abort();
    }
    dyn_list_init(putch_param_list);
    dyn_list_push_linear(putch_param_list, parameter_alloc((struct BaseAST *)FuncType_i32_alloc(), strdup("a")), 1);
    ret = CompUnit_append_func(CompUnit, (struct BaseAST *)FuncDef_alloc((struct BaseAST *)FuncType_void_alloc(), 
                                strdup("putch"), putch_param_list, NULL));
    assert(!ret);
    dynamic_list_t *putarray_param_list = malloc(sizeof(dynamic_list_t));
    if(putarray_param_list == NULL){
        printf("[%s]: malloc error\n", __func__);
        abort();
    }
    dyn_list_init(putarray_param_list);
    dyn_list_push_linear(putarray_param_list, parameter_alloc((struct BaseAST *)FuncType_i32_alloc(), strdup("n")), 1);
    dyn_list_push_linear(putarray_param_list, parameter_alloc((struct BaseAST *)FuncType_point_alloc((struct BaseAST *)FuncType_i32_alloc()), strdup("a")), 1);
    ret = CompUnit_append_func(CompUnit, (struct BaseAST *)FuncDef_alloc((struct BaseAST *)FuncType_void_alloc(), 
                                strdup("putarray"), putarray_param_list, NULL));
    assert(!ret);
    ret = CompUnit_append_func(CompUnit, (struct BaseAST *)FuncDef_alloc((struct BaseAST *)FuncType_void_alloc(), 
                                strdup("starttime"), NULL, NULL));
    assert(!ret);
    ret = CompUnit_append_func(CompUnit, (struct BaseAST *)FuncDef_alloc((struct BaseAST *)FuncType_void_alloc(), 
                                strdup("stoptime"), NULL, NULL));
    assert(!ret);
    return 0;
}

int reduce_ast(struct BaseAST *ast){
    struct CompUnitAST *CompUnit = (struct CompUnitAST *)ast;
    symbol_list_init();
    void **objp = NULL;
    dyn_list_for_each(&CompUnit->global_value, objp){
        struct Variable *global_var = (struct Variable *)(*objp);
        switch (global_var->type) {
            case Variable_normal:
                global_var->type = Global_Variable_normal;
                break;
            case Variable_normal_with_init:
                global_var->type = Global_Variable_normal_with_init;
            case Variable_constant:
                break;
            case Global_Variable_normal:
            case Global_Variable_normal_with_init:
            default:
                printf("[%s]: Unexpert type error: %d\n", __func__, global_var->type);
                abort();
        }
        int ret = reduce_Variable(global_var, symbol_list_append_global_value);
        if(ret != 0){
            printf("[%s]: reduce global Variable error\n", __func__);
            abort();
        }
    }
    dyn_list_for_each(&CompUnit->funcdef, objp){
        struct FuncDef *funcdef = (struct FuncDef *)(*objp);
        int ret = reduce_funcdef(funcdef);
        if(ret != 0){
            printf("[%s]: symbol_list_append_func error\n", __func__);
            abort();
        }
    }
    symbol_list_del();
    return 0;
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

static int Value_call_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct Value_call *value = (struct Value_call *)self;
    assert(value->func->parameter.len == value->param_list.len);
    void **objp = NULL;
    dyn_list_for_each(&value->param_list, objp){
        struct Value *param_value = (struct Value *)(*objp);
        if(param_value->type != Value_Integer){
            int ret = param_value->base.dump_koopa_text((struct BaseAST *)param_value, outfile);
            if(ret != 0){
                printf("[%s]: param_value->base.dump_koopa_text error\n", __func__);
                abort();
            }
        }
    }
    dump_indent(outfile, 2); 
    if((value->func->type->type != type_void) && (!value->base.name)){
        value->base.name = get_temp_name();
        fprintf(outfile, "%s = ", value->base.name);
    }
    fprintf(outfile, "call @%s(", value->func_name);
    int dot_cnt = 0;
    dyn_list_for_each(&value->param_list, objp){
        struct Value *param_value = (struct Value *)(*objp);
        if(dot_cnt != 0)
            fprintf(outfile, ", ");
        if(param_value->type != Value_Integer)
            fprintf(outfile, "%s", param_value->name);
        else
            fprintf(outfile, "%d", ((struct Value_Integer *)param_value)->integer);
        dot_cnt++;
    }
    fprintf(outfile, ")\n");
    return 0;
}

static void Value_call_free(struct BaseAST *self){
    struct Value_call *value = (struct Value_call *)self;
    if(value->base.name)
        free((void *)value->base.name);
    free((void *)value->func_name);
    void **objp = NULL;
    dyn_list_for_each(&value->param_list, objp){
        struct Value *param_value = (struct Value *)(*objp);
        param_value->base.free((struct BaseAST *)param_value);
    }
    dyn_list_del(&value->param_list);
    free(value);
}

static int Value_Integer_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct Value_Integer *value = (struct Value_Integer *)self;
    if(!value->base.name){
        value->base.name = get_temp_name();
    }
    dump_indent(outfile, 2); fprintf(outfile, "%s = %d\n", value->base.name, value->integer);
    abort();
}

static void Value_Integer_free(struct BaseAST *self){
    struct Value_Integer *value = (struct Value_Integer *)self;
    if(value->base.name)
        free((void *)value->base.name);
    free(value);
}

static int Value_Leftvalue_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct Value_Leftvalue *value = (struct Value_Leftvalue *)self;
    free((void *)value->base.name);
    value->base.name = get_temp_name();
    dump_indent(outfile, 2); fprintf(outfile, "%s = load @%s_%d\n", value->base.name, value->name, value->var->repeat);
    return 0;
}

static void Value_Leftvalue_free(struct BaseAST *self){
    struct Value_Leftvalue *value = (struct Value_Leftvalue *)self;
    free((void *)value->base.name);
    free((void *)value->name);
    free(value);
}

static int Value_logic_operation_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct Value_operation *value = (struct Value_operation *)self;
    uint8_t and_left_ne_0 = ((value->left->type == Value_Integer) && (value->op_type == Value_op_logic_and) && (((struct Value_Integer *)value->left)->integer != 0));
    uint8_t  or_left_eq_0 = ((value->left->type == Value_Integer) && (value->op_type == Value_op_logic_or)  && (((struct Value_Integer *)value->left)->integer == 0));
    if(and_left_ne_0 || or_left_eq_0){
        value->right->base.dump_koopa_text((struct BaseAST *)value->right, outfile);
        dump_indent(outfile, 2);
        fprintf(outfile, "%s = ne %s, 0\n", value->base.name, value->right->name);
        return 0;
    }
    uint32_t logic_index = 0;
    if(value->op_type == Value_op_logic_and)
        logic_index = get_and_index();
    else
        logic_index = get_or_index();
    value->left->base.dump_koopa_text((struct BaseAST *)value->left, outfile);
    dump_indent(outfile, 2);
    if(value->op_type == Value_op_logic_and){
        fprintf(outfile, "%%logic_and_result_%d = alloc i32\n", logic_index);
        dump_indent(outfile, 2);
        fprintf(outfile, "store 0, %%logic_and_result_%d\n", logic_index);
        dump_indent(outfile, 2);
        fprintf(outfile, "br %s, %%logic_and_%d, %%logic_and_end_%d\n", value->left->name, logic_index, logic_index);
        dump_indent(outfile, 1);
        fprintf(outfile, "%%logic_and_%d:\n", logic_index);
    }
    else{
        fprintf(outfile, "%%logic_or_result_%d = alloc i32\n", logic_index);
        dump_indent(outfile, 2);
        fprintf(outfile, "store 1, %%logic_or_result_%d\n", logic_index);
        dump_indent(outfile, 2);
        fprintf(outfile, "br %s, %%logic_or_end_%d, %%logic_or_%d\n", value->left->name, logic_index, logic_index);
        dump_indent(outfile, 1);
        fprintf(outfile, "%%logic_or_%d:\n", logic_index);
    }
    if(value->right->type != Value_Integer){
        const char *name = get_temp_name();
        value->right->base.dump_koopa_text((struct BaseAST *)value->right, outfile);
        dump_indent(outfile, 2);
        fprintf(outfile, "%s = ne %s, 0\n", name, value->right->name);
        dump_indent(outfile, 2);
        if(value->op_type == Value_op_logic_and)
            fprintf(outfile, "store %s, %%logic_and_result_%d\n", name, logic_index);
        else
            fprintf(outfile, "store %s, %%logic_or_result_%d\n", name, logic_index);
        free((void *)name);
    }else{
        dump_indent(outfile, 2);
        if(((struct Value_Integer *)value->right)->integer)
            fprintf(outfile, "store 1, %%logic_and_result_%d\n", logic_index);
        else
            fprintf(outfile, "store 0, %%logic_or_result_%d\n", logic_index);
    }
    dump_indent(outfile, 2);
    if(value->op_type == Value_op_logic_and)
        fprintf(outfile, "jump %%logic_and_end_%d\n", logic_index);
    else
        fprintf(outfile, "jump %%logic_or_end_%d\n", logic_index);
    dump_indent(outfile, 1);
    if(value->op_type == Value_op_logic_and)
        fprintf(outfile, "%%logic_and_end_%d:\n", logic_index);
    else
        fprintf(outfile, "%%logic_or_end_%d:\n", logic_index);
    dump_indent(outfile, 2);
    if(value->op_type == Value_op_logic_and)
        fprintf(outfile, "%s = load %%logic_and_result_%d\n", value->base.name, logic_index);
    else
        fprintf(outfile, "%s = load %%logic_or_result_%d\n", value->base.name, logic_index);
    return 0;
}

static int Value_operation_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct Value_operation *value = (struct Value_operation *)self;
    if(!value->base.name){
        value->base.name = get_temp_name();
    }
    if((value->op_type == Value_op_logic_and) || (value->op_type == Value_op_logic_or))
        return Value_logic_operation_dump_koopa_text(self, outfile);
    if(value->left->type != Value_Integer)
        value->left->base.dump_koopa_text((struct BaseAST *)value->left, outfile);
    if(value->right->type != Value_Integer)
        value->right->base.dump_koopa_text((struct BaseAST *)value->right, outfile);
    dump_indent(outfile, 2);
    fprintf(outfile, "%s = %s ", value->base.name, op2str(value->op_type));
    switch (value->left->type) {
        case Value_Integer:
            fprintf(outfile, "%d, ", ((struct Value_Integer *)value->left)->integer);
            break;
        case Value_call:
        case Value_Leftvalue:
        case Value_operation:
            fprintf(outfile, "%s, ", value->left->name);
            break;
        default:
            printf("Unkown type error\n");
            abort();
    }
    switch (value->right->type) {
        case Value_Integer:
            fprintf(outfile, "%d\n", ((struct Value_Integer *)value->right)->integer);
            break;
        case Value_call:
        case Value_Leftvalue:
        case Value_operation:
            fprintf(outfile, "%s\n", value->right->name);
            break;
        default:
            printf("Unkown type error\n");
            abort();
    }
    return 0;
}

static void Value_operation_free(struct BaseAST *self){
    struct Value_operation *value = (struct Value_operation *)self;
    value->left->base.free((struct BaseAST *)value->left);
    value->right->base.free((struct BaseAST *)value->right);
    if(value->base.name)
        free((void *)value->base.name);
    free(value);
}

static int Variable_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct Variable *var = (struct Variable *)self;
    if(var->type == Variable_normal){
        dump_indent(outfile, 2); fprintf(outfile, "@%s_%d = alloc i32\n", var->name, var->repeat);
    }else{
        fprintf(outfile, "global @%s_%d = alloc i32, zeroinit\n", var->name, var->repeat);
        assert(var->repeat == 0);
    }
    return 0;
}

static void Variable_free(struct BaseAST *self){
    struct Variable *var = (struct Variable *)self;
    free((void *)var->name);
    free(var);
}

static int Variable_with_init_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct Variable_with_init *var = (struct Variable_with_init *)self;
    assert(var->base.type != Variable_constant);
    if(var->base.type == Global_Variable_normal_with_init){
        assert(var->init_value->type == Value_Integer);
        fprintf(outfile, "global @%s_%d = alloc i32, %d\n", var->base.name, var->base.repeat, ((struct Value_Integer *)var->init_value)->integer);
        assert(var->base.repeat == 0);
        return 0;
    }
    dump_indent(outfile, 2); fprintf(outfile, "@%s_%d = alloc i32\n", var->base.name, var->base.repeat);
    const char *name = NULL;
    switch (var->init_value->type) {
        case Value_Integer:
            dump_indent(outfile, 2); fprintf(outfile, "store %d, @%s_%d\n", 
                    ((struct Value_Integer *)var->init_value)->integer, var->base.name, var->base.repeat);
            break;
        case Value_Leftvalue:
            name = get_temp_name();
            dump_indent(outfile, 2); fprintf(outfile, "%s = load %s_%d\n", name, var->init_value->name, 
                                                ((struct Value_Leftvalue *)var->init_value)->var->repeat);
            dump_indent(outfile, 2); fprintf(outfile, "store %s, @%s_%d\n", name, var->base.name, var->base.repeat);
            free((void *)name);
            break;
        case Value_call:
        case Value_operation:
            var->init_value->base.dump_koopa_text((struct BaseAST *)var->init_value, outfile);
            dump_indent(outfile, 2); fprintf(outfile, "store %s, @%s_%d\n", var->init_value->name, var->base.name, var->base.repeat);
            break;
        default:
            printf("Unkown type error\n");
            abort();
            break;
    }
    return 0;
}

static int Variable_constant_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    // 常量已经编译期消除了，没必要输出任何东西
    (void)self;
    (void)outfile;
    return 0;
}

static void Variable_constant_free(struct BaseAST *self){
    struct Variable_with_init *var = (struct Variable_with_init *)self;
    var->init_value->base.free((struct BaseAST *)var->init_value);
    free((void *)var->base.name);
    free(var);
}

static int Stmt_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct Stmt *Stmt = (struct Stmt *)self;
    if(Stmt->Statement_type == Statement_exp){
        Stmt->use_value->base.dump_koopa_text((struct BaseAST *)Stmt->use_value, outfile);
        return 0;
    }
    if(Stmt->use_value == NULL){
        dump_indent(outfile, 2); fprintf(outfile, "ret\n");
        return 1;
    }
    switch (Stmt->use_value->type) {
        case Value_Integer:
            dump_indent(outfile, 2); fprintf(outfile, "ret %d\n", ((struct Value_Integer *)Stmt->use_value)->integer);
            break;
        case Value_call:
        case Value_Leftvalue:
        case Value_operation:
            Stmt->use_value->base.dump_koopa_text((struct BaseAST *)Stmt->use_value, outfile);
            dump_indent(outfile, 2); fprintf(outfile, "ret %s\n", Stmt->use_value->name);
            break;
        default:
            printf("Unkown type error\n");
            abort();
            break;
    }
    return 1;
}

static void Stmt_free(struct BaseAST *self){
    struct Stmt *Stmt = (struct Stmt *)self;
    Stmt->use_value->base.free((struct BaseAST *)Stmt->use_value);
    free(Stmt);
}

static int assign_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct assign *assign = (struct assign *)self;
    assert(assign->lvalue->type == Value_Leftvalue);
    switch (assign->base.use_value->type) {
        case Value_Integer:
            dump_indent(outfile, 2); fprintf(outfile, "store %d, %s_%d\n", 
                        ((struct Value_Integer *)assign->base.use_value)->integer, assign->lvalue->name, 
                        ((struct Value_Leftvalue *)assign->lvalue)->var->repeat);
            break;
        case Value_call:
        case Value_Leftvalue:
        case Value_operation:
            assign->base.use_value->base.dump_koopa_text((struct BaseAST *)assign->base.use_value, outfile);
            dump_indent(outfile, 2); fprintf(outfile, "store %s, %s_%d\n", assign->base.use_value->name, assign->lvalue->name, 
                        ((struct Value_Leftvalue *)assign->lvalue)->var->repeat);
            break;
        default:
            printf("Unkown type error\n");
            abort();
            break;
    }
    return 0;
}

static void assign_free(struct BaseAST *self){
    struct assign *assign = (struct assign *)self;
    assign->base.use_value->base.free((struct BaseAST *)assign->base.use_value);
    assign->lvalue->base.free((struct BaseAST *)assign->lvalue);
    free(assign);
}

static int if_block_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct if_block *if_block = (struct if_block *)self;
    if((if_block->if_Stmt == NULL) && (if_block->else_Stmt == NULL)){
        if(if_block->exp->type != Value_Integer){
            int ret = if_block->exp->base.dump_koopa_text((struct BaseAST *)if_block->exp, outfile);
            if(ret != 0){
                printf("[%s]: if_block->exp->base.dump_koopa_text\n", __func__);
                abort();
            }
        }
        return 0;
    }
    if((if_block->exp->type == Value_Integer) && (((struct Value_Integer *)if_block->exp)->integer) && (if_block->if_Stmt)){
        int ret = if_block->if_Stmt->base.dump_koopa_text((struct BaseAST *)if_block->if_Stmt, outfile);
        if(ret < 0){
            printf("[%s]: if_block->if_Stmt->base.dump_koopa_text\n", __func__);
            abort();
        }
        return ret;
    }else if((if_block->exp->type == Value_Integer) && (((struct Value_Integer *)if_block->exp)->integer)){
        return 0;
    }else if((if_block->exp->type == Value_Integer) && (if_block->else_Stmt)){
        int ret = if_block->else_Stmt->base.dump_koopa_text((struct BaseAST *)if_block->else_Stmt, outfile);
        if(ret < 0){
            printf("[%s]: if_block->if_Stmt->base.dump_koopa_text\n", __func__);
            abort();
        }
        return ret;
    }else if(if_block->exp->type == Value_Integer){
        return 0;
    }
    int ret = if_block->exp->base.dump_koopa_text((struct BaseAST *)if_block->exp, outfile);
    if(ret != 0){
        printf("[%s]: if_block->exp->base.dump_koopa_text\n", __func__);
        abort();
    }
    uint32_t if_index = get_if_index();
    dump_indent(outfile, 2);
    if((if_block->if_Stmt != NULL) && (if_block->else_Stmt != NULL))
        fprintf(outfile, "br %s, %%if_then_%u, %%if_else_%u\n", if_block->exp->name, if_index, if_index);
    else if(if_block->if_Stmt != NULL)
        fprintf(outfile, "br %s, %%if_then_%u, %%if_end_%u\n", if_block->exp->name, if_index, if_index);
    else
        fprintf(outfile, "br %s, %%if_end_%u, %%if_else_%u\n", if_block->exp->name, if_index, if_index);
    if(if_block->if_Stmt != NULL){
        dump_indent(outfile, 1); fprintf(outfile, "%%if_then_%u:\n", if_index);
        ret =if_block->if_Stmt->base.dump_koopa_text((struct BaseAST *)if_block->if_Stmt, outfile);
        if(ret < 0){
            printf("[%s]: if_block->if_Stmt->base.dump_koopa_text\n", __func__);
            abort();
        }
        if(ret == 0){
            dump_indent(outfile, 2); fprintf(outfile, "jump %%if_end_%u\n", if_index);
        }
    }
    if(if_block->else_Stmt != NULL){
        dump_indent(outfile, 1); fprintf(outfile, "%%if_else_%u:\n", if_index);
        ret =if_block->else_Stmt->base.dump_koopa_text((struct BaseAST *)if_block->else_Stmt, outfile);
        if(ret < 0){
            printf("[%s]: if_block->else_Stmt->base.dump_koopa_text\n", __func__);
            abort();
        }
        if(ret == 0){
            dump_indent(outfile, 2); fprintf(outfile, "jump %%if_end_%u\n", if_index);
        }
    }
    dump_indent(outfile, 1); fprintf(outfile, "%%if_end_%u:\n", if_index);
    return 0;
}

static void if_block_free(struct BaseAST *self){
    struct if_block *if_block = (struct if_block *)self;
    if_block->exp->base.free((struct BaseAST *)if_block->exp);
    if(if_block->if_Stmt)
        if_block->if_Stmt->base.free((struct BaseAST *)if_block->if_Stmt);
    if(if_block->else_Stmt)
        if_block->else_Stmt->base.free((struct BaseAST *)if_block->else_Stmt);
    free(if_block);
}

static int while_block_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct while_block *while_block = (struct while_block *)self;
    if((while_block->exp->type == Value_Integer) && (((struct Value_Integer *)while_block->exp)->integer)){
        uint32_t while_index = get_while_index();
        while_block->while_index = while_index;
        dump_indent(outfile, 2); fprintf(outfile, "jump %%while_loop_%u\n", while_index);
        dump_indent(outfile, 1); fprintf(outfile, "%%while_loop_%u:\n", while_index);
        if(while_block->while_Stmt){
            int ret = while_block->while_Stmt->base.dump_koopa_text((struct BaseAST *)while_block->while_Stmt, outfile);
            if(ret < 0){
                printf("[%s]: while_block->while_Stmt->base.dump_koopa_text\n", __func__);
                abort();
            }
            if(ret == 0){
                dump_indent(outfile, 2); fprintf(outfile, "jump %%while_loop_%u\n", while_index);
            }
        }else{
            dump_indent(outfile, 2); fprintf(outfile, "jump %%while_loop_%u\n", while_index);
        }
        dump_indent(outfile, 1); fprintf(outfile, "%%while_end_%u:\n", while_index);
        return 0;
    }else if(while_block->exp->type == Value_Integer){
        return 0;
    }
    uint32_t while_index = get_while_index();
    while_block->while_index = while_index;
    dump_indent(outfile, 2); fprintf(outfile, "jump %%while_entry_%u\n", while_index);
    dump_indent(outfile, 1); fprintf(outfile, "%%while_entry_%u:\n", while_index);
    int ret = while_block->exp->base.dump_koopa_text((struct BaseAST *)while_block->exp, outfile);
    if(ret != 0){
        printf("[%s]: while_block->exp->base.dump_koopa_text\n", __func__);
        abort();
    }
    dump_indent(outfile, 2); fprintf(outfile, "br %s, %%while_body_%u, %%while_end_%u\n", while_block->exp->name, while_index, while_index);
    dump_indent(outfile, 1); fprintf(outfile, "%%while_body_%u:\n", while_index);
    if(while_block->while_Stmt != NULL){
        ret = while_block->while_Stmt->base.dump_koopa_text((struct BaseAST *)while_block->while_Stmt, outfile);
        if(ret < 0){
            printf("[%s]: while_block->while_Stmt->base.dump_koopa_text\n", __func__);
            abort();
        }
        if(ret == 0){
            dump_indent(outfile, 2); fprintf(outfile, "jump %%while_entry_%u\n", while_index);
        }
    }else{
        dump_indent(outfile, 2); fprintf(outfile, "jump %%while_entry_%u\n", while_index);
    }
    dump_indent(outfile, 1); fprintf(outfile, "%%while_end_%u:\n", while_index);
    return 0;
}

static void while_block_free(struct BaseAST *self){
    struct while_block *while_block = (struct while_block *)self;
    while_block->exp->base.free((struct BaseAST *)while_block->exp);
    if(while_block->while_Stmt)
        while_block->while_Stmt->base.free((struct BaseAST *)while_block->while_Stmt);
    free(while_block);
}

static int Break_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct Break *Break = (struct Break *)self;
    assert(Break->while_block);
    dump_indent(outfile, 2); fprintf(outfile, "jump %%while_end_%u\n", Break->while_block->while_index);
    return 1;
}

static void Break_free(struct BaseAST *self){
    struct Break *Break = (struct Break *)self;
    free(Break);
}

static int continue_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct Break *continue_Stmt = (struct Break *)self;
    assert(continue_Stmt->while_block);
    dump_indent(outfile, 2); fprintf(outfile, "jump %%while_entry_%u\n", continue_Stmt->while_block->while_index);
    return 1;
}

static int sub_block_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct sub_block *sub_block = (struct sub_block *)self;
    void **objp = NULL;
    dyn_list_for_each(&sub_block->sub_block->stmt, objp){
        struct Stmt *stmt = (struct Stmt *)(*objp);
        int ret = stmt->base.dump_koopa_text((struct BaseAST *)stmt, outfile);
        if(ret < 0){
            printf("[%s]: stmt->base.dump_koopa_text\n", __func__);
            abort();
        }
        if(ret != 0)
            return ret;
    }
    return 0;
}

static int Block_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct Block *Block = (struct Block *)self;
    void **objp = NULL;
    dyn_list_for_each(&Block->stmt, objp){
        struct Stmt *stmt = (struct Stmt *)(*objp);
        int ret = stmt->base.dump_koopa_text((struct BaseAST *)stmt, outfile);
        if(ret < 0){
            printf("[%s]: stmt->base.dump_koopa_text\n", __func__);
            abort();
        }
        if(ret != 0)
            return ret;
    }
    return 0;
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

static int FuncType_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct FuncType *FuncType = (struct FuncType *)self;
    if(FuncType->type == type_i32)
        fprintf(outfile, "i32");
    else
        abort();
    return 0;
}

static void FuncType_free(struct BaseAST *self){
    struct FuncType *FuncType = (struct FuncType *)self;
    free(FuncType);
}

static int FuncType_point_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct FuncType *FuncType = (struct FuncType *)self;
    assert(FuncType->type == type_point);
    fprintf(outfile, "*");
    FuncType->data.point.sub_type->base.dump_koopa_text((struct BaseAST *)FuncType->data.point.sub_type, outfile);
    return 0;
}

static void FuncType_point_free(struct BaseAST *self){
    struct FuncType *FuncType = (struct FuncType *)self;
    FuncType->data.point.sub_type->base.free((struct BaseAST *)FuncType->data.point.sub_type);
    free(FuncType);
}

static int parameter_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct parameter *parameter = (struct parameter *)self;
    fprintf(outfile, "@%s: ", parameter->name);
    int ret = parameter->type->base.dump_koopa_text((struct BaseAST *)parameter->type, outfile);
    if(ret != 0){
        printf("[%s]: parameter->type->base.dump_koopa_text\n", __func__);
        abort();
    }
    return 0;
}

static void parameter_free(struct BaseAST *self){
    struct parameter *parameter = (struct parameter *)self;
    parameter->type->base.free((struct BaseAST *)parameter->type);
    parameter->var->base.free((struct BaseAST *)parameter->var);
    free(parameter->name);
    free(parameter);
}

static int FuncDef_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct FuncDef *FuncDef = (struct FuncDef *)self;
    temp_index_clear();
    if(!FuncDef->block)
        fprintf(outfile, "decl @%s(", FuncDef->name);
    else
        fprintf(outfile, "fun @%s(", FuncDef->name);
    void **objp = NULL;
    int dot_cnt = 0;
    dyn_list_for_each(&FuncDef->parameter, objp){
        struct parameter *param = (struct parameter *)(*objp);
        if(dot_cnt != 0)
            fprintf(outfile, ", ");
        int ret = 0;
        if(FuncDef->block)
            param->base.dump_koopa_text((struct BaseAST *)param, outfile);
        else
            param->type->base.dump_koopa_text((struct BaseAST *)param->type, outfile);
        if(ret != 0){
            printf("[%s]: FuncDef->parameter->base.dump_koopa_text\n", __func__);
            abort();
        }
        dot_cnt++;
    }
    fprintf(outfile, ")");
    if(FuncDef->type->type != type_void){
        fprintf(outfile, ": ");
        int ret = FuncDef->type->base.dump_koopa_text((struct BaseAST *)FuncDef->type, outfile);
        if(ret != 0){
            printf("[%s]: FuncDef->type->base.dump_koopa_text\n", __func__);
            abort();
        }
    }
    if(!FuncDef->block){
        fprintf(outfile, "\n");
        return 0;
    }
    fprintf(outfile, " {\n");
    dump_indent(outfile, 1); fprintf(outfile, "%%entry:\n");
    dyn_list_for_each(&FuncDef->parameter, objp){
        struct parameter *param = (struct parameter *)(*objp);
        dump_indent(outfile, 2); fprintf(outfile, "@%s_0 = alloc ", param->name);
        int ret = FuncDef->type->base.dump_koopa_text((struct BaseAST *)FuncDef->type, outfile);
        fprintf(outfile, "\n");
        if(ret != 0){
            printf("[%s]: FuncDef->type->base.dump_koopa_text\n", __func__);
            abort();
        }
        dump_indent(outfile, 2); fprintf(outfile, "store @%s, @%s_0\n", param->name, param->name);
    }
    int ret = FuncDef->block->base.dump_koopa_text((struct BaseAST *)FuncDef->block, outfile);
    if(ret < 0){
        printf("[%s]: FuncDef->block->base.dump_koopa_text error\n", __func__);
        abort();
    }
    if(FuncDef->type->type != type_void){
        if(ret == 0){
            printf("Error: func %s need reurn but not return\n", FuncDef->name);
            abort();
        }
    }
    else if(ret == 0){
        dump_indent(outfile, 2); fprintf(outfile, "ret\n");
    }
    fprintf(outfile, "}\n");
    return 0;
}

static void FuncDef_free(struct BaseAST *self){
    struct FuncDef *FuncDef = (struct FuncDef *)self;
    FuncDef->type->base.free((struct BaseAST *)FuncDef->type);
    free(FuncDef->name);
    void **objp = NULL;
    dyn_list_for_each(&FuncDef->parameter, objp){
        struct parameter *param = (struct parameter *)(*objp);
        param->base.free((struct BaseAST *)param);
    }
    dyn_list_del(&FuncDef->parameter);
    if(FuncDef->block)
        FuncDef->block->base.free((struct BaseAST *)FuncDef->block);
    free(FuncDef);
}

static int CompUnit_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct CompUnitAST *CompUnitAST = (struct CompUnitAST *)self;
    void **objp = NULL;
    dyn_list_for_each(&CompUnitAST->global_value, objp){
        struct Variable *global_var = (struct Variable *)(*objp);
        int ret = global_var->base.dump_koopa_text((struct BaseAST *)global_var, outfile);
        if(ret != 0){
            printf("[%s]: global_var->base.dump_koopa_text error\n", __func__);
            abort();
        }
    }
    dyn_list_for_each(&CompUnitAST->funcdef, objp){
        struct FuncDef *funcdef = (struct FuncDef *)(*objp);
        int ret = funcdef->base.dump_koopa_text((struct BaseAST *)funcdef, outfile);
        if(ret != 0){
            printf("[%s]: funcdef->base.dump_koopa_text error\n", __func__);
            abort();
        }
    }
    return 0;
}

static void CompUnit_free(struct BaseAST *self){
    struct CompUnitAST *CompUnitAST = (struct CompUnitAST *)self;
    void **objp = NULL;
    dyn_list_for_each(&CompUnitAST->global_value, objp){
        struct Variable *global_var = (struct Variable *)(*objp);
        global_var->base.free((struct BaseAST *)global_var);
    }
    dyn_list_del(&CompUnitAST->global_value);
    dyn_list_for_each(&CompUnitAST->funcdef, objp){
        struct FuncDef *funcdef = (struct FuncDef *)(*objp);
        funcdef->base.free((struct BaseAST *)funcdef);
    }
    dyn_list_del(&CompUnitAST->funcdef);
    free(CompUnitAST);
}

struct Value_call *Value_call_alloc(const char *func_name, dynamic_list_t *param_list){
    struct Value_call *Value = malloc(sizeof(struct Value_call));
    if(Value == NULL)
        return NULL;
    Value->base.base.dump_koopa_text = Value_call_dump_koopa_text;
    Value->base.base.free   = Value_call_free;
    Value->base.type        = Value_call;
    Value->base.name        = NULL;
    Value->func_name        = func_name;
    if(param_list){
        Value->param_list = (*param_list);
        free(param_list);
    }else{
        dyn_list_init(&Value->param_list);
    }
    return Value;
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
    Value->var              = NULL;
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

struct Variable *Variable_alloc(const char *name){
    struct Variable *var = malloc(sizeof(struct Variable));
    var->base.dump_koopa_text = Variable_dump_koopa_text;
    var->base.free = Variable_free;
    var->name = name;
    var->repeat = 0;
    var->Statement_type = Statement_Variable;
    var->type = Variable_normal;
    return var;
}

struct Variable_with_init *Variable_with_init_alloc(const char *name, struct BaseAST *exp){
    struct Variable_with_init *var_init = malloc(sizeof(struct Variable_with_init));
    var_init->base.base.dump_koopa_text = Variable_with_init_dump_koopa_text;
    // 由于数据类型一样，释放函数自然一样
    var_init->base.base.free = Variable_constant_free;
    var_init->base.name = name;
    var_init->base.repeat = 0;
    var_init->base.Statement_type = Statement_Variable;
    var_init->base.type = Variable_normal_with_init;
    var_init->init_value = (struct Value *)exp;
    return var_init;
}

struct Variable_with_init *Variable_constant_alloc(const char *name, struct BaseAST *exp){
    struct Variable_with_init *constant = malloc(sizeof(struct Variable_with_init));
    constant->base.base.dump_koopa_text = Variable_constant_dump_koopa_text;
    constant->base.base.free = Variable_constant_free;
    constant->base.name = name;
    constant->base.repeat = 0;
    constant->base.Statement_type = Statement_Variable;
    constant->base.type = Variable_constant;
    constant->init_value = (struct Value *)exp;
    return constant;
}

struct Stmt *Stmt_exp_alloc(struct BaseAST *value){
    struct Stmt *Stmt = malloc(sizeof(struct Stmt));
    if(Stmt == NULL)
        return NULL;
    Stmt->base.dump_koopa_text = Stmt_dump_koopa_text;
    Stmt->base.free = Stmt_free;
    Stmt->use_value = (struct Value *)value;
    Stmt->Statement_type = Statement_exp;
    return Stmt;
}

struct Stmt *Stmt_return_alloc(struct BaseAST *value){
    struct Stmt *Stmt = malloc(sizeof(struct Stmt));
    if(Stmt == NULL)
        return NULL;
    Stmt->base.dump_koopa_text = Stmt_dump_koopa_text;
    Stmt->base.free = Stmt_free;
    Stmt->use_value = (struct Value *)value;
    Stmt->Statement_type = Statement_return;
    return Stmt;
}

struct assign *assign_alloc(struct BaseAST *lvalue, struct BaseAST *exp){
    struct assign *assign = malloc(sizeof(struct assign));
    if(assign == NULL)
        return NULL;
    assign->base.base.dump_koopa_text = assign_dump_koopa_text;
    assign->base.base.free = assign_free;
    assign->base.use_value = (struct Value *)exp;
    assign->base.Statement_type = Statement_assign;
    assign->lvalue = (struct Value *)lvalue;
    return assign;
}

struct if_block *if_block_alloc(struct BaseAST *exp, struct BaseAST *if_Stmt){
    struct if_block *if_stmt_block = malloc(sizeof(struct if_block));
    if(if_stmt_block == NULL)
        return NULL;
    if_stmt_block->base.dump_koopa_text = if_block_dump_koopa_text;
    if_stmt_block->base.free = if_block_free;
    if_stmt_block->Statement_type = Statement_if_block;
    if_stmt_block->exp = (struct Value *)exp;
    if_stmt_block->if_Stmt = (struct Stmt *)if_Stmt;
    if_stmt_block->else_Stmt = NULL;
    return if_stmt_block;
}

struct if_block *if_else_block_alloc(struct BaseAST *exp, struct BaseAST *if_Stmt, struct BaseAST *else_Stmt){
    struct if_block *if_stmt_block = malloc(sizeof(struct if_block));
    if(if_stmt_block == NULL)
        return NULL;
    if_stmt_block->base.dump_koopa_text = if_block_dump_koopa_text;
    if_stmt_block->base.free = if_block_free;
    if_stmt_block->Statement_type = Statement_if_block;
    if_stmt_block->exp = (struct Value *)exp;
    if_stmt_block->if_Stmt = (struct Stmt *)if_Stmt;
    if_stmt_block->else_Stmt = (struct Stmt *)else_Stmt;
    return if_stmt_block;
}

struct while_block *while_block_alloc(struct BaseAST *exp, struct BaseAST *while_Stmt){
    struct while_block *while_block = malloc(sizeof(struct if_block));
    if(while_block == NULL)
        return NULL;
    while_block->base.dump_koopa_text = while_block_dump_koopa_text;
    while_block->base.free = while_block_free;
    while_block->Statement_type = Statement_while_block;
    while_block->exp = (struct Value *)exp;
    while_block->while_Stmt = (struct Stmt *)while_Stmt;
    return while_block;
}

struct Break *Break_alloc(void){
    struct Break *Break = malloc(sizeof(struct Break));
    if(Break == NULL)
        return NULL;
    Break->base.dump_koopa_text = Break_dump_koopa_text;
    Break->base.free = Break_free;
    Break->Statement_type = Statement_break;
    Break->while_block = NULL;
    return Break;
}

struct Break *continue_alloc(void){
    struct Break *continue_Stmt = malloc(sizeof(struct Break));
    if(continue_Stmt == NULL)
        return NULL;
    continue_Stmt->base.dump_koopa_text = continue_dump_koopa_text;
    continue_Stmt->base.free = Break_free;
    continue_Stmt->Statement_type = Statement_continue;
    continue_Stmt->while_block = NULL;
    return continue_Stmt;
}

struct sub_block *sub_block_alloc(struct BaseAST *sub_block){
    struct sub_block *stmt_block = malloc(sizeof(struct sub_block));
    if(stmt_block == NULL)
        return NULL;
    stmt_block->base.dump_koopa_text = sub_block_dump_koopa_text;
    stmt_block->base.free = Stmt_free;
    stmt_block->Statement_type = Statement_sub_block;
    stmt_block->sub_block = (struct Block *)sub_block;
    return stmt_block;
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
    if(stmt == NULL)
        return 0;
    struct Block *Block = (struct Block *)self;
    dyn_list_push_linear(&Block->stmt, stmt, 1);
    return 0;
}

struct FuncType *FuncType_i32_alloc(void){
    struct FuncType *FuncType = malloc(sizeof(struct FuncType));
    if(FuncType == NULL)
        return NULL;
    FuncType->base.dump_koopa_text = FuncType_dump_koopa_text;
    FuncType->base.free = FuncType_free;
    FuncType->type      = type_i32;
    return FuncType;
}

struct FuncType *FuncType_void_alloc(void){
    struct FuncType *FuncType = malloc(sizeof(struct FuncType));
    if(FuncType == NULL)
        return NULL;
    FuncType->base.dump_koopa_text = FuncType_dump_koopa_text;
    FuncType->base.free = FuncType_free;
    FuncType->type      = type_void;
    return FuncType;
}

struct FuncType *FuncType_point_alloc(struct BaseAST *sub_type){
    struct FuncType *FuncType = malloc(sizeof(struct FuncType));
    if(FuncType == NULL)
        return NULL;
    FuncType->base.dump_koopa_text = FuncType_point_dump_koopa_text;
    FuncType->base.free = FuncType_point_free;
    FuncType->type      = type_point;
    FuncType->data.point.sub_type = (struct FuncType *)sub_type;
    return FuncType;
}

struct parameter *parameter_alloc(struct BaseAST *type, char *name){
    struct parameter *parameter = malloc(sizeof(struct parameter));
    if(parameter == NULL)
        return NULL;
    parameter->base.dump_koopa_text = parameter_dump_koopa_text;
    parameter->base.free = parameter_free;
    parameter->type      = (struct FuncType *)type;
    parameter->name      = name;
    return parameter;
}

struct FuncDef *FuncDef_alloc(struct BaseAST *functype, char *name, dynamic_list_t *param_list, struct BaseAST *block){
    struct FuncDef *FuncDef = malloc(sizeof(struct FuncDef));
    if(FuncDef == NULL)
        return NULL;
    FuncDef->base.dump_koopa_text = FuncDef_dump_koopa_text;
    FuncDef->base.free = FuncDef_free;
    FuncDef->type      = (struct FuncType *)functype;
    FuncDef->name      = name;
    if(param_list){
        FuncDef->parameter = (*param_list);
        free(param_list);
    }else{
        dyn_list_init(&FuncDef->parameter);
    }
    FuncDef->block     = (struct Block *)block;
    return FuncDef;
}

struct CompUnitAST *CompUnit_alloc(void){
    struct CompUnitAST *CompUnitAST = malloc(sizeof(struct CompUnitAST));
    if(CompUnitAST == NULL)
        return NULL;
    CompUnitAST->base.dump_koopa_text = CompUnit_dump_koopa_text;
    CompUnitAST->base.free = CompUnit_free;
    dyn_list_init(&CompUnitAST->global_value);
    dyn_list_init(&CompUnitAST->funcdef);
    return CompUnitAST;
}

int CompUnit_append_decl(struct BaseAST *self, dynamic_list_t *decl_list){
    struct CompUnitAST *CompUnitAST = (struct CompUnitAST *)self;
    void **objp = NULL;
    dyn_list_for_each(decl_list, objp){
        dyn_list_push_linear(&CompUnitAST->global_value, (*objp), 1);
    }
    dyn_list_del(decl_list);
    free(decl_list);
    return 0;
}

int CompUnit_append_func(struct BaseAST *self, struct BaseAST *func){
    struct CompUnitAST *CompUnitAST = (struct CompUnitAST *)self;
    dyn_list_push_linear(&CompUnitAST->funcdef, func, 1);
    return 0;
}
