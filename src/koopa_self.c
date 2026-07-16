#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "util.h"
#include "koopa_self.h"

static struct Koopa_type *AST2Koopa_type(struct FuncType *ast_type){
    switch (ast_type->type) {
        case type_i32:;
            struct Koopa_type *type = malloc(sizeof(struct Koopa_type));
            if(type == NULL){
                printf("[%s]: malloc error\n", __func__);
                abort();
            }
            type->type = KOOPA_SELF_RTT_INT32;
            return type;
        case type_point:;
            struct Koopa_type_point *point_type = malloc(sizeof(struct Koopa_type_point));
            if(point_type == NULL){
                printf("[%s]: malloc error\n", __func__);
                abort();
            }
            point_type->type = KOOPA_SELF_RTT_POINTER;
            struct Koopa_type *sub_type = AST2Koopa_type(ast_type->data.point.sub_type);
            if(sub_type == NULL){
                printf("[%s]: AST2Koopa_type sub_type error\n", __func__);
                abort();
            }
            point_type->basic_type = sub_type;
            return (struct Koopa_type *)point_type;
        case type_void:;
            struct Koopa_type *void_type = malloc(sizeof(struct Koopa_type));
            if(void_type == NULL){
                printf("[%s]: malloc error\n", __func__);
                abort();
            }
            void_type->type = KOOPA_SELF_RTT_UNIT;
            return void_type;
        default:
            printf("[%s]: Unkown type error\n", __func__);
            abort();
    }
}

static struct Koopa_Value *Koopa_gen_store_value(struct Koopa_Value *dest, struct Koopa_Value *value){
    struct Koopa_Value *store_value = malloc(sizeof(struct Koopa_Value));
    if(store_value == NULL){
        printf("[%s]: malloc error\n", __func__);
        abort();
    }
    store_value->kind = KOOPA_SELF_RVT_STORE;
    store_value->data.store.dest  = dest;
    store_value->data.store.value = value;
    store_value->data.store.store_kind = value->kind;
    return store_value;
}

static struct Koopa_Value *Koopa_gen_br_value(struct Koopa_Basic_block *true_bb, struct Koopa_Basic_block *false_bb, struct Koopa_Value *br_value){
    struct Koopa_Value *value = malloc(sizeof(struct Koopa_Value));
    if(value == NULL){
        printf("[%s]: malloc error\n", __func__);
        abort();
    }
    value->kind = KOOPA_SELF_RVT_BRANCH;
    value->data.branch.true_Basic_block  = true_bb;
    value->data.branch.false_Basic_block = false_bb;
    value->data.branch.br_value = br_value;
    return value;
}

static struct Koopa_Value *Koopa_gen_jump_value(struct Koopa_Basic_block *jump_bb){
    struct Koopa_Value *value = malloc(sizeof(struct Koopa_Value));
    if(value == NULL){
        printf("[%s]: malloc error\n", __func__);
        abort();
    }
    value->kind = KOOPA_SELF_RVT_JUMP;
    value->data.jump.Basic_block = jump_bb;
    return value;
}

static struct Koopa_Basic_block *Koopa_gen_Basic_block(const char *prefix, uint32_t index, dynamic_list_t *koopa_block_list){
    struct Koopa_Basic_block *Basic_block = malloc(sizeof(struct Koopa_Basic_block));
    if(Basic_block == NULL){
        printf("[Koopa_parser_block]: malloc error\n");
        abort();
    }
    Basic_block->name = get_bb_name(prefix, index);
    dyn_list_init(&Basic_block->value_dyn_list);
    dyn_list_push_linear(koopa_block_list, Basic_block, 1);
    return Basic_block;
}

int Koopa_parser_parameter(dynamic_list_t *src_list, dynamic_list_t *dest_list){
    void **objp = NULL;
    dyn_list_for_each(src_list, objp){
        struct parameter *param = (struct parameter *)(*objp);
        struct Koopa_Paramter *koopa_param = malloc(sizeof(struct Koopa_Paramter));
        if(koopa_param == NULL){
            printf("[%s]: malloc error\n", __func__);
            abort();
        }
        koopa_param->type = AST2Koopa_type(param->type);
        koopa_param->name = koopa_copy_name(name_symbol, param->name);
        koopa_param->value = NULL;
        dyn_list_push_linear(dest_list, koopa_param, 1);
    }
    return 0;
}

static int Koopa_parser_global_value(struct CompUnitAST *ast, struct Koopa_Global_Values *global_values){
    void **objp = NULL;
    dyn_list_for_each(&ast->global_value, objp){
        struct Variable *global_var = (struct Variable *)(*objp);
        if(global_var->type == Variable_constant)
            continue;
        assert(global_var->type != Variable_normal);
        assert(global_var->type != Variable_normal_with_init);
        struct Koopa_Value *koopa_global_var_init = malloc(sizeof(struct Koopa_Value));
        assert(koopa_global_var_init);
        if(global_var->type == Global_Variable_normal){
            koopa_global_var_init->kind = KOOPA_SELF_RVT_ZERO_INIT;
        }else{
            assert(((struct Variable_with_init *)global_var)->init_value->type == Value_Integer);
            koopa_global_var_init->name = NULL;
            koopa_global_var_init->kind = KOOPA_SELF_RVT_INTEGER;
            koopa_global_var_init->data.Integer.value = ((struct Value_Integer *)(((struct Variable_with_init *)global_var)->init_value))->integer;
        }
        struct Koopa_Value *koopa_global_var = malloc(sizeof(struct Koopa_Value));
        assert(koopa_global_var);
        koopa_global_var->name = koopa_copy_name(name_symbol, global_var->name);
        koopa_global_var->kind = KOOPA_SELF_RVT_GLOBAL_ALLOC;
        koopa_global_var->data.global_alloc.init = koopa_global_var_init;
        int ret = symbol_list_append_global_value(koopa_global_var, koopa_global_var->name);
        if(ret != 0){
            printf("[%s]: symbol_list_append_global_value error\n", __func__);
            abort();
        }
        dyn_list_push_linear(&global_values->value_dyn_list, koopa_global_var, 1);
    }
    return 0;
}

