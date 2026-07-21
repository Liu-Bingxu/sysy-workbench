#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "util.h"
#include "ast_type.h"

static const char *placeholder = "placeholder";

static int local_array_init_mask(struct Value_mutil_value *init_value){
    void **objp = NULL;
    int test = 0;
    dyn_list_for_each(init_value->value_list, objp){
        struct Value *sub_value = (struct Value *)(*objp);
        if(sub_value->type == Value_mutil_value){
            int test_local = local_array_init_mask((struct Value_mutil_value *)sub_value);
            if(test_local){
                test = 1;
                init_value->base.name = placeholder;
            }
        }else{
            test = 1;
            init_value->base.name = placeholder;
        }
    }
    return test;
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
        case Value_op_logic_and:
            res = Value_Integer_alloc(left->integer && right->integer);
            break;
        case Value_op_logic_or:
            res = Value_Integer_alloc(left->integer || right->integer);
            break;
        default:
            printf("Unkown type error\n");
            assert(0);
    }
    if(res == NULL){
        printf("[Value_calculation]: Value_Integer_alloc error\n");
        assert(0);
    }
    return (struct Value *)res;
}

static struct Value *Value_dup(struct Value *value, dynamic_list_t *nd_index){
    struct Value *new_value = NULL;
    switch (value->type) {
        case Value_call:
        case Value_Leftvalue:
        case Value_operation:
            assert(0);
        case Value_mutil_value:
            assert(nd_index);
            void **objp = NULL;
            dynamic_list_t *list = ((struct Value_mutil_value *)value)->value_list;
            dyn_list_for_each(nd_index, objp){
                struct Value_Integer *sub_value = (struct Value_Integer *)(*objp);
                assert(sub_value->base.type == Value_Integer);
                list = dyn_list_get_value(list, (uint64_t)(sub_value)->integer);
            }
            struct Value_Integer *const_ant_init = (struct Value_Integer *)list;
            assert(const_ant_init->base.type == Value_Integer);
            new_value = (struct Value *)Value_Integer_alloc(const_ant_init->integer);
            if(new_value == NULL){
                printf("[%s]: Value_dup error\n", __func__);
                assert(0);
            }
            break;
        case Value_Integer:
            assert(nd_index == NULL);
            new_value = (struct Value *)Value_Integer_alloc(((struct Value_Integer *)value)->integer);
            if(new_value == NULL){
                printf("[%s]: Value_Integer_alloc error\n", __func__);
                assert(0);
            }
            break;
        default:
            printf("Unkown type error\n");
            assert(0);
    }
    return new_value;
}

static struct Value *Value_reduce(struct Value *exp);

static void value_setup_mutil_value_list(struct FuncType *type, size_t **size_list, size_t *list_cnt){
    *list_cnt = 0;
    struct FuncType *cala_type = type;
    while(cala_type->type == type_array){
        assert(cala_type->data.array.len->type == Value_Integer);
        (*list_cnt)++;
        cala_type = cala_type->data.array.sub_type;
    }
    *size_list = malloc(sizeof(size_t) * (*list_cnt));
    cala_type = type;
    size_t index = 0;
    while(cala_type->type == type_array){
        (*size_list)[index] = (size_t)((struct Value_Integer *)cala_type->data.array.len)->integer;
        index++;
        cala_type = cala_type->data.array.sub_type;
    }
    for(size_t i = (*list_cnt) - 1; i > 0; i--){
        (*size_list)[i - 1] *= (*size_list)[i];
    }
}

static struct Value_mutil_value *Value_setup_mutil_value(struct FuncType *type, dynamic_list_t *leaf_node_list){
    struct Value_mutil_value *init_value = Value_mutil_value_alloc(malloc(sizeof(dynamic_list_t)));
    assert(init_value);
    assert(init_value->value_list);
    dyn_list_init(init_value->value_list);
    if(type->data.array.sub_type->type == type_i32){
        dyn_list_push_linear(leaf_node_list, init_value->value_list, 1);
        return init_value;
    }
    assert(type->type == type_array);
    assert(type->data.array.len->type == Value_Integer);
    for(int i = 0; i < ((struct Value_Integer *)type->data.array.len)->integer; i++){
        struct Value_mutil_value *sub_value = Value_setup_mutil_value(type->data.array.sub_type, leaf_node_list);
        dyn_list_push_linear(init_value->value_list, sub_value, 1);
    }
    return init_value;
}

static dynamic_list_t *get_mutil_value_list(dynamic_list_t *leaf_node_list, size_t index, size_t leaf_node_size){
    return dyn_list_get_value(leaf_node_list, index / leaf_node_size);
}

static struct Value_mutil_value *get_mutil_value(struct Value_mutil_value *init_value, size_t index, size_t *size_list, size_t list_cnt){
    if(list_cnt == 1)
        assert(0);
    size_t inc = index / size_list[1];
    struct Value_mutil_value *sub_value = dyn_list_get_value(init_value->value_list, inc);
    if((index % size_list[1]) == 0)
        return sub_value;
    else
        return get_mutil_value(sub_value, index % size_list[0], size_list + 1, list_cnt - 1);
}

static void Value_mutil_value_reduce(struct Value_mutil_value *new_init_value, struct Value_mutil_value *old_init_value, 
                                        size_t *index, size_t *size_list, size_t list_cnt, dynamic_list_t *leaf_node_list){
    void **objp = NULL;
    size_t new_index = (*index) + size_list[0];
    dyn_list_for_each(old_init_value->value_list, objp){
        struct Value *sub_exp = (struct Value *)(*objp);
        if(sub_exp->type == Value_mutil_value){
            size_t dec_cnt = 0;
            size_t local_size = 0;
            // 开头需要特殊判断
            if((*index) != 0){
                for(size_t i = 0; i < list_cnt; i++){
                    if(((*index) % size_list[i]) == 0){
                        local_size = size_list[i];
                        break;
                    }
                    dec_cnt++;
                }
                assert(dec_cnt != 0);
                if(local_size == 0){
                    printf("Now have a troble, list not ailgn\n");
                    assert(0);
                }
            }else{
                assert(list_cnt != 1);
                dec_cnt = 1;
                local_size = size_list[1];
            }
            Value_mutil_value_reduce(get_mutil_value(new_init_value, *index, size_list, list_cnt), (struct Value_mutil_value *)sub_exp, 
                                            index, size_list + dec_cnt, list_cnt - dec_cnt, leaf_node_list);
        }
        else{
            sub_exp = Value_reduce(sub_exp);
            assert(sub_exp);
            dyn_list_push_linear(get_mutil_value_list(leaf_node_list, *index, size_list[list_cnt - 1]), sub_exp, 1);
            (*index)++;
        }
    }
    dyn_list_del(old_init_value->value_list);
    free(old_init_value->value_list);
    free(old_init_value);
    assert((*index) <= new_index);
    for(; (*index) < new_index; (*index)++){
        struct Value_Integer *sub_exp = Value_Integer_alloc(0);
        assert(sub_exp);
        dyn_list_push_linear(get_mutil_value_list(leaf_node_list, *index, size_list[list_cnt - 1]), sub_exp, 1);
    }
}