static struct Koopa_Value * Koopa_parser_temp_value_without_add(struct Value *value){
    struct Koopa_Value *koopa_value = malloc(sizeof(struct Koopa_Value));
    if(koopa_value == NULL){
        printf("[Koopa_parser_temp_value]: malloc error\n");
        abort();
    }
    switch (value->type) {
        case Value_Integer:
            koopa_value->kind = KOOPA_SELF_RVT_INTEGER;
            koopa_value->name = NULL;
            koopa_value->data.Integer.value = ((struct Value_Integer *)value)->integer;
            break;
        case Value_call:
            koopa_value->kind = KOOPA_SELF_RVT_CALL;
            if(((struct Value_call *)value)->func->type->type != type_void)
                koopa_value->name = get_temp_name();
            else
                koopa_value->name = NULL;
            const char *temp_func_name = koopa_copy_name(name_symbol, ((struct Value_call *)value)->func_name);
            koopa_value->data.call.call_func = symbol_list_find_func(temp_func_name);
            if(koopa_value->data.call.call_func == NULL){
                printf("[%s]: symbol_list_find_func error, func: %s no found\n", __func__, temp_func_name);
                abort();
            }
            free((void *)temp_func_name);
            dyn_list_init(&koopa_value->data.call.paramter_list);
            void **objp = NULL;
            dyn_list_for_each(&((struct Value_call *)value)->param_list, objp){
                struct Value *param_value = (struct Value *)(*objp);
                struct Koopa_Value *koopa_param_value = Koopa_parser_temp_value_without_add(param_value);
                assert(koopa_param_value);
                dyn_list_push_linear(&koopa_value->data.call.paramter_list, koopa_param_value, 1);
            }
            break;
        case Value_Leftvalue:
            koopa_value->kind = KOOPA_SELF_RVT_LOAD;
            koopa_value->name = get_temp_name();
            koopa_value->data.load.src = symbol_list_find_Variable(value->name);
            if(koopa_value->data.load.src == NULL){
                printf("[%s]: symbol_list_find_Variable left error, name: %s\n", __func__, value->name);
                abort();
            }
            break;
        case Value_operation:;
            struct Koopa_Value *left  = Koopa_parser_temp_value_without_add(((struct Value_operation *)value)->left);
            if(left == NULL){
                printf("[%s]: Koopa_parser_temp_value_without_add left error\n", __func__);
                abort();
            }
            struct Koopa_Value *right = Koopa_parser_temp_value_without_add(((struct Value_operation *)value)->right);
            if(right == NULL){
                printf("[%s]: Koopa_parser_temp_value_without_add right error\n", __func__);
                abort();
            }
            koopa_value->kind = KOOPA_SELF_RVT_BINARY;
            koopa_value->name = get_temp_name();
            koopa_value->data.Operation.left  = left;
            koopa_value->data.Operation.left_kind  = left->kind;
            koopa_value->data.Operation.right = right;
            koopa_value->data.Operation.right_kind = right->kind;
            koopa_value->data.Operation.op_type = ((struct Value_operation *)value)->op_type;
            break;
        default:
            break;
    }
    return koopa_value;
}

static struct Koopa_Value *Koopa_parser_temp_value(struct Value *value, dynamic_list_t *value_dyn_list){
    struct Koopa_Value *koopa_value = NULL;
    switch (value->type) {
        case Value_Integer:
            koopa_value = Koopa_parser_temp_value_without_add(value);
            break;
        case Value_call:
            koopa_value = Koopa_parser_temp_value_without_add(value);
            dyn_list_push_linear(value_dyn_list, koopa_value, 1);
            break;
        case Value_Leftvalue:
            koopa_value = Koopa_parser_temp_value_without_add(value);
            dyn_list_push_linear(value_dyn_list, koopa_value, 1);
            break;
        case Value_operation:
            koopa_value = Koopa_parser_temp_value_without_add(value);
            dyn_list_push_linear(value_dyn_list, koopa_value, 1);
            break;
        default:
            printf("[Koopa_parser_temp_value]: Unsupport type error\n");
            abort();
            break;
    }
    if(koopa_value == NULL){
        printf("[%s]: paser error\n", __func__);
        abort();
    }
    return koopa_value;
}

static int Koopa_parser_decl(struct Variable *Variable, struct Koopa_Basic_block *Basic_block){
    // 跳过常量语句，因为它的作用已经在reduce中完成了
    if(Variable->type == Variable_constant)
        return 0;
    struct Koopa_Value *value = malloc(sizeof(struct Koopa_Value));
    if(value == NULL){
        printf("[Koopa_parser_decl]: malloc error\n");
        abort();
    }
    value->kind = KOOPA_SELF_RVT_ALLOC;
    value->name = koopa_copy_name(name_symbol, Variable->name);
    value->data.alloc.repeat = symbol_list_append_value(value, value->name);
    if(value->data.alloc.repeat < 0){
        printf("[Koopa_parser_decl]: symbol_list_append_value error\n");
        abort();
    }
    dyn_list_push_linear(&Basic_block->value_dyn_list, value, 1);
    if(Variable->type == Variable_normal)
        return 0;
    struct Koopa_Value *store_value = Koopa_parser_temp_value(((struct Variable_with_init *)Variable)->init_value, &Basic_block->value_dyn_list);
    if(store_value == NULL){
        printf("[Koopa_parser_decl]: Koopa_parser_temp_value error\n");
        abort();
    }
    struct Koopa_Value *store_inst = Koopa_gen_store_value(value, store_value);
    if(store_inst == NULL){
        printf("[Koopa_parser_decl]: Koopa_gen_store_value error\n");
        abort();
    }
    dyn_list_push_linear(&Basic_block->value_dyn_list, store_inst, 1);
    return 0;
}

static int Koopa_parser_Stmt_assign(struct Stmt *ret_stmt, struct Koopa_Basic_block *Basic_block){
    struct assign *ret_assign = (struct assign *)ret_stmt;
    struct Koopa_Value *store_value = Koopa_parser_temp_value(ret_stmt->use_value, &Basic_block->value_dyn_list);
    if(store_value == NULL){
        printf("[Koopa_parser_Stmt_assign]: Koopa_parser_temp_value error\n");
        abort();
    }
    struct Koopa_Value *dest  = symbol_list_find_Variable(ret_assign->lvalue->name);
    if(dest == NULL){
        printf("[Koopa_parser_Stmt_assign]: symbol_list_find_Variable error; name: %s\n", ret_assign->lvalue->name);
        abort();
    }
    struct Koopa_Value *value = Koopa_gen_store_value(dest, store_value);
    if(value == NULL){
        printf("[Koopa_parser_Stmt_assign]: Koopa_gen_store_value error\n");
        abort();
    }
    dyn_list_push_linear(&Basic_block->value_dyn_list, value, 1);
    return 0;
}

static int Koopa_parser_Stmt_return(struct Stmt *stmt, struct Koopa_Basic_block *Basic_block){
    struct Koopa_Value *ret_value = NULL;
    if(stmt->use_value){
        ret_value = Koopa_parser_temp_value(stmt->use_value, &Basic_block->value_dyn_list);
        if(ret_value == NULL){
            printf("[Koopa_parser_Stmt_return]: Koopa_parser_temp_value error\n");
            abort();
        }
    }
    if(stmt->Statement_type == Statement_exp){
        if(ret_value && (ret_value->kind == KOOPA_SELF_RVT_INTEGER)){
            ret_value->name = get_temp_name();
            dyn_list_push_linear(&Basic_block->value_dyn_list, ret_value, 1);
            abort();
        }
        return 0;
    }
    struct Koopa_Value *value = malloc(sizeof(struct Koopa_Value));
    if(value == NULL){
        printf("[Koopa_parser_Stmt_return]: malloc error\n");
        abort();
    }
    value->kind = KOOPA_SELF_RVT_RETURN;
    value->data.Return.value = ret_value;
    if(ret_value)
        value->data.Return.ret_kind = ret_value->kind;
    else
        value->data.Return.ret_kind = KOOPA_SELF_RVT_INTEGER;
    dyn_list_push_linear(&Basic_block->value_dyn_list, value, 1);
    return 0;
}

static int Koopa_parser_stmt(struct Stmt *stmt, dynamic_list_t *koopa_block_list, struct Koopa_Basic_block **now_block);
static int Koopa_parser_block(struct Block *Block, dynamic_list_t *koopa_block_list, struct Koopa_Basic_block **now_block);

static dynamic_list_t while_entry_block_list;
static dynamic_list_t while_end_block_list;

static int Koopa_parser_while(struct while_block *while_block, dynamic_list_t *koopa_block_list, struct Koopa_Basic_block **now_block){
    int ret = 0;
    if((while_block->exp->type == Value_Integer) && (((struct Value_Integer *)while_block->exp)->integer)){
        uint32_t while_index = get_while_index();
        while_block->while_index = while_index;
        struct Koopa_Basic_block *while_loop_block = Koopa_gen_Basic_block("while_loop", while_index, koopa_block_list);
        if(while_loop_block == NULL){
            printf("[%s]: Koopa_gen_Basic_block error\n", __func__);
            abort();
        }
        dyn_list_push_linear(&while_entry_block_list, while_loop_block, 1);
        struct Koopa_Basic_block *while_end_block = Koopa_gen_Basic_block("while_end", while_index, koopa_block_list);
        if(while_end_block == NULL){
            printf("[%s]: Koopa_gen_Basic_block error\n", __func__);
            abort();
        }
        dyn_list_push_linear(&while_end_block_list, while_end_block, 1);
        struct Koopa_Value *while_entry_loop_value = Koopa_gen_jump_value(while_loop_block);
        if(while_entry_loop_value == NULL){
            printf("[%s]: Koopa_gen_jump_value error\n", __func__);
            abort();
        }
        dyn_list_push_linear(&(*now_block)->value_dyn_list, while_entry_loop_value, 1);
        *now_block = while_loop_block;
        if(while_block->while_Stmt){
            ret = Koopa_parser_stmt(while_block->while_Stmt, koopa_block_list, now_block);
            if(ret < 0){
                printf("[%s]: Koopa_parser_stmt error\n", __func__);
                abort();
            }
            if(ret == 0){
                struct Koopa_Value *while_leave_loop_value = Koopa_gen_jump_value(while_end_block);
                if(while_leave_loop_value == NULL){
                    printf("[%s]: Koopa_gen_jump_value error\n", __func__);
                    abort();
                }
                dyn_list_push_linear(&(*now_block)->value_dyn_list, while_leave_loop_value, 1);
            }
        }else{
            struct Koopa_Value *while_leave_loop_value = Koopa_gen_jump_value(while_end_block);
            if(while_leave_loop_value == NULL){
                printf("[%s]: Koopa_gen_jump_value error\n", __func__);
                abort();
            }
            dyn_list_push_linear(&(*now_block)->value_dyn_list, while_leave_loop_value, 1);
        }
        *now_block = while_end_block;
        return 0;
    }else if(while_block->exp->type == Value_Integer){
        return 0;
    }
    uint32_t while_index = get_while_index();
    while_block->while_index = while_index;
    struct Koopa_Basic_block *while_entry_block = Koopa_gen_Basic_block("while_entry", while_index, koopa_block_list);
    if(while_entry_block == NULL){
        printf("[%s]: Koopa_gen_Basic_block error\n", __func__);
        abort();
    }
    dyn_list_push_linear(&while_entry_block_list, while_entry_block, 1);
    struct Koopa_Basic_block *while_body_block = Koopa_gen_Basic_block("while_body", while_index, koopa_block_list);
    if(while_body_block == NULL){
        printf("[%s]: Koopa_gen_Basic_block error\n", __func__);
        abort();
    }
    struct Koopa_Basic_block *while_end_block = Koopa_gen_Basic_block("while_end", while_index, koopa_block_list);
    if(while_end_block == NULL){
        printf("[%s]: Koopa_gen_Basic_block error\n", __func__);
        abort();
    }
    dyn_list_push_linear(&while_end_block_list, while_end_block, 1);
    struct Koopa_Value *while_entry_jump_value = Koopa_gen_jump_value(while_entry_block);
    if(while_entry_jump_value == NULL){
        printf("[%s]: Koopa_gen_jump_value error\n", __func__);
        abort();
    }
    dyn_list_push_linear(&(*now_block)->value_dyn_list, while_entry_jump_value, 1);
    *now_block = while_entry_block;
    struct Koopa_Value *while_value = Koopa_parser_temp_value(while_block->exp, &while_entry_block->value_dyn_list);
    assert(while_value->kind != KOOPA_SELF_RVT_INTEGER);
    struct Koopa_Value *br_value = Koopa_gen_br_value(while_body_block, while_end_block, while_value);
    if(br_value == NULL){
        printf("[%s]: Koopa_gen_br_value eror\n", __func__);
        abort();
    }
    dyn_list_push_linear(&(*now_block)->value_dyn_list, br_value, 1);
    *now_block = while_body_block;
    if(while_block->while_Stmt != NULL){
        ret = Koopa_parser_stmt(while_block->while_Stmt, koopa_block_list, now_block);
        if(ret < 0){
            printf("[%s]: Koopa_parser_stmt error\n", __func__);
            abort();
        }
        if(ret == 0){
            struct Koopa_Value *while_body_jump_value = Koopa_gen_jump_value(while_entry_block);
            if(while_body_jump_value == NULL){
                printf("[%s]: Koopa_gen_jump_value error\n", __func__);
                abort();
            }
            dyn_list_push_linear(&(*now_block)->value_dyn_list, while_body_jump_value, 1);
        }
    }else{
        struct Koopa_Value *while_body_jump_value = Koopa_gen_jump_value(while_entry_block);
        if(while_body_jump_value == NULL){
            printf("[%s]: Koopa_gen_jump_value error\n", __func__);
            abort();
        }
        dyn_list_push_linear(&(*now_block)->value_dyn_list, while_body_jump_value, 1);
    }
    *now_block = while_end_block;
    return 0;
}