static void check_type(struct FuncType *type1, struct FuncType *type2){
    assert(type1->type == type2->type);
    if(type1->type == type_array){
        assert(type1->data.array.len->type == Value_Integer);
        assert(type2->data.array.len->type == Value_Integer);
        assert(((struct Value_Integer *)type1->data.array.len)->integer == ((struct Value_Integer *)type2->data.array.len)->integer);
        check_type(type1->data.array.sub_type, type2->data.array.sub_type);
    }else if(type1->type == type_point){
        check_type(type1->data.array.sub_type, type2->data.array.sub_type);
    }
}

static void call_check_type(dynamic_list_t *actual_paramter_list, dynamic_list_t *formal_paramter_list){
    assert(dyn_list_value_cnt(actual_paramter_list) == dyn_list_value_cnt(formal_paramter_list));
    for(uint64_t i = 0; i < dyn_list_value_cnt(actual_paramter_list); i++){
        struct Value *actual = dyn_list_get_value(actual_paramter_list, i);
        struct parameter *param = dyn_list_get_value(formal_paramter_list, i);
        switch (actual->type) {
            case Value_Integer:
            case Value_operation:
                assert(param->type->type == type_i32);
                break;
            case Value_call:
                if((((struct Value_call *)actual)->func->type->type == type_array) && (param->type->type == type_point))
                    check_type(((struct Value_call *)actual)->func->type->data.array.sub_type, param->type->data.point.sub_type);
                else
                    check_type(((struct Value_call *)actual)->func->type, param->type);
                break;
            case Value_Leftvalue:;
                struct FuncType *type = ((struct Value_Leftvalue *)actual)->var->var_type;
                if(((struct Value_Leftvalue *)actual)->nd_index){
                    void **objp = NULL;
                    dyn_list_for_each(((struct Value_Leftvalue *)actual)->nd_index, objp){
                        if(type->type == type_array)
                            type = type->data.array.sub_type;
                        else if(type->type == type_point)
                            type = type->data.point.sub_type;
                        else
                            assert(0);
                    }
                }
                if((type->type == type_array) && (param->type->type == type_point))
                    check_type(type->data.array.sub_type, param->type->data.point.sub_type);
                else
                    check_type(type, param->type);
                break;
            case Value_mutil_value:
            default:
                printf("[%s]: Unexpect type error\n", __func__);
                assert(0);
        }
    }
}

static struct Value *Value_reduce(struct Value *exp){
    void **objp = NULL;
    switch (exp->type) {
        case Value_mutil_value:;
            assert(0);
        case Value_call:;
            dyn_list_for_each(&((struct Value_call *)exp)->param_list, objp){
                struct Value *param_exp = (struct Value *)(*objp);
                param_exp = Value_reduce(param_exp);
                (*(struct Value **)objp) = param_exp;
                assert(param_exp);
            }
            ((struct Value_call *)exp)->func = symbol_list_find_func(((struct Value_call *)exp)->func_name);
            if(((struct Value_call *)exp)->func == NULL){
                printf("[%s]: symbol_list_find_func error\n", __func__);
                assert(0);
            }
            call_check_type(&((struct Value_call *)exp)->param_list, &((struct Value_call *)exp)->func->parameter);
        case Value_Integer:
            return exp;
        case Value_Leftvalue:;
            struct Value_Leftvalue *Value_Leftvalue = (struct Value_Leftvalue *)exp;
            int can_dup = 1;
            if(Value_Leftvalue->nd_index){
                dyn_list_for_each(Value_Leftvalue->nd_index, objp){
                    struct Value *sub_value = (struct Value *)(*objp);
                    assert(sub_value->type != Value_mutil_value);
                    sub_value = Value_reduce(sub_value);
                    assert(sub_value);
                    *objp = sub_value;
                    can_dup = (sub_value->type == Value_Integer) ? can_dup : 0;
                }
            }
            struct Variable *value_int = symbol_list_find_Variable(((struct Value_Leftvalue *)exp)->name);
            if(value_int == NULL){
                printf("left value not define but use, name: %s-%s\n", Value_Leftvalue->name, Value_Leftvalue->base.name);
                assert(0);
            }
            ((struct Value_Leftvalue *)exp)->var = value_int;
            if(((value_int->type == Variable_constant) || (value_int->type == Global_Variable_constant)) && can_dup){
                struct Value *new_value = Value_dup(((struct Variable_with_init *)value_int)->init_value, Value_Leftvalue->nd_index);
                exp->base.free((struct BaseAST *)exp);
                return new_value;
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
                    assert(0);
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
            assert(0);
    }
}

static int reduce_block(struct Block *block, struct while_block **pwhile_block);

static void assert_constant_type(struct Value *init_value){
    assert((init_value->type == Value_Integer) || (init_value->type == Value_mutil_value));
    if(init_value->type == Value_Integer)
        return;
    void **objp = NULL;
    dyn_list_for_each(((struct Value_mutil_value *)init_value)->value_list, objp){
        struct Value *sub_value = (struct Value *)(*objp);
        assert_constant_type(sub_value);
    }
}

static void reduce_type(struct FuncType *type){
    if(type->type == type_array){
        type->data.array.len = Value_reduce(type->data.array.len);
        assert(type->data.array.len);
        assert(type->data.array.len->type == Value_Integer);
        assert(((struct Value_Integer *)type->data.array.len)->integer > 0);
        reduce_type(type->data.array.sub_type);
    }
}

static int reduce_Variable(struct Variable *Variable, int (*symbol_list_append_func)(void *data, const char *name)){
    reduce_type(Variable->var_type);
    switch (Variable->type) {
        case Variable_normal:
        case Global_Variable_normal:
            break;
        case Variable_normal_with_init:
        case Global_Variable_normal_with_init:
        case Variable_constant:
        case Global_Variable_constant:;
            if(((struct Variable_with_init *)Variable)->init_value->type != Value_mutil_value){
                ((struct Variable_with_init *)Variable)->init_value = Value_reduce(((struct Variable_with_init *)Variable)->init_value);
                assert(((struct Variable_with_init *)Variable)->init_value);
                break;
            }
            dynamic_list_t leaf_node_list;
            dyn_list_init(&leaf_node_list);
            struct Value_mutil_value *new_init_value = Value_setup_mutil_value(Variable->var_type, &leaf_node_list);
            new_init_value->var_decl = (struct Variable_with_init *)Variable;
            size_t *size_list = NULL;
            size_t list_cnt = 0;
            size_t index = 0;
            value_setup_mutil_value_list(Variable->var_type, &size_list, &list_cnt);
            Value_mutil_value_reduce(new_init_value, (struct Value_mutil_value *)((struct Variable_with_init *)Variable)->init_value, 
                                                                    &index, size_list, list_cnt, &leaf_node_list);
            ((struct Variable_with_init *)Variable)->init_value = (struct Value *)new_init_value;
            if((Variable->type == Global_Variable_normal_with_init) || (Variable->type == Global_Variable_constant)){
                void **objp = NULL;
                dyn_list_for_each(&leaf_node_list, objp){
                    dynamic_list_t *sub_list = (dynamic_list_t *)(*objp);
                    for(size_t i = dyn_list_value_cnt(sub_list); i < size_list[list_cnt - 1]; i++){
                        struct Value_Integer *zero = Value_Integer_alloc(0);
                        assert(zero);
                        dyn_list_push_linear(sub_list, zero, 1);
                    }
                }
                assert_constant_type(((struct Variable_with_init *)Variable)->init_value);
            }else{
                local_array_init_mask((struct Value_mutil_value *)((struct Variable_with_init *)Variable)->init_value);
            }
            if(Variable->type == Variable_constant)
                assert_constant_type(((struct Variable_with_init *)Variable)->init_value);
            free(size_list);
            dyn_list_del(&leaf_node_list);
            break;
        default:
            printf("Unsupport type error\n");
            assert(0);
    }
    Variable->repeat = symbol_list_append_func(Variable, Variable->name);
    if(Variable->repeat < 0){
        printf("[%s]: symbol_list_append_value error\n", __func__);
        assert(0);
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
                assert(0);
            }
            ret = reduce_block(sub_block->sub_block, pwhile_block);
            if(ret != 0){
                printf("[%s]: reduce_block error\n", __func__);
                assert(0);
            }
            ret = symbol_list_del_sub_block();
            if(ret != 0){
                printf("[%s]: symbol_list_del_sub_block error\n", __func__);
                assert(0);
            }
            break;
        case Statement_Variable:
            ret = reduce_Variable(Variable, symbol_list_append_value);
            if(ret != 0){
                printf("[%s]: reduce_Variable error\n", __func__);
                assert(0);
            }
            break;
        case Statement_exp:
            Stmt->use_value = Value_reduce(Stmt->use_value);
            assert(Stmt->use_value);
            if(Stmt->use_value->type == Value_Integer){
                struct Variable_with_init *constant = Variable_constant_alloc(NULL, NULL, (struct BaseAST *)Stmt->use_value);
                free(Stmt);
                *objp = constant;
            }
            break;
        case Statement_assign:
            assign->lvalue = Value_reduce(assign->lvalue);
            assert(assign->lvalue->type == Value_Leftvalue);
            assert(((struct Value_Leftvalue *)assign->lvalue)->var->type != Variable_constant);
            assert(((struct Value_Leftvalue *)assign->lvalue)->var->type != Global_Variable_constant);
        case Statement_return:
            if(Stmt->use_value){
                Stmt->use_value = Value_reduce(Stmt->use_value);
                assert(Stmt->use_value);
            }
            break;
        default:
            printf("Unsupport type error\n");
            assert(0);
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
            assert(0);
        }
    }
    return 0;
}

static struct FuncType *typedup(struct FuncType *type){
    switch (type->type) {
        case type_array:;
            struct FuncType *array_temp_type = typedup(type->data.array.sub_type);
            assert(type->data.array.len->type == Value_Integer);
            struct Value_Integer *len = Value_Integer_alloc(((struct Value_Integer *)type->data.array.len)->integer);
            return FuncType_array_alloc((struct BaseAST *)array_temp_type, (struct BaseAST *)len);
        case type_point:;
            struct FuncType *point_temp_type = typedup(type->data.point.sub_type);
            return FuncType_point_alloc((struct BaseAST *)point_temp_type);
        case type_i32:
            return FuncType_i32_alloc();
        case type_void:
        default:
            printf("[%s]: Unexpect type error\n", __func__);
            assert(0);
            abort();
    }
}

static int reduce_funcdef(struct FuncDef *funcdef){
    int ret = symbol_list_append_func(funcdef, funcdef->name);
    if(ret != 0){
        printf("[%s]: symbol_list_append_func error\n", __func__);
        assert(0);
    }
    void **objp = NULL;
    dyn_list_for_each(&funcdef->parameter, objp){
        struct parameter *parameter = (struct parameter *)(*objp);
        assert(parameter->type->type != type_array);
        struct FuncType *type = parameter->type;
        while((type->type == type_array) || (type->type == type_point)){
            if(type->type == type_point)
                type = type->data.point.sub_type;
            else{
                type->data.array.len = Value_reduce(type->data.array.len);
                type = type->data.array.sub_type;
            }
        }
        struct Value_Leftvalue *lvalue = Value_Leftvalue_alloc(strdup(parameter->name), NULL);
        parameter->var = (struct Variable *)Variable_with_init_alloc(strdup(parameter->name), NULL, (struct BaseAST *)lvalue);
        parameter->var->var_type->base.free((struct BaseAST *)parameter->var->var_type);
        parameter->var->var_type = typedup(parameter->type);
        parameter->var->repeat = symbol_list_append_value(parameter->var, parameter->name);
        if(parameter->var->repeat < 0){
            printf("[%s]: symbol_list_append_value error\n", __func__);
            assert(0);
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
        assert(0);
    }
    dyn_list_init(getarray_param_list);
    dyn_list_push_linear(getarray_param_list, parameter_alloc((struct BaseAST *)FuncType_i32_alloc(), strdup("a"), NULL, 1), 1);
    ret = CompUnit_append_func(CompUnit, (struct BaseAST *)FuncDef_alloc((struct BaseAST *)FuncType_i32_alloc(), 
                                strdup("getarray"), getarray_param_list, NULL));
    assert(!ret);
    dynamic_list_t *putint_param_list = malloc(sizeof(dynamic_list_t));
    if(putint_param_list == NULL){
        printf("[%s]: malloc error\n", __func__);
        assert(0);
    }
    dyn_list_init(putint_param_list);
    dyn_list_push_linear(putint_param_list, parameter_alloc((struct BaseAST *)FuncType_i32_alloc(), strdup("a"), NULL, 0), 1);
    ret = CompUnit_append_func(CompUnit, (struct BaseAST *)FuncDef_alloc((struct BaseAST *)FuncType_void_alloc(), 
                                strdup("putint"), putint_param_list, NULL));
    assert(!ret);
    dynamic_list_t *putch_param_list = malloc(sizeof(dynamic_list_t));
    if(putch_param_list == NULL){
        printf("[%s]: malloc error\n", __func__);
        assert(0);
    }
    dyn_list_init(putch_param_list);
    dyn_list_push_linear(putch_param_list, parameter_alloc((struct BaseAST *)FuncType_i32_alloc(), strdup("a"), NULL , 0), 1);
    ret = CompUnit_append_func(CompUnit, (struct BaseAST *)FuncDef_alloc((struct BaseAST *)FuncType_void_alloc(), 
                                strdup("putch"), putch_param_list, NULL));
    assert(!ret);
    dynamic_list_t *putarray_param_list = malloc(sizeof(dynamic_list_t));
    if(putarray_param_list == NULL){
        printf("[%s]: malloc error\n", __func__);
        assert(0);
    }
    dyn_list_init(putarray_param_list);
    dyn_list_push_linear(putarray_param_list, parameter_alloc((struct BaseAST *)FuncType_i32_alloc(), strdup("n"), NULL, 0), 1);
    dyn_list_push_linear(putarray_param_list, parameter_alloc((struct BaseAST *)FuncType_i32_alloc(), strdup("a"), NULL, 1), 1);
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
            case Variable_constant:
                global_var->type = Global_Variable_constant;
                break;
            case Variable_normal_with_init:
                global_var->type = Global_Variable_normal_with_init;
                break;
            case Global_Variable_normal:
            case Global_Variable_constant:
            case Global_Variable_normal_with_init:
            default:
                printf("[%s]: Unexpert type error: %d\n", __func__, global_var->type);
                assert(0);
        }
        int ret = reduce_Variable(global_var, symbol_list_append_global_value);
        if(ret != 0){
            printf("[%s]: reduce global Variable error\n", __func__);
            assert(0);
        }
    }
    dyn_list_for_each(&CompUnit->funcdef, objp){
        struct FuncDef *funcdef = (struct FuncDef *)(*objp);
        int ret = reduce_funcdef(funcdef);
        if(ret != 0){
            printf("[%s]: symbol_list_append_func error\n", __func__);
            assert(0);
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
                assert(0);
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
    fprintf(outfile, "%d", value->integer);
    return 0;
}

static void Value_Integer_free(struct BaseAST *self){
    struct Value_Integer *value = (struct Value_Integer *)self;
    if(value->base.name)
        free((void *)value->base.name);
    free(value);
}

static int Value_Leftvalue_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct Value_Leftvalue *value = (struct Value_Leftvalue *)self;
    if(value->var->var_type->type == type_i32){
        value->base.name = get_temp_name();
        dump_indent(outfile, 2); fprintf(outfile, "%s = load @%s_%d\n", value->base.name, value->name, value->var->repeat);
    }else if(value->var->var_type->type == type_array){
        if(!value->nd_index){
            value->base.name = get_temp_name();
            assert(value->base.name);
            dump_indent(outfile, 2); fprintf(outfile, "%s = getelemptr @%s_%d, 0\n", value->base.name, value->name, value->var->repeat);
            return 0;
        }
        uint64_t nd = 0;
        struct FuncType *type = value->var->var_type;
        while(type->type == type_array){
            type = type->data.array.sub_type;
            nd++;
        }
        assert(dyn_list_value_cnt(value->nd_index) <= nd);
        void **objp = NULL;
        uint64_t now_nd = 0;
        const char *last_temp_name = NULL;
        dyn_list_for_each(value->nd_index, objp){
            struct Value *sub_nd_index_value = (struct Value *)(*objp);
            if(sub_nd_index_value->type != Value_Integer)
                sub_nd_index_value->base.dump_koopa_text((struct BaseAST *)sub_nd_index_value, outfile);
            int index = ((struct Value_Integer *)sub_nd_index_value)->integer;
            if(now_nd == 0){
                const char *temp_name = get_temp_name();
                if(sub_nd_index_value->type != Value_Integer){
                    dump_indent(outfile, 2); fprintf(outfile, "%s = getelemptr @%s_%d, %s\n", temp_name, value->name, value->var->repeat, sub_nd_index_value->name);
                }else{
                    dump_indent(outfile, 2); fprintf(outfile, "%s = getelemptr @%s_%d, %d\n", temp_name, value->name, value->var->repeat, index);
                }
                free((void *)last_temp_name);
                last_temp_name = temp_name;
            }else{
                const char *temp_name = get_temp_name();
                assert(temp_name);
                if(sub_nd_index_value->type != Value_Integer){
                    dump_indent(outfile, 2); fprintf(outfile, "%s = getelemptr %s, %s\n", temp_name, last_temp_name, sub_nd_index_value->name);
                }else{
                    dump_indent(outfile, 2); fprintf(outfile, "%s = getelemptr %s, %d\n", temp_name, last_temp_name, index);
                }
                free((void *)last_temp_name);
                last_temp_name = temp_name;
            }
            now_nd++;
        }
        value->base.name = get_temp_name();
        dump_indent(outfile, 2);
        if(now_nd == nd)
            fprintf(outfile, "%s = load %s\n", value->base.name, last_temp_name);
        else
            fprintf(outfile, "%s = getelemptr %s, 0\n", value->base.name, last_temp_name);
        free((void *)last_temp_name);
    }else if(value->var->var_type->type == type_point){
        const char *temp_name = NULL;
        if(!value->nd_index){
            temp_name = get_temp_name();
            assert(temp_name);
            dump_indent(outfile, 2); fprintf(outfile, "%s = load @%s_%d\n", temp_name, value->name, value->var->repeat);
            value->base.name = temp_name;
            return 0;
        }
        uint64_t nd = 0;
        struct FuncType *type = value->var->var_type;
        while((type->type == type_array) || (type->type == type_point)){
            if(type->type == type_array)
                type = type->data.array.sub_type;
            else
                type = type->data.point.sub_type;
            nd++;
        }
        assert(dyn_list_value_cnt(value->nd_index) <= nd);
        void **objp = NULL;
        uint64_t now_nd = 0;
        const char *last_temp_name = NULL;
        type =value->var->var_type;
        dyn_list_for_each(value->nd_index, objp){
            struct Value *sub_value = (struct Value *)(*objp);
            if(sub_value->type != Value_Integer)
                sub_value->base.dump_koopa_text((struct BaseAST *)sub_value, outfile);
            int index = ((struct Value_Integer *)sub_value)->integer;
            assert(type->type != type_i32);
            assert(type->type != type_void);
            last_temp_name = temp_name;
            temp_name = get_temp_name();
            assert(temp_name);
            if(now_nd == 0){
                if((sub_value->type != Value_Integer) && (type->type == type_point)){
                    dump_indent(outfile, 2); fprintf(outfile, "%s = load @%s_%d\n", temp_name, value->name, value->var->repeat);
                    free((void *)last_temp_name);
                    last_temp_name = temp_name;
                    temp_name = get_temp_name();
                    dump_indent(outfile, 2); fprintf(outfile, "%s = getptr %s, %s\n", temp_name, last_temp_name, sub_value->name);
                }else if((sub_value->type != Value_Integer) && (type->type == type_array)){
                    dump_indent(outfile, 2); fprintf(outfile, "%s = getelemptr @%s_%d, %s\n", temp_name, value->name, value->var->repeat, sub_value->name);
                }else if((sub_value->type == Value_Integer) && (type->type == type_point)){
                    dump_indent(outfile, 2); fprintf(outfile, "%s = load @%s_%d\n", temp_name, value->name, value->var->repeat);
                    free((void *)last_temp_name);
                    last_temp_name = temp_name;
                    temp_name = get_temp_name();
                    dump_indent(outfile, 2); fprintf(outfile, "%s = getptr %s, %d\n", temp_name, last_temp_name, index);
                }else{
                    dump_indent(outfile, 2); fprintf(outfile, "%s = getelemptr @%s_%d, %d\n", temp_name, value->name, value->var->repeat, index);
                }
            }else{
                if((sub_value->type != Value_Integer) && (type->type == type_point)){
                    dump_indent(outfile, 2); fprintf(outfile, "%s = load %s\n", temp_name, last_temp_name);
                    free((void *)last_temp_name);
                    last_temp_name = temp_name;
                    temp_name = get_temp_name();
                    dump_indent(outfile, 2); fprintf(outfile, "%s = getptr %s, %s\n", temp_name, last_temp_name, sub_value->name);
                }else if((sub_value->type != Value_Integer) && (type->type == type_array)){
                    dump_indent(outfile, 2); fprintf(outfile, "%s = getelemptr %s, %s\n", temp_name, last_temp_name, sub_value->name);
                }else if((sub_value->type == Value_Integer) && (type->type == type_point)){
                    dump_indent(outfile, 2); fprintf(outfile, "%s = load %s\n", temp_name, last_temp_name);
                    free((void *)last_temp_name);
                    last_temp_name = temp_name;
                    temp_name = get_temp_name();
                    dump_indent(outfile, 2); fprintf(outfile, "%s = getptr %s, %d\n", temp_name, last_temp_name, index);
                }else{
                    dump_indent(outfile, 2); fprintf(outfile, "%s = getelemptr %s, %d\n", temp_name, last_temp_name, index);
                }
            }
            free((void *)last_temp_name);
            if(type->type == type_array)
                type = type->data.array.sub_type;
            else
                type = type->data.point.sub_type;
            now_nd++;
        }
        value->base.name = get_temp_name();
        dump_indent(outfile, 2);
        if(dyn_list_value_cnt(value->nd_index) == nd)
            fprintf(outfile, "%s = load %s\n", value->base.name, temp_name);
        else{
            if(type->type == type_array)
                fprintf(outfile, "%s = getelemptr %s, 0\n", value->base.name, temp_name);
            else
                fprintf(outfile, "%s = load %s\n", value->base.name, temp_name);
        }
        free((void *)temp_name);
    }else{
        assert(0);
    }
    return 0;
}