static int Koopa_parser_if(struct if_block *if_block, dynamic_list_t *koopa_block_list, struct Koopa_Basic_block **now_block){
    if((if_block->if_Stmt == NULL) && (if_block->else_Stmt == NULL)){
        if(if_block->exp->type != Value_Integer){
            struct Koopa_Value *if_value = Koopa_parser_temp_value(if_block->exp, &(*now_block)->value_dyn_list);
            assert(if_value);
        }
        return 0;
    }
    if((if_block->exp->type == Value_Integer) && (((struct Value_Integer *)if_block->exp)->integer) && if_block->if_Stmt){
        int if_block_ret = Koopa_parser_stmt(if_block->if_Stmt, koopa_block_list, now_block);
        if(if_block_ret < 0){
            printf("[%s]: Koopa_parser_stmt error\n", __func__);
            abort();
        }
        return if_block_ret;
    }else if((if_block->exp->type == Value_Integer) && (((struct Value_Integer *)if_block->exp)->integer)){
        return 0;
    }else if((if_block->exp->type == Value_Integer) && (if_block->else_Stmt)){
        int if_block_ret = Koopa_parser_stmt(if_block->else_Stmt, koopa_block_list, now_block);
        if(if_block_ret < 0){
            printf("[%s]: Koopa_parser_stmt error\n", __func__);
            abort();
        }
        return if_block_ret;
    }else if(if_block->exp->type == Value_Integer){
        return 0;
    }
    struct Koopa_Basic_block *normal_block = *now_block;
    struct Koopa_Value *if_value = Koopa_parser_temp_value(if_block->exp, &normal_block->value_dyn_list);
    assert(if_value->kind != KOOPA_SELF_RVT_INTEGER);
    uint32_t if_index = get_if_index();
    struct Koopa_Value *br_value = NULL;
    struct Koopa_Basic_block *if_then_block = NULL;
    struct Koopa_Basic_block *if_else_block = NULL;
    struct Koopa_Basic_block *if_then_final_block = NULL;
    struct Koopa_Basic_block *if_else_final_block = NULL;
    struct Koopa_Basic_block *if_end_block = NULL;
    struct Koopa_Basic_block *now_block_local = NULL;
    int if_stmt_ret = 0;
    int else_stmt_ret = 0;
    if(if_block->if_Stmt != NULL){
        if_then_block = Koopa_gen_Basic_block("if_then", if_index, koopa_block_list);
        if(if_then_block == NULL){
            printf("[Koopa_parser_block]: Koopa_gen_Basic_block error\n");
            abort();
        }
        now_block_local = if_then_block;
        if_stmt_ret = Koopa_parser_stmt(if_block->if_Stmt, koopa_block_list, &now_block_local);
        if(if_stmt_ret < 0){
            printf("[%s]: Koopa_parser_stmt error\n", __func__);
            abort();
        }
        if_then_final_block = now_block_local;
    }
    if(if_block->else_Stmt != NULL){
        if_else_block = Koopa_gen_Basic_block("if_else", if_index, koopa_block_list);
        if(if_else_block == NULL){
            printf("[Koopa_parser_block]: Koopa_gen_Basic_block error\n");
            abort();
        }
        now_block_local = if_else_block;
        else_stmt_ret = Koopa_parser_stmt(if_block->else_Stmt, koopa_block_list, &now_block_local);
        if(else_stmt_ret < 0){
            printf("[%s]: Koopa_parser_stmt error\n", __func__);
            abort();
        }
        if_else_final_block = now_block_local;
    }
    if_end_block = Koopa_gen_Basic_block("if_end", if_index, koopa_block_list);
    if(if_end_block == NULL){
        printf("[%s]: Koopa_gen_Basic_block error\n", __func__);
        abort();
    }
    if((if_block->if_Stmt != NULL) && (if_stmt_ret == 0)){
        struct Koopa_Value *if_then_jump_value = Koopa_gen_jump_value(if_end_block);
        if(if_then_jump_value == NULL){
            printf("[%s]: Koopa_gen_jump_value error\n", __func__);
            abort();
        }
        dyn_list_push_linear(&if_then_final_block->value_dyn_list, if_then_jump_value, 1);
    }
    if((if_block->else_Stmt != NULL) && (else_stmt_ret == 0)){
        struct Koopa_Value *if_else_jump_value = Koopa_gen_jump_value(if_end_block);
        if(if_else_jump_value == NULL){
            printf("[%s]: Koopa_gen_jump_value error\n", __func__);
            abort();
        }
        dyn_list_push_linear(&if_else_final_block->value_dyn_list, if_else_jump_value, 1);
    }
    if((if_block->if_Stmt != NULL) && (if_block->else_Stmt != NULL))
        br_value = Koopa_gen_br_value(if_then_block, if_else_block, if_value);
    else if(if_block->if_Stmt != NULL)
        br_value = Koopa_gen_br_value(if_then_block, if_end_block, if_value);
    else
        br_value = Koopa_gen_br_value(if_end_block, if_else_block, if_value);
    if(br_value == NULL){
        printf("[%s]: Koopa_gen_br_value eror\n", __func__);
        abort();
    }
    dyn_list_push_linear(&normal_block->value_dyn_list, br_value, 1);
    *now_block = if_end_block;
    return 0;
}

static int Koopa_parser_stmt(struct Stmt *stmt, dynamic_list_t *koopa_block_list, struct Koopa_Basic_block **now_block){
    struct Break *Break = (struct Break *)stmt;
    struct Variable *Variable = (struct Variable *)stmt;
    struct if_block *if_block = (struct if_block *)stmt;
    struct sub_block *sub_block = (struct sub_block *)stmt;
    struct while_block *while_block = (struct while_block *)stmt;
    int ret = 0;
    switch (stmt->Statement_type) {
        case Statement_break:;
        case Statement_continue:;
            struct Koopa_Basic_block *while_basic_block = NULL;
            assert(Break->while_block);
            if(stmt->Statement_type == Statement_break)
                while_basic_block = dyn_list_get_value(&while_end_block_list, Break->while_block->while_index);
            else
                while_basic_block = dyn_list_get_value(&while_entry_block_list, Break->while_block->while_index);
            assert(while_basic_block);
            struct Koopa_Value *break_continue_jump_value = Koopa_gen_jump_value(while_basic_block);
            if(break_continue_jump_value == NULL){
                printf("[%s]: Koopa_gen_jump_value error\n", __func__);
                abort();
            }
            dyn_list_push_linear(&(*now_block)->value_dyn_list, break_continue_jump_value, 1);
            return 1;
        case Statement_while_block:;
            ret = Koopa_parser_while(while_block, koopa_block_list, now_block);
            if(ret < 0){
                printf("[%s]: Koopa_parser_while error\n", __func__);
                abort();
            }
            return ret;
        case Statement_if_block:;
            ret = Koopa_parser_if(if_block, koopa_block_list, now_block);
            if(ret < 0){
                printf("[%s]: Koopa_parser_if error\n", __func__);
                abort();
            }
            return ret;
        case Statement_sub_block:;
            ret = symbol_list_append_sub_block();
            if(ret != 0){
                printf("[%s]: symbol_list_append_sub_block error\n", __func__);
                abort();
            }
            int sub_block_ret = Koopa_parser_block(sub_block->sub_block, koopa_block_list, now_block);
            if(sub_block_ret < 0){
                printf("[%s]: Koopa_parser_block error\n", __func__);
                abort();
            }
            ret = symbol_list_del_sub_block();
            if(ret != 0){
                printf("[%s]: symbol_list_del_sub_block error\n", __func__);
                abort();
            }
            return sub_block_ret;
        case Statement_Variable:
            ret = Koopa_parser_decl(Variable, *now_block);
            if(ret != 0){
                printf("[Koopa_parser_block]: Koopa_parser_decl error \n");
                abort();
            }
            break;
        case Statement_assign:
            ret = Koopa_parser_Stmt_assign(stmt, *now_block);
            if(ret != 0){
                printf("[Koopa_parser_block]: Koopa_parser_Stmt_assign error \n");
                abort();
            }
            break;
        case Statement_exp:
        case Statement_return:
            ret = Koopa_parser_Stmt_return(stmt, *now_block);
            if(ret != 0){
                printf("[Koopa_parser_block]: Koopa_parser_Stmt_return error \n");
                abort();
            }
            if(stmt->Statement_type == Statement_return)
                return 1;
            break;
        default:
            printf("Unkown type error \n");
            abort();
    }
    return 0;
}