static void Value_Leftvalue_free(struct BaseAST *self){
    struct Value_Leftvalue *value = (struct Value_Leftvalue *)self;
    if(value->nd_index){
        void **objp = NULL;
        dyn_list_for_each(value->nd_index, objp){
            struct Value *sub_nd_index_value = (struct Value *)(*objp);
            sub_nd_index_value->base.free((struct BaseAST *)sub_nd_index_value);
        }
        dyn_list_del(value->nd_index);
        free(value->nd_index);
    }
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
        case Value_mutil_value:
        default:
            printf("Unkown type error\n");
            assert(0);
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
        case Value_mutil_value:
        default:
            printf("Unkown type error\n");
            assert(0);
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

static int Value_mutil_value_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct Value_mutil_value *value = (struct Value_mutil_value *)self;
    fprintf(outfile, "{");
    void **objp = NULL;
    int dot_cnt = 0;
    dyn_list_for_each(value->value_list, objp){
        if(dot_cnt != 0)
            fprintf(outfile, ", ");
        struct Value *sub_value = (struct Value *)(*objp);
        sub_value->base.dump_koopa_text((struct BaseAST *)sub_value, outfile);
        dot_cnt++;
    }
    fprintf(outfile, "}");
    return 0;
}

static void Value_mutil_value_free(struct BaseAST *self){
    struct Value_mutil_value *value = (struct Value_mutil_value *)self;
    free((void *)value->base.name);
    void **objp = NULL;
    dyn_list_for_each(value->value_list, objp){
        struct Value *sub_value = (struct Value *)(*objp);
        sub_value->base.free((struct BaseAST *)sub_value);
    }
    dyn_list_del(value->value_list);
    free(value->value_list);
    free(value);
}

static int Variable_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct Variable *var = (struct Variable *)self;
    if(var->type == Variable_normal){{
        dump_indent(outfile, 2); fprintf(outfile, "@%s_%d = alloc ", var->name, var->repeat);
        var->var_type->base.dump_koopa_text((struct BaseAST *)var->var_type, outfile);
        fprintf(outfile, "\n");
    }
    }else{
        fprintf(outfile, "global @%s_%d = alloc ", var->name, var->repeat);
        var->var_type->base.dump_koopa_text((struct BaseAST *)var->var_type, outfile);
        fprintf(outfile, ", zeroinit\n");
        assert(var->repeat == 0);
    }
    return 0;
}

static void Variable_free(struct BaseAST *self){
    struct Variable *var = (struct Variable *)self;
    free((void *)var->name);
    var->var_type->base.free((struct BaseAST *)var->var_type);
    free(var);
}

static void local_array_init_get_temp(struct Value_mutil_value *init_value){
    void **objp = NULL;
    if(init_value->base.name == placeholder)
        init_value->base.name = get_temp_name();
    dyn_list_for_each(init_value->value_list, objp){
        struct Value *sub_value = (struct Value *)(*objp);
        if(sub_value->type == Value_mutil_value)
            local_array_init_get_temp((struct Value_mutil_value *)sub_value);
    }
}

static void local_array_init(struct Value_mutil_value *init_value, FILE *outfile){
    void **objp = NULL;
    int index = 0;
    dyn_list_for_each(init_value->value_list, objp){
        struct Value *sub_value = (struct Value *)(*objp);
        if((sub_value->type == Value_mutil_value) && (sub_value->name != NULL)){
            assert(sub_value->name);
            dump_indent(outfile, 2); fprintf(outfile, "%s = getelemptr %s, %d\n", sub_value->name, init_value->base.name, index);
            local_array_init((struct Value_mutil_value *)sub_value, outfile);
        }else if(sub_value->type != Value_mutil_value){
            if(sub_value->type != Value_Integer)
                sub_value->base.dump_koopa_text((struct BaseAST *)sub_value, outfile);
            const char *temp_name = get_temp_name();
            assert(temp_name);
            dump_indent(outfile, 2); fprintf(outfile, "%s = getelemptr %s, %d\n", temp_name, init_value->base.name, index);
            if(sub_value->type != Value_Integer){
                dump_indent(outfile, 2); fprintf(outfile, "store %s, %s\n", sub_value->name, temp_name);
            }else{
                dump_indent(outfile, 2); fprintf(outfile, "store %d, %s\n", ((struct Value_Integer *)sub_value)->integer, temp_name);
            }
            free((void *)temp_name);
        }
        index++;
    }
}