static int Koopa_parser_block(struct Block *Block, dynamic_list_t *koopa_block_list, struct Koopa_Basic_block **now_block){
    void **objp = NULL;
    dyn_list_for_each(&Block->stmt, objp){
        struct Stmt *stmt = (struct Stmt *)(*objp);
        int ret = Koopa_parser_stmt(stmt, koopa_block_list, now_block);
        if(ret < 0){
            printf("[%s]: Koopa_parser_stmt error\n", __func__);
            abort();
        }
        if(ret)
            return ret;
    }
    return 0;
}

static int Koopa_parser_func_def_list(dynamic_list_t *funcdef_list, dynamic_list_t *koopa_funcdef_list){
    void **objp = NULL;
    dyn_list_for_each(funcdef_list, objp){
        temp_index_clear();
        dyn_list_init(&while_entry_block_list);
        dyn_list_init(&while_end_block_list);
        struct FuncDef *funcdef = (struct FuncDef *)(*objp);
        struct Koopa_Function *func_def = malloc(sizeof(struct Koopa_Function));
        if(func_def == NULL){
            printf("[%s]: malloc error\n", __func__);
            abort();
        }
        func_def->name = (char *)koopa_copy_name(name_symbol, funcdef->name);
        if(func_def->name == NULL){
            printf("[Koopa_parser_func_def_list]: koopa_copy_name error\n");
            abort();
        }
        int ret = symbol_list_append_func(func_def, func_def->name);
        if(ret != 0){
            printf("[Koopa_parser_func_def_list]: symbol_list_append_func error\n");
            abort();
        }
        func_def->type = AST2Koopa_type(funcdef->type);
        dyn_list_init(&func_def->paramter_dyn_list);
        ret = Koopa_parser_parameter(&funcdef->parameter, &func_def->paramter_dyn_list);
        if(ret != 0){
            printf("[%s]: Koopa_parser_parameter error\n", __func__);
            abort();
        }
        dyn_list_init(&func_def->block_dyn_list);
        dyn_list_push_linear(koopa_funcdef_list, func_def, 1);
        if(!funcdef->block)
            continue;
        struct Koopa_Basic_block *Basic_block = Koopa_gen_Basic_block("entry", 0, &func_def->block_dyn_list);
        if(Basic_block == NULL){
            printf("[Koopa_parser_block]: Koopa_gen_Basic_block error\n");
            abort();
        }
        void **objp2 = NULL;
        dyn_list_for_each(&func_def->paramter_dyn_list, objp2){
            struct Koopa_Paramter *parameter = (struct Koopa_Paramter *)(*objp2);
            struct Koopa_Value *alloc_value = malloc(sizeof(struct Koopa_Value));
            if(alloc_value == NULL){
                printf("[Koopa_parser_decl]: malloc error\n");
                abort();
            }
            alloc_value->kind = KOOPA_SELF_RVT_ALLOC;
            alloc_value->name = strdup(parameter->name);
            alloc_value->data.alloc.repeat = symbol_list_append_value(alloc_value, alloc_value->name);
            if(alloc_value->data.alloc.repeat != 0){
                printf("[%s]: symbol_list_append_value error\n", __func__);
                abort();
            }
            dyn_list_push_linear(&Basic_block->value_dyn_list, alloc_value, 1);
            parameter->value = malloc(sizeof(struct Koopa_Value));
            if(parameter->value == NULL){
                printf("[%s]: malloc error\n", __func__);
                abort();
            }
            parameter->value->kind = KOOPA_SELF_RVT_FUNC_ARG_REF;
            parameter->value->name = alloc_value->name;
            struct Koopa_Value *store_inst = Koopa_gen_store_value(alloc_value, parameter->value);
            if(store_inst == NULL){
                printf("[%s]: Koopa_gen_store_value error\n", __func__);
                abort();
            }
            dyn_list_push_linear(&Basic_block->value_dyn_list, store_inst, 1);
        }
        ret = Koopa_parser_block(funcdef->block, &func_def->block_dyn_list, &Basic_block);
        if(ret < 0){
            printf("[%s]: Koopa_parser_block error, ret: %d\n", __func__, ret);
            abort();
        }
        if((ret == 0) && (funcdef->type->type != type_void)){
            printf("ERROR: func %s has not reutrn Stmt\n", funcdef->name);
            abort();
        }
        if(ret == 0){
            struct Koopa_Value *return_stmt = malloc(sizeof(struct Koopa_Value));
            if(return_stmt == NULL){
                printf("[%s]: malloc error\n", __func__);
                abort();
            }
            return_stmt->kind = KOOPA_SELF_RVT_RETURN;
            return_stmt->data.Return.value = NULL;
            return_stmt->data.Return.ret_kind = KOOPA_SELF_RVT_INTEGER;
            dyn_list_push_linear(&Basic_block->value_dyn_list, return_stmt, 1);
        }
        dyn_list_del(&while_entry_block_list);
        dyn_list_del(&while_end_block_list);
    }
    return 0;
}

int Koopa_self_Program_parser(struct CompUnitAST *ast, struct Koopa_Program **Programp){
    symbol_list_init();
    struct Koopa_Program *Program = malloc(sizeof(struct Koopa_Program));
    if(Programp == NULL)
        return -1;
    dyn_list_init(&Program->global_value.value_dyn_list);
    int ret = Koopa_parser_global_value(ast, &Program->global_value);
    if(ret != 0)
        return -1;
    dyn_list_init(&Program->func_list.func_dyn_list);
    ret = Koopa_parser_func_def_list(&ast->funcdef, &Program->func_list.func_dyn_list);
    if(ret != 0)
        return -1;
    *Programp = Program;
    symbol_list_del();
    return 0;
}

static void Koopa_self_type_destory(struct Koopa_type *type){
    if(type->type == KOOPA_SELF_RTT_POINTER){
        struct Koopa_type_point *point = (struct Koopa_type_point *)type;
        Koopa_self_type_destory(point->basic_type);
    }
    if(type->type == KOOPA_SELF_RTT_ARRAY){
        struct Koopa_type_array *array = (struct Koopa_type_array *)type;
        Koopa_self_type_destory(array->basic_type);
    }
    free(type);
}