static int Variable_with_init_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct Variable_with_init *var = (struct Variable_with_init *)self;
    if((var->base.type == Global_Variable_normal_with_init) || (var->base.type == Global_Variable_constant)){
        fprintf(outfile, "global @%s_%d = alloc ", var->base.name, var->base.repeat);
        var->base.var_type->base.dump_koopa_text((struct BaseAST *)var->base.var_type, outfile);
        fprintf(outfile, ", ");
        var->init_value->base.dump_koopa_text((struct BaseAST *)var->init_value, outfile);
        fprintf(outfile, "\n");
        assert(var->base.repeat == 0);
        return 0;
    }
    dump_indent(outfile, 2); fprintf(outfile, "@%s_%d = alloc ", var->base.name, var->base.repeat);
    var->base.var_type->base.dump_koopa_text((struct BaseAST *)var->base.var_type, outfile);
    fprintf(outfile, "\n");
    switch (var->init_value->type) {
        case Value_mutil_value:;
            struct Value_mutil_value *init_value = (struct Value_mutil_value *)var->init_value;
            if(init_value->base.name == placeholder)
                init_value->base.name = get_named_name(var->base.name, (uint32_t)var->base.repeat);
            local_array_init_get_temp(init_value);
            local_array_init(init_value, outfile);
            break;
        case Value_Integer:
            assert(var->base.var_type->type == type_i32);
            dump_indent(outfile, 2); fprintf(outfile, "store %d, @%s_%d\n", 
                    ((struct Value_Integer *)var->init_value)->integer, var->base.name, var->base.repeat);
            break;
        case Value_Leftvalue:
        case Value_call:
        case Value_operation:
            var->init_value->base.dump_koopa_text((struct BaseAST *)var->init_value, outfile);
            dump_indent(outfile, 2); fprintf(outfile, "store %s, @%s_%d\n", var->init_value->name, var->base.name, var->base.repeat);
            break;
        default:
            printf("Unkown type error\n");
            assert(0);
            break;
    }
    return 0;
}

static int Variable_constant_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    // 普通常量已经编译期消除了，没必要输出任何东西
    struct Variable_with_init *var = (struct Variable_with_init *)self;
    if(var->base.var_type->type == type_array){
        Variable_with_init_dump_koopa_text(self, outfile);
    }
    return 0;
}

static void Variable_constant_free(struct BaseAST *self){
    struct Variable_with_init *var = (struct Variable_with_init *)self;
    var->init_value->base.free((struct BaseAST *)var->init_value);
    free((void *)var->base.name);
    var->base.var_type->base.free((struct BaseAST *)var->base.var_type);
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
        case Value_mutil_value:
        default:
            printf("Unkown type error\n");
            assert(0);
            break;
    }
    return 1;
}

static void Stmt_free(struct BaseAST *self){
    struct Stmt *Stmt = (struct Stmt *)self;
    if(Stmt->use_value)
        Stmt->use_value->base.free((struct BaseAST *)Stmt->use_value);
    free(Stmt);
}

static const char *get_Value_Leftvalue_point(struct BaseAST *self, FILE *outfile){
    struct Value_Leftvalue *value = (struct Value_Leftvalue *)self;
    if(value->var->var_type->type == type_i32)
        assert(0);
    uint64_t nd = 0;
    struct FuncType *type = value->var->var_type;
    while((type->type == type_array) || (type->type == type_point)){
        if(type->type == type_array)
            type = type->data.array.sub_type;
        else
            type = type->data.point.sub_type;
        nd++;
    }
    assert(dyn_list_value_cnt(value->nd_index) <= nd);
    const char *last_temp_name = NULL;
    if(value->var->var_type->type == type_array){
        void **objp = NULL;
        int now_nd = 0;
        dyn_list_for_each(value->nd_index, objp){
            struct Value *sub_nd_index_value = (struct Value *)(*objp);
            if(sub_nd_index_value->type != Value_Integer)
                sub_nd_index_value->base.dump_koopa_text((struct BaseAST *)sub_nd_index_value, outfile);
            int index = ((struct Value_Integer *)sub_nd_index_value)->integer;
            if(now_nd == 0){
                const char *temp_name = get_temp_name();
                assert(temp_name);
                if(sub_nd_index_value->type != Value_Integer){
                    dump_indent(outfile, 2); fprintf(outfile, "%s = getelemptr @%s_%d, %s\n", temp_name, value->name, value->var->repeat, sub_nd_index_value->name);
                }else{
                    dump_indent(outfile, 2); fprintf(outfile, "%s = getelemptr @%s_%d, %d\n", temp_name, value->name, value->var->repeat, index);
                }
                free((void *)last_temp_name);
                last_temp_name = temp_name;
            }else{
                const char *temp_name = get_temp_name();
                assert(temp_name);
                if(sub_nd_index_value->type != Value_Integer){
                    dump_indent(outfile, 2); fprintf(outfile, "%s = getelemptr %s, %s\n", temp_name, last_temp_name, sub_nd_index_value->name);
                }else{
                    dump_indent(outfile, 2); fprintf(outfile, "%s = getelemptr %s, %d\n", temp_name, last_temp_name, index);
                }
                free((void *)last_temp_name);
                last_temp_name = temp_name;
            }
            now_nd++;
        }
    }else if(value->var->var_type->type == type_point){
        const char *temp_name = NULL;
        if(!value->nd_index)
            assert(0);
        void **objp = NULL;
        int now_nd = 0;
        type = value->var->var_type;
        dyn_list_for_each(value->nd_index, objp){
            struct Value *sub_value = (struct Value *)(*objp);
            if(sub_value->type != Value_Integer)
                sub_value->base.dump_koopa_text((struct BaseAST *)sub_value, outfile);
            int index = ((struct Value_Integer *)sub_value)->integer;
            assert(type->type != type_i32);
            assert(type->type != type_void);
            last_temp_name = temp_name;
            temp_name = get_temp_name();
            assert(temp_name);
            if(now_nd == 0){
                if((sub_value->type != Value_Integer) && (type->type == type_point)){
                    dump_indent(outfile, 2); fprintf(outfile, "%s = load @%s_%d\n", temp_name, value->name, value->var->repeat);
                    free((void *)last_temp_name);
                    last_temp_name = temp_name;
                    temp_name = get_temp_name();
                    assert(temp_name);
                    dump_indent(outfile, 2); fprintf(outfile, "%s = getptr %s, %s\n", temp_name, last_temp_name, sub_value->name);
                }else if((sub_value->type != Value_Integer) && (type->type == type_array)){
                    dump_indent(outfile, 2); fprintf(outfile, "%s = getelemptr @%s_%d, %s\n", temp_name, value->name, value->var->repeat, sub_value->name);
                }
                else if((sub_value->type == Value_Integer) && (type->type == type_point)){
                    dump_indent(outfile, 2); fprintf(outfile, "%s = load @%s_%d\n", temp_name, value->name, value->var->repeat);
                    free((void *)last_temp_name);
                    last_temp_name = temp_name;
                    temp_name = get_temp_name();
                    assert(temp_name);
                    dump_indent(outfile, 2); fprintf(outfile, "%s = getptr %s, %d\n", temp_name, last_temp_name, index);
                }else{
                    dump_indent(outfile, 2); fprintf(outfile, "%s = getelemptr @%s_%d, %d\n", temp_name, value->name, value->var->repeat, index);
                }
            }else{
                if((sub_value->type != Value_Integer) && (type->type == type_point)){
                    dump_indent(outfile, 2); fprintf(outfile, "%s = load %s\n", temp_name, last_temp_name);
                    free((void *)last_temp_name);
                    last_temp_name = temp_name;
                    temp_name = get_temp_name();
                    assert(temp_name);
                    dump_indent(outfile, 2); fprintf(outfile, "%s = getptr %s, %s\n", temp_name, last_temp_name, sub_value->name);
                }else if((sub_value->type != Value_Integer) && (type->type == type_array)){
                    dump_indent(outfile, 2); fprintf(outfile, "%s = getelemptr %s, %s\n", temp_name, last_temp_name, sub_value->name);
                }
                else if((sub_value->type == Value_Integer) && (type->type == type_point)){
                    dump_indent(outfile, 2); fprintf(outfile, "%s = load %s\n", temp_name, last_temp_name);
                    free((void *)last_temp_name);
                    last_temp_name = temp_name;
                    temp_name = get_temp_name();
                    assert(temp_name);
                    dump_indent(outfile, 2); fprintf(outfile, "%s = getptr %s, %d\n", temp_name, last_temp_name, index);
                }else{
                    dump_indent(outfile, 2); fprintf(outfile, "%s = getelemptr %s, %d\n", temp_name, last_temp_name, index);
                }
            }
            free((void *)last_temp_name);
            if(type->type == type_array)
                type = type->data.array.sub_type;
            else
                type = type->data.point.sub_type;
            now_nd++;
        }
        last_temp_name = temp_name;
    }
    return last_temp_name;
}

static int assign_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct assign *assign = (struct assign *)self;
    assert(assign->lvalue->type == Value_Leftvalue);
    assert(((struct Value_Leftvalue *)assign->lvalue)->var->type != Variable_constant);
    assert(((struct Value_Leftvalue *)assign->lvalue)->var->type != Global_Variable_constant);
    switch (assign->base.use_value->type) {
        case Value_Integer:
            dump_indent(outfile, 2); 
            if(((struct Value_Leftvalue *)assign->lvalue)->nd_index == NULL){
                fprintf(outfile, "store %d, @%s_%d\n", 
                        ((struct Value_Integer *)assign->base.use_value)->integer, ((struct Value_Leftvalue *)assign->lvalue)->var->name, 
                        ((struct Value_Leftvalue *)assign->lvalue)->var->repeat);
            }else{
                const char *temp_name = get_Value_Leftvalue_point((struct BaseAST *)assign->lvalue, outfile);
                fprintf(outfile, "store %d, %s\n", 
                        ((struct Value_Integer *)assign->base.use_value)->integer, temp_name);
                free((void *)temp_name);
            }
            break;
        case Value_call:
        case Value_Leftvalue:
        case Value_operation:
            assign->base.use_value->base.dump_koopa_text((struct BaseAST *)assign->base.use_value, outfile);
            if(((struct Value_Leftvalue *)assign->lvalue)->nd_index == NULL){
                dump_indent(outfile, 2); 
                fprintf(outfile, "store %s, @%s_%d\n", assign->base.use_value->name, ((struct Value_Leftvalue *)assign->lvalue)->var->name, 
                            ((struct Value_Leftvalue *)assign->lvalue)->var->repeat);
            }else{
                const char *temp_name = get_Value_Leftvalue_point((struct BaseAST *)assign->lvalue, outfile);
                dump_indent(outfile, 2); 
                fprintf(outfile, "store %s, %s\n", assign->base.use_value->name, temp_name);
                free((void *)temp_name);
            }
            break;
        case Value_mutil_value:
        default:
            printf("Unkown type error\n");
            assert(0);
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
                assert(0);
            }
        }
        return 0;
    }
    if((if_block->exp->type == Value_Integer) && (((struct Value_Integer *)if_block->exp)->integer) && (if_block->if_Stmt)){
        int ret = if_block->if_Stmt->base.dump_koopa_text((struct BaseAST *)if_block->if_Stmt, outfile);
        if(ret < 0){
            printf("[%s]: if_block->if_Stmt->base.dump_koopa_text\n", __func__);
            assert(0);
        }
        return ret;
    }else if((if_block->exp->type == Value_Integer) && (((struct Value_Integer *)if_block->exp)->integer)){
        return 0;
    }else if((if_block->exp->type == Value_Integer) && (if_block->else_Stmt)){
        int ret = if_block->else_Stmt->base.dump_koopa_text((struct BaseAST *)if_block->else_Stmt, outfile);
        if(ret < 0){
            printf("[%s]: if_block->if_Stmt->base.dump_koopa_text\n", __func__);
            assert(0);
        }
        return ret;
    }else if(if_block->exp->type == Value_Integer){
        return 0;
    }
    int ret = if_block->exp->base.dump_koopa_text((struct BaseAST *)if_block->exp, outfile);
    if(ret != 0){
        printf("[%s]: if_block->exp->base.dump_koopa_text\n", __func__);
        assert(0);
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
            assert(0);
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
            assert(0);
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
                assert(0);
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
        assert(0);
    }
    dump_indent(outfile, 2); fprintf(outfile, "br %s, %%while_body_%u, %%while_end_%u\n", while_block->exp->name, while_index, while_index);
    dump_indent(outfile, 1); fprintf(outfile, "%%while_body_%u:\n", while_index);
    if(while_block->while_Stmt != NULL){
        ret = while_block->while_Stmt->base.dump_koopa_text((struct BaseAST *)while_block->while_Stmt, outfile);
        if(ret < 0){
            printf("[%s]: while_block->while_Stmt->base.dump_koopa_text\n", __func__);
            assert(0);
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
            assert(0);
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
            assert(0);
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
        assert(0);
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

static int FuncType_array_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct FuncType *FuncType = (struct FuncType *)self;
    assert(FuncType->type == type_array);
    fprintf(outfile, "[");
    FuncType->data.array.sub_type->base.dump_koopa_text((struct BaseAST *)FuncType->data.array.sub_type, outfile);
    assert(FuncType->data.array.len->type == Value_Integer);
    fprintf(outfile, ", %d]", ((struct Value_Integer *)FuncType->data.array.len)->integer);
    return 0;
}

static void FuncType_array_free(struct BaseAST *self){
    struct FuncType *FuncType = (struct FuncType *)self;
    FuncType->data.array.sub_type->base.free((struct BaseAST *)FuncType->data.array.sub_type);
    FuncType->data.array.len->base.free((struct BaseAST *)FuncType->data.array.len);
    free(FuncType);
}

static int parameter_dump_koopa_text(struct BaseAST *self, FILE *outfile){
    struct parameter *parameter = (struct parameter *)self;
    fprintf(outfile, "@%s: ", parameter->name);
    int ret = parameter->type->base.dump_koopa_text((struct BaseAST *)parameter->type, outfile);
    if(ret != 0){
        printf("[%s]: parameter->type->base.dump_koopa_text\n", __func__);
        assert(0);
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
            assert(0);
        }
        dot_cnt++;
    }
    fprintf(outfile, ")");
    if(FuncDef->type->type != type_void){
        fprintf(outfile, ": ");
        int ret = FuncDef->type->base.dump_koopa_text((struct BaseAST *)FuncDef->type, outfile);
        if(ret != 0){
            printf("[%s]: FuncDef->type->base.dump_koopa_text\n", __func__);
            assert(0);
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
        dump_indent(outfile, 2); fprintf(outfile, "@%s_%d = alloc ", param->name, param->var->repeat);
        int ret = param->type->base.dump_koopa_text((struct BaseAST *)param->type, outfile);
        fprintf(outfile, "\n");
        if(ret != 0){
            printf("[%s]: param->type->base.dump_koopa_text\n", __func__);
            assert(0);
        }
        dump_indent(outfile, 2); fprintf(outfile, "store @%s, @%s_%d\n", param->name, param->name, param->var->repeat);
    }
    int ret = FuncDef->block->base.dump_koopa_text((struct BaseAST *)FuncDef->block, outfile);
    if(ret < 0){
        printf("[%s]: FuncDef->block->base.dump_koopa_text error\n", __func__);
        assert(0);
    }
    if(FuncDef->type->type != type_void){
        if(ret == 0){
            printf("Error: func %s need reurn but not return\n", FuncDef->name);
            assert(0);
        }
    }else if(ret == 0){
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
            assert(0);
        }
    }
    dyn_list_for_each(&CompUnitAST->funcdef, objp){
        struct FuncDef *funcdef = (struct FuncDef *)(*objp);
        int ret = funcdef->base.dump_koopa_text((struct BaseAST *)funcdef, outfile);
        if(ret != 0){
            printf("[%s]: funcdef->base.dump_koopa_text error\n", __func__);
            assert(0);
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

struct Value_Leftvalue *Value_Leftvalue_alloc(const char *name, dynamic_list_t *nd_index){
    struct Value_Leftvalue *Value = malloc(sizeof(struct Value_Leftvalue));
    if(Value == NULL)
        return NULL;
    Value->base.base.dump_koopa_text = Value_Leftvalue_dump_koopa_text;
    Value->base.base.free   = Value_Leftvalue_free;
    Value->base.type        = Value_Leftvalue;
    Value->base.name        = NULL;
    Value->name             = name;
    Value->nd_index         = nd_index;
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

struct Value_mutil_value *Value_mutil_value_alloc(dynamic_list_t *value_list){
    struct Value_mutil_value *Value = malloc(sizeof(struct Value_mutil_value));
    if(Value == NULL)
        return NULL;
    Value->base.base.dump_koopa_text = Value_mutil_value_dump_koopa_text;
    Value->base.base.free            = Value_mutil_value_free;
    Value->base.type                 = Value_mutil_value;
    Value->base.name                 = NULL;
    Value->value_list                = value_list;
    Value->var_decl                  = NULL;
    return Value;
}

struct Variable *Variable_alloc(const char *name, dynamic_list_t *exp){
    struct Variable *var = malloc(sizeof(struct Variable));
    var->base.dump_koopa_text = Variable_dump_koopa_text;
    var->base.free = Variable_free;
    var->name = name;
    var->repeat = 0;
    if(exp){
        void **objp = NULL;
        struct FuncType *temp_type = FuncType_i32_alloc();
        dyn_list_for_each_reverse(exp, objp){
            struct Value *sub_exp = (struct Value *)(*objp);
            temp_type = FuncType_array_alloc((struct BaseAST *)temp_type, (struct BaseAST *)sub_exp);
        }
        dyn_list_del(exp);
        free(exp);
        var->var_type = temp_type;
    }
    else
        var->var_type = FuncType_i32_alloc();
    var->Statement_type = Statement_Variable;
    var->type = Variable_normal;
    return var;
}

struct Variable_with_init *Variable_with_init_alloc(const char *name, dynamic_list_t *exp, struct BaseAST *initval){
    struct Variable_with_init *var_init = malloc(sizeof(struct Variable_with_init));
    var_init->base.base.dump_koopa_text = Variable_with_init_dump_koopa_text;
    // 由于数据类型一样，释放函数自然一样
    var_init->base.base.free = Variable_constant_free;
    var_init->base.name = name;
    var_init->base.repeat = 0;
    if(exp){
        void **objp = NULL;
        struct FuncType *temp_type = FuncType_i32_alloc();
        dyn_list_for_each_reverse(exp, objp){
            struct Value *sub_exp = (struct Value *)(*objp);
            temp_type = FuncType_array_alloc((struct BaseAST *)temp_type, (struct BaseAST *)sub_exp);
        }
        dyn_list_del(exp);
        free(exp);
        var_init->base.var_type = temp_type;
        assert(((struct Value *)initval)->type == Value_mutil_value);
        ((struct Value_mutil_value *)initval)->var_decl = var_init;
    }
    else
        var_init->base.var_type = FuncType_i32_alloc();
    var_init->base.Statement_type = Statement_Variable;
    var_init->base.type = Variable_normal_with_init;
    var_init->init_value = (struct Value *)initval;
    return var_init;
}

struct Variable_with_init *Variable_constant_alloc(const char *name, dynamic_list_t *exp, struct BaseAST *initval){
    struct Variable_with_init *constant = malloc(sizeof(struct Variable_with_init));
    constant->base.base.dump_koopa_text = Variable_constant_dump_koopa_text;
    constant->base.base.free = Variable_constant_free;
    constant->base.name = name;
    constant->base.repeat = 0;
    if(exp){
        void **objp = NULL;
        struct FuncType *temp_type = FuncType_i32_alloc();
        dyn_list_for_each_reverse(exp, objp){
            struct Value *sub_exp = (struct Value *)(*objp);
            temp_type = FuncType_array_alloc((struct BaseAST *)temp_type, (struct BaseAST *)sub_exp);
        }
        dyn_list_del(exp);
        free(exp);
        constant->base.var_type = temp_type;
        assert(((struct Value *)initval)->type == Value_mutil_value);
        ((struct Value_mutil_value *)initval)->var_decl = constant;
    }
    else
        constant->base.var_type = FuncType_i32_alloc();
    constant->base.Statement_type = Statement_Variable;
    constant->base.type = Variable_constant;
    constant->init_value = (struct Value *)initval;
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

struct FuncType *FuncType_array_alloc(struct BaseAST *sub_type, struct BaseAST *len){
    struct FuncType *FuncType = malloc(sizeof(struct FuncType));
    if(FuncType == NULL)
        return NULL;
    FuncType->base.dump_koopa_text = FuncType_array_dump_koopa_text;
    FuncType->base.free = FuncType_array_free;
    FuncType->type      = type_array;
    FuncType->data.array.sub_type = (struct FuncType *)sub_type;
    FuncType->data.array.len = (struct Value *)len;
    return FuncType;
}

struct parameter *parameter_alloc(struct BaseAST *type, char *name, dynamic_list_t *exp, uint8_t point_flag){
    struct parameter *parameter = malloc(sizeof(struct parameter));
    if(parameter == NULL)
        return NULL;
    parameter->base.dump_koopa_text = parameter_dump_koopa_text;
    parameter->base.free = parameter_free;
    if(exp){
        void **objp = NULL;
        parameter->type = (struct FuncType *)type;
        dyn_list_for_each_reverse(exp, objp){
            struct Value *sub_exp = (struct Value *)(*objp);
            parameter->type = FuncType_array_alloc((struct BaseAST *)parameter->type, (struct BaseAST *)sub_exp);
        }
        dyn_list_del(exp);
        free(exp);
    }
    else
        parameter->type     = (struct FuncType *)type;
    if(point_flag){
        parameter->type = FuncType_point_alloc((struct BaseAST *)parameter->type);
    }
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