static void Koopa_self_value_destory(struct Koopa_Value *value){
    switch (value->kind) {
        case KOOPA_SELF_RVT_RETURN:
            if(value->data.Return.value && (value->data.Return.ret_kind == KOOPA_SELF_RVT_INTEGER))
                Koopa_self_value_destory(value->data.Return.value);
            break;
        case KOOPA_SELF_RVT_ALLOC:
        case KOOPA_SELF_RVT_INTEGER:
            free((void *)value->name);
            break;
        case KOOPA_SELF_RVT_BINARY:
            Koopa_self_value_destory(value->data.Operation.left);
            Koopa_self_value_destory(value->data.Operation.right);
            free((void *)value->name);
            break;
        case KOOPA_SELF_RVT_CALL:;
            void **objp = NULL;
            dyn_list_for_each(&value->data.call.paramter_list, objp){
                struct Koopa_Value *param_value = (struct Koopa_Value *)(*objp);
                Koopa_self_value_destory(param_value);
            }
            dyn_list_del(&value->data.call.paramter_list);
        case KOOPA_SELF_RVT_LOAD:
            free((void *)value->name);
            break;
        case KOOPA_SELF_RVT_STORE:
            if(value->data.store.store_kind == KOOPA_SELF_RVT_INTEGER)
                Koopa_self_value_destory(value->data.store.value);
            break;
        case KOOPA_SELF_RVT_GLOBAL_ALLOC:
            free((void *)value->name);
            Koopa_self_value_destory(value->data.global_alloc.init);
        case KOOPA_SELF_RVT_JUMP:
        case KOOPA_SELF_RVT_BRANCH:
        case KOOPA_SELF_RVT_ZERO_INIT:
        case KOOPA_SELF_RVT_FUNC_ARG_REF:
            break;
        case KOOPA_SELF_RVT_UNDEF:
        case KOOPA_SELF_RVT_AGGREGATE:
        case KOOPA_SELF_RVT_BLOCK_ARG_REF:
        case KOOPA_SELF_RVT_GET_PTR:
        case KOOPA_SELF_RVT_GET_ELEM_PTR:
        default:
            printf("[Koopa_self_value_destory]: Unsupport type error\n");
            abort();
    }
    free(value);
}

static void Koopa_self_global_value_destory(struct Koopa_Global_Values *global_value){
    void **objp;
    dyn_list_for_each(&global_value->value_dyn_list, objp){
        struct Koopa_Value *value = (struct Koopa_Value *)(*objp);
        Koopa_self_value_destory(value);
    }
    dyn_list_del(&global_value->value_dyn_list);
}

static void Koopa_self_block_destory(struct Koopa_Basic_block *Block){
    free((void *)Block->name);
    void **objp;
    dyn_list_for_each(&Block->value_dyn_list, objp){
        struct Koopa_Value *value = (struct Koopa_Value *)(*objp);
        Koopa_self_value_destory(value);
    }
    dyn_list_del(&Block->value_dyn_list);
    free(Block);
}

static void Koopa_self_param_destory(struct Koopa_Paramter *param){
    free((void *)param->name);
    Koopa_self_type_destory(param->type);
    if(param->value)
        Koopa_self_value_destory(param->value);
    free(param);
}

static void Koopa_self_func_def_destory(struct Koopa_Function *func){
    free(func->name);
    Koopa_self_type_destory(func->type);
    void **objp;
    dyn_list_for_each(&func->paramter_dyn_list, objp){
        struct Koopa_Paramter *param = (struct Koopa_Paramter *)(*objp);
        Koopa_self_param_destory(param);
    }
    dyn_list_del(&func->paramter_dyn_list);
    dyn_list_for_each(&func->block_dyn_list, objp){
        struct Koopa_Basic_block *Block = (struct Koopa_Basic_block *)(*objp);
        Koopa_self_block_destory(Block);
    }
    dyn_list_del(&func->block_dyn_list);
    free(func);
}

static void Koopa_self_func_list_destory(struct Koopa_Func_list *func_list){
    void **objp;
    dyn_list_for_each(&func_list->func_dyn_list, objp){
        struct Koopa_Function *func = (struct Koopa_Function *)(*objp);
        Koopa_self_func_def_destory(func);
    }
    dyn_list_del(&func_list->func_dyn_list);
}

void Koopa_self_Program_destory(struct Koopa_Program *Program){
    if(Program == NULL){
        printf("[Koopa_self_Program_destory]: Program is NULL\n");
        abort();
    }
    Koopa_self_global_value_destory(&Program->global_value);
    Koopa_self_func_list_destory(&Program->func_list);
    free(Program);
}

static void Koopa_self_type_dump(struct Koopa_type *type, FILE *outfile){
    switch (type->type) {
        case KOOPA_SELF_RTT_INT32:
            fprintf(outfile, "i32");
            return;
        case KOOPA_SELF_RTT_POINTER:
            fprintf(outfile, "*");
            Koopa_self_type_dump(((struct Koopa_type_point *)type)->basic_type, outfile);
            return;
        case KOOPA_SELF_RTT_ARRAY:
        case KOOPA_SELF_RTT_UNIT:
        default:
            abort();
    }
}

static void Koopa_self_integer_value_dump(struct Koopa_Value *value, FILE *outfile){
    fprintf(outfile, "%d", value->data.Integer.value);
}

static void Koopa_self_value_dump(struct Koopa_Value *value, FILE *outfile);
static void Koopa_self_binary_value_dump(struct Koopa_Value *value, FILE *outfile);

static void Koopa_self_logic_value_dump(struct Koopa_Value *value, FILE *outfile){
    uint8_t and_left_ne_0 = ((value->data.Operation.left->kind == KOOPA_SELF_RVT_INTEGER) && 
        (value->data.Operation.op_type == Value_op_logic_and) && (value->data.Operation.left->data.Integer.value != 0));
    uint8_t  or_left_eq_0 = ((value->data.Operation.left->kind == KOOPA_SELF_RVT_INTEGER) && 
        (value->data.Operation.op_type == Value_op_logic_or)  && (value->data.Operation.left->data.Integer.value == 0));
    if(and_left_ne_0 || or_left_eq_0){
        Koopa_self_value_dump(value->data.Operation.right, outfile);
        dump_indent(outfile, 2); fprintf(outfile, "%s = ne %s, 0\n", value->name, value->data.Operation.right->name);
        return;
    }
    uint32_t logic_index = 0;
    if(value->data.Operation.op_type == Value_op_logic_and)
        logic_index = get_and_index();
    else
        logic_index = get_or_index();
    Koopa_self_value_dump(value->data.Operation.left, outfile);
    dump_indent(outfile, 2);
    if(value->data.Operation.op_type == Value_op_logic_and){
        fprintf(outfile, "%%logic_and_result_%d = alloc i32\n", logic_index);
        dump_indent(outfile, 2);
        fprintf(outfile, "store 0, %%logic_and_result_%d\n", logic_index);
        dump_indent(outfile, 2);
        fprintf(outfile, "br %s, %%logic_and_%d, %%logic_and_end_%d\n", value->data.Operation.left->name, logic_index, logic_index);
        dump_indent(outfile, 1);
        fprintf(outfile, "%%logic_and_%d:\n", logic_index);
    }
    else{
        fprintf(outfile, "%%logic_or_result_%d = alloc i32\n", logic_index);
        dump_indent(outfile, 2);
        fprintf(outfile, "store 1, %%logic_or_result_%d\n", logic_index);
        dump_indent(outfile, 2);
        fprintf(outfile, "br %s, %%logic_or_end_%d, %%logic_or_%d\n", value->data.Operation.left->name, logic_index, logic_index);
        dump_indent(outfile, 1);
        fprintf(outfile, "%%logic_or_%d:\n", logic_index);
    }
    if(value->data.Operation.right->kind != KOOPA_SELF_RVT_INTEGER){
        const char *name = get_temp_name();
        Koopa_self_value_dump(value->data.Operation.right, outfile);
        dump_indent(outfile, 2);
        fprintf(outfile, "%s = ne %s, 0\n", name, value->data.Operation.right->name);
        dump_indent(outfile, 2);
        if(value->data.Operation.op_type == Value_op_logic_and)
            fprintf(outfile, "store %s, %%logic_and_result_%d\n", name, logic_index);
        else
            fprintf(outfile, "store %s, %%logic_or_result_%d\n", name, logic_index);
        free((void *)name);
    }else{
        dump_indent(outfile, 2);
        if(value->data.Operation.right->data.Integer.value)
            fprintf(outfile, "store 1, %%logic_and_result_%d\n", logic_index);
        else
            fprintf(outfile, "store 0, %%logic_or_result_%d\n", logic_index);
    }
    dump_indent(outfile, 2);
    if(value->data.Operation.op_type == Value_op_logic_and)
        fprintf(outfile, "jump %%logic_and_end_%d\n", logic_index);
    else
        fprintf(outfile, "jump %%logic_or_end_%d\n", logic_index);
    dump_indent(outfile, 1);
    if(value->data.Operation.op_type == Value_op_logic_and)
        fprintf(outfile, "%%logic_and_end_%d:\n", logic_index);
    else
        fprintf(outfile, "%%logic_or_end_%d:\n", logic_index);
    dump_indent(outfile, 2);
    if(value->data.Operation.op_type == Value_op_logic_and)
        fprintf(outfile, "%s = load %%logic_and_result_%d\n", value->name, logic_index);
    else
        fprintf(outfile, "%s = load %%logic_or_result_%d\n", value->name, logic_index);
}

static void Koopa_self_binary_value_dump(struct Koopa_Value *value, FILE *outfile){
    if((value->data.Operation.op_type == Value_op_logic_and) || (value->data.Operation.op_type == Value_op_logic_or)){
        Koopa_self_logic_value_dump(value, outfile);
        return;
    }
    if(value->data.Operation.left_kind != KOOPA_SELF_RVT_INTEGER)
        Koopa_self_value_dump(value->data.Operation.left, outfile);
    if(value->data.Operation.right_kind != KOOPA_SELF_RVT_INTEGER)
        Koopa_self_value_dump(value->data.Operation.right, outfile);
    dump_indent(outfile, 2); 
    fprintf(outfile, "%s = %s ", value->name, op2str(value->data.Operation.op_type));
    if(value->data.Operation.left->kind == KOOPA_SELF_RVT_INTEGER)
        fprintf(outfile, "%d, ", value->data.Operation.left->data.Integer.value);
    else
        fprintf(outfile, "%s, ", value->data.Operation.left->name);
    if(value->data.Operation.right->kind == KOOPA_SELF_RVT_INTEGER)
        fprintf(outfile, "%d\n", value->data.Operation.right->data.Integer.value);
    else
        fprintf(outfile, "%s\n", value->data.Operation.right->name);
}

static void Koopa_self_global_alloc_value_dump(struct Koopa_Value *value, FILE *outfile){
    fprintf(outfile, "global %s_0 = alloc i32, ", value->name);
    Koopa_self_value_dump(value->data.global_alloc.init, outfile);
    fprintf(outfile, "\n");
}

static void Koopa_self_alloc_value_dump(struct Koopa_Value *value, FILE *outfile){
    dump_indent(outfile, 2); fprintf(outfile, "%s_%d = alloc i32\n", value->name, value->data.alloc.repeat);
}

static void Koopa_self_load_value_dump(struct Koopa_Value *value, FILE *outfile){
    int repeat = (value->data.load.src->kind == KOOPA_SELF_RVT_GLOBAL_ALLOC) ? 0 : value->data.load.src->data.alloc.repeat;
    dump_indent(outfile, 2); fprintf(outfile, "%s = load %s_%d\n", value->name, value->data.load.src->name, repeat);
}

static void Koopa_self_store_value_dump(struct Koopa_Value *value, FILE *outfile){
    dump_indent(outfile, 2); 
    int repeat = (value->data.store.dest->kind == KOOPA_SELF_RVT_GLOBAL_ALLOC) ? 0 : value->data.store.dest->data.alloc.repeat;
    if(value->data.store.value->kind == KOOPA_SELF_RVT_INTEGER)
        fprintf(outfile, "store %d, %s_%d\n", value->data.store.value->data.Integer.value, value->data.store.dest->name, repeat);
    else
        fprintf(outfile, "store %s, %s_%d\n", value->data.store.value->name, value->data.store.dest->name, repeat);
}

static void Koopa_self_zero_init_value_dump(struct Koopa_Value *value, FILE *outfile){
    assert(value->kind == KOOPA_SELF_RVT_ZERO_INIT);
    fprintf(outfile, "zeroinit");
}

static void Koopa_self_branch_value_dump(struct Koopa_Value *value, FILE *outfile){
    dump_indent(outfile, 2); fprintf(outfile, "br %s, %s, %s\n", value->data.branch.br_value->name, value->data.branch.true_Basic_block->name, value->data.branch.false_Basic_block->name);
}

static void Koopa_self_jump_value_dump(struct Koopa_Value *value, FILE *outfile){
    dump_indent(outfile, 2); fprintf(outfile, "jump %s\n", value->data.jump.Basic_block->name);
}

static void Koopa_self_call_value_dump(struct Koopa_Value *value, FILE *outfile){
    void **objp = NULL;
    dyn_list_for_each(&value->data.call.paramter_list, objp){
        struct Koopa_Value *param_value = (struct Koopa_Value *)(*objp);
        if(param_value->kind != KOOPA_SELF_RVT_INTEGER)
            Koopa_self_value_dump(param_value, outfile);
    }
    dump_indent(outfile, 2); 
    if(value->name)
        fprintf(outfile, "%s = ", value->name);
    fprintf(outfile, "call %s(", value->data.call.call_func->name);
    int dot_cnt = 0;
    dyn_list_for_each(&value->data.call.paramter_list, objp){
        if(dot_cnt != 0)
            fprintf(outfile, ", ");
        struct Koopa_Value *param_value = (struct Koopa_Value *)(*objp);
        if(param_value->kind != KOOPA_SELF_RVT_INTEGER)
            fprintf(outfile, "%s", param_value->name);
        else
            fprintf(outfile, "%d", param_value->data.Integer.value);
        dot_cnt++;
    }
    fprintf(outfile, ")\n");
}

static void Koopa_self_ret_value_dump(struct Koopa_Value *value, FILE *outfile){
    if(value->data.Return.value == NULL){
        dump_indent(outfile, 2); fprintf(outfile, "ret\n");
        return;
    }
    switch (value->data.Return.value->kind) {
        case KOOPA_SELF_RVT_INTEGER:
            dump_indent(outfile, 2); fprintf(outfile, "ret %d\n", value->data.Return.value->data.Integer.value);
            return;
        case KOOPA_SELF_RVT_LOAD:
        case KOOPA_SELF_RVT_CALL:
        case KOOPA_SELF_RVT_BINARY:
            dump_indent(outfile, 2); fprintf(outfile, "ret %s\n", value->data.Return.value->name);
            return;
        case KOOPA_SELF_RVT_RETURN:
        case KOOPA_SELF_RVT_ZERO_INIT:
        case KOOPA_SELF_RVT_UNDEF:
        case KOOPA_SELF_RVT_AGGREGATE:
        case KOOPA_SELF_RVT_FUNC_ARG_REF:
        case KOOPA_SELF_RVT_BLOCK_ARG_REF:
        case KOOPA_SELF_RVT_ALLOC:
        case KOOPA_SELF_RVT_GLOBAL_ALLOC:
        case KOOPA_SELF_RVT_STORE:
        case KOOPA_SELF_RVT_GET_PTR:
        case KOOPA_SELF_RVT_GET_ELEM_PTR:
        case KOOPA_SELF_RVT_BRANCH:
        case KOOPA_SELF_RVT_JUMP:
        default:
            printf("[return]: Unsupport type error\n");
            abort();
            break;
    }
}

static void Koopa_self_value_dump(struct Koopa_Value *value, FILE *outfile){
    switch (value->kind) {
        case KOOPA_SELF_RVT_INTEGER:
            Koopa_self_integer_value_dump(value, outfile);
            return;
        case KOOPA_SELF_RVT_BINARY:
            Koopa_self_binary_value_dump(value, outfile);
            return;
        case KOOPA_SELF_RVT_RETURN:
            Koopa_self_ret_value_dump(value, outfile);
            return;
        case KOOPA_SELF_RVT_GLOBAL_ALLOC:
            Koopa_self_global_alloc_value_dump(value, outfile);
            return;
        case KOOPA_SELF_RVT_ALLOC:
            Koopa_self_alloc_value_dump(value, outfile);
            return;
        case KOOPA_SELF_RVT_LOAD:
            Koopa_self_load_value_dump(value, outfile);
            return;
        case KOOPA_SELF_RVT_STORE:
            Koopa_self_store_value_dump(value, outfile);
            return;
        case KOOPA_SELF_RVT_BRANCH:
            Koopa_self_branch_value_dump(value, outfile);
            return;
        case KOOPA_SELF_RVT_JUMP:
            Koopa_self_jump_value_dump(value, outfile);
            return;
        case KOOPA_SELF_RVT_CALL:
            Koopa_self_call_value_dump(value, outfile);
            return;
        case KOOPA_SELF_RVT_ZERO_INIT:
            Koopa_self_zero_init_value_dump(value, outfile);
            return;
        case KOOPA_SELF_RVT_UNDEF:
        case KOOPA_SELF_RVT_AGGREGATE:
        case KOOPA_SELF_RVT_FUNC_ARG_REF:
        case KOOPA_SELF_RVT_BLOCK_ARG_REF:
        case KOOPA_SELF_RVT_GET_PTR:
        case KOOPA_SELF_RVT_GET_ELEM_PTR:
        default:
            printf("[value]: Unsupport type error\n");
            abort();
            break;
    }
}

static void Koopa_self_global_value_dump(struct Koopa_Global_Values *global_value, FILE *outfile){
    void **objp;
    dyn_list_for_each(&global_value->value_dyn_list, objp){
        struct Koopa_Value *value = (struct Koopa_Value *)(*objp);
        Koopa_self_value_dump(value, outfile);
    }
}

static void Koopa_self_block_dump(struct Koopa_Basic_block *Block, FILE *outfile){
    dump_indent(outfile, 1); fprintf(outfile, "%s:\n", Block->name);
    void **objp;
    dyn_list_for_each(&Block->value_dyn_list, objp){
        struct Koopa_Value *value = (struct Koopa_Value *)(*objp);
        Koopa_self_value_dump(value, outfile);
    }
}

static void Koopa_self_param_dump(struct Koopa_Paramter *param, FILE *outfile){
    fprintf(outfile, "%s: ", param->name);
    Koopa_self_type_dump(param->type, outfile);
}

static void Koopa_self_func_def_dump(struct Koopa_Function *func, FILE *outfile){
    if(dyn_list_has_value(&func->block_dyn_list))
        fprintf(outfile, "fun %s(", func->name);
    else
        fprintf(outfile, "decl %s(", func->name);
    void **objp;
    int dot_cnt = 0;
    dyn_list_for_each(&func->paramter_dyn_list, objp){
        if(dot_cnt != 0)
            fprintf(outfile, ", ");
        struct Koopa_Paramter *param = (struct Koopa_Paramter *)(*objp);
        if(dyn_list_has_value(&func->block_dyn_list))
            Koopa_self_param_dump(param, outfile);
        else
            Koopa_self_type_dump(param->type, outfile);
        dot_cnt++;
    }
    if(func->type->type != KOOPA_SELF_RTT_UNIT){
        fprintf(outfile, "): ");
        Koopa_self_type_dump(func->type, outfile);
    }else{
        fprintf(outfile, ")");
    }
    if(dyn_list_has_value(&func->block_dyn_list))
        fprintf(outfile, " {\n");
    else{
        fprintf(outfile, "\n");
        return;
    }
    dyn_list_for_each(&func->block_dyn_list, objp){
        struct Koopa_Basic_block *Block = (struct Koopa_Basic_block *)(*objp);
        Koopa_self_block_dump(Block, outfile);
    }
    fprintf(outfile, "}\n");
}

static void Koopa_self_func_list_dump(struct Koopa_Func_list *func_list, FILE *outfile){
    void **objp;
    dyn_list_for_each(&func_list->func_dyn_list, objp){
        struct Koopa_Function *func = (struct Koopa_Function *)(*objp);
        Koopa_self_func_def_dump(func, outfile);
    }
}

void Koopa_self_Program_dump(struct Koopa_Program *Program, FILE *outfile){
    if(Program == NULL){
        printf("[Koopa_self_Program_dump]: Program is NULL\n");
        abort();
    }
    Koopa_self_global_value_dump(&Program->global_value, outfile);
    Koopa_self_func_list_dump(&Program->func_list, outfile);
}
