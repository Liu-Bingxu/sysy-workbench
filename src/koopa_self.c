#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "util.h"
#include "koopa_self.h"

static struct Koopa_type *Koopa_gen_i32_type(void){
    struct Koopa_type *type = malloc(sizeof(struct Koopa_type));
    assert(type);
    type->type = KOOPA_SELF_RTT_INT32;
    return type;
}

static struct Koopa_type *typedup(struct Koopa_type *ty){
    switch (ty->type) {
        case KOOPA_SELF_RTT_INT32:;
            struct Koopa_type *type = Koopa_gen_i32_type();
            assert(type);
            return type;
        case KOOPA_SELF_RTT_POINTER:;
            struct Koopa_type_point *point_type = malloc(sizeof(struct Koopa_type_point));
            assert(point_type);
            point_type->type = KOOPA_SELF_RTT_POINTER;
            struct Koopa_type *point_sub_type = typedup(((struct Koopa_type_point *)ty)->basic_type);
            assert(point_sub_type);
            point_type->basic_type = point_sub_type;
            return (struct Koopa_type *)point_type;
        case KOOPA_SELF_RTT_UNIT:;
            struct Koopa_type *void_type = malloc(sizeof(struct Koopa_type));
            assert(void_type);
            void_type->type = KOOPA_SELF_RTT_UNIT;
            return void_type;
        case KOOPA_SELF_RTT_ARRAY:;
            struct Koopa_type_array *array_type = malloc(sizeof(struct Koopa_type_array));
            assert(array_type);
            array_type->type = KOOPA_SELF_RTT_ARRAY;
            struct Koopa_type *arary_sub_type = typedup(((struct Koopa_type_array *)ty)->basic_type);
            assert(arary_sub_type);
            array_type->basic_type = arary_sub_type;
            array_type->len = ((struct Koopa_type_array *)ty)->len;
            return (struct Koopa_type *)array_type;
        default:
            printf("[%s]: Unkown type error\n", __func__);
            assert(0);
    }
}

static struct Koopa_type *AST2Koopa_type(struct FuncType *ast_type){
    switch (ast_type->type) {
        case type_i32:;
            struct Koopa_type *type = Koopa_gen_i32_type();
            assert(type);
            return type;
        case type_point:;
            struct Koopa_type_point *point_type = malloc(sizeof(struct Koopa_type_point));
            assert(point_type);
            point_type->type = KOOPA_SELF_RTT_POINTER;
            struct Koopa_type *point_sub_type = AST2Koopa_type(ast_type->data.point.sub_type);
            assert(point_sub_type);
            point_type->basic_type = point_sub_type;
            return (struct Koopa_type *)point_type;
        case type_void:;
            struct Koopa_type *void_type = malloc(sizeof(struct Koopa_type));
            assert(void_type);
            void_type->type = KOOPA_SELF_RTT_UNIT;
            return void_type;
        case type_array:;
            struct Koopa_type_array *array_type = malloc(sizeof(struct Koopa_type_array));
            assert(array_type);
            array_type->type = KOOPA_SELF_RTT_ARRAY;
            struct Koopa_type *arary_sub_type = AST2Koopa_type(ast_type->data.point.sub_type);
            assert(arary_sub_type);
            array_type->basic_type = arary_sub_type;
            assert(ast_type->data.array.len->type == Value_Integer);
            array_type->len = (uint64_t)((struct Value_Integer *)ast_type->data.array.len)->integer;
            return (struct Koopa_type *)array_type;
        default:
            printf("[%s]: Unkown type error\n", __func__);
            assert(0);
    }
}

static struct Koopa_Value *Koopa_gen_integer_value(int value){
    struct Koopa_Value *integer_value = malloc(sizeof(struct Koopa_Value));
    assert(integer_value);
    integer_value->name = NULL;
    integer_value->kind = KOOPA_SELF_RVT_INTEGER;
    integer_value->data.Integer.value  = value;
    return integer_value;
}

static struct Koopa_Value *Koopa_gen_alloc_value(const char *name, struct Koopa_type *type){
    struct Koopa_Value *alloc_value = malloc(sizeof(struct Koopa_Value));
    assert(alloc_value);
    alloc_value->name = name;
    alloc_value->kind = KOOPA_SELF_RVT_ALLOC;
    alloc_value->data.alloc.type = type;
    alloc_value->data.alloc.repeat = symbol_list_append_value(alloc_value, alloc_value->name);
    assert(alloc_value->data.alloc.repeat >= 0);
    return alloc_value;
}

static struct Koopa_Value *Koopa_gen_getelemptr_value(struct Koopa_Value *src, struct Koopa_Value *index){
    struct Koopa_Value *getelemptr_value = malloc(sizeof(struct Koopa_Value));
    assert(getelemptr_value);
    getelemptr_value->name = get_temp_name();
    getelemptr_value->kind = KOOPA_SELF_RVT_GET_ELEM_PTR;
    getelemptr_value->data.getelemptr.src  = src;
    getelemptr_value->data.getelemptr.index = index;
    getelemptr_value->data.getelemptr.index_kind = index->kind;
    return getelemptr_value;
}

static struct Koopa_Value *Koopa_gen_getptr_value(struct Koopa_Value *src, struct Koopa_Value *index){
    struct Koopa_Value *getptr_value = malloc(sizeof(struct Koopa_Value));
    assert(getptr_value);
    getptr_value->name = get_temp_name();
    getptr_value->kind = KOOPA_SELF_RVT_GET_PTR;
    getptr_value->data.getptr.src  = src;
    getptr_value->data.getptr.index = index;
    getptr_value->data.getptr.index_kind = index->kind;
    return getptr_value;
}

static struct Koopa_Value *Koopa_gen_load_value(struct Koopa_Value *src){
    struct Koopa_Value *load_value = malloc(sizeof(struct Koopa_Value));
    assert(load_value);
    load_value->name = get_temp_name();
    load_value->kind = KOOPA_SELF_RVT_LOAD;
    load_value->data.load.src  = src;
    return load_value;
}

static struct Koopa_Value *Koopa_gen_binary_value(struct Koopa_Value *left, struct Koopa_Value *right, Value_op_type_enum_t op_type){
    struct Koopa_Value *binary_value = malloc(sizeof(struct Koopa_Value));
    assert(binary_value);
    binary_value->name = get_temp_name();
    binary_value->kind = KOOPA_SELF_RVT_BINARY;
    binary_value->data.Operation.left = left;
    binary_value->data.Operation.left_kind = left->kind;
    binary_value->data.Operation.right = right;
    binary_value->data.Operation.right_kind = right->kind;
    binary_value->data.Operation.op_type = op_type;
    return binary_value;
}

static struct Koopa_Value *Koopa_gen_store_value(struct Koopa_Value *dest, struct Koopa_Value *value){
    struct Koopa_Value *store_value = malloc(sizeof(struct Koopa_Value));
    if(store_value == NULL){
        printf("[%s]: malloc error\n", __func__);
        assert(0);
    }
    store_value->name = NULL;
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
        assert(0);
    }
    value->name = NULL;
    value->kind = KOOPA_SELF_RVT_BRANCH;
    value->data.branch.true_Basic_block  = true_bb;
    value->data.branch.false_Basic_block = false_bb;
    value->data.branch.br_value = br_value;
    return value;
}

static struct Koopa_Value *Koopa_gen_jump_value(struct Koopa_Basic_block *jump_bb){
    struct Koopa_Value *value = malloc(sizeof(struct Koopa_Value));
    assert(value);
    value->name = NULL;
    value->kind = KOOPA_SELF_RVT_JUMP;
    value->data.jump.Basic_block = jump_bb;
    return value;
}

static struct Koopa_Basic_block *Koopa_gen_Basic_block(const char *prefix, uint32_t index, dynamic_list_t *koopa_block_list){
    struct Koopa_Basic_block *Basic_block = malloc(sizeof(struct Koopa_Basic_block));
    if(Basic_block == NULL){
        printf("[Koopa_parser_block]: malloc error\n");
        assert(0);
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
        assert(koopa_param);
        koopa_param->type = AST2Koopa_type(param->type);
        koopa_param->name = koopa_copy_name(name_symbol, param->name);
        koopa_param->value = NULL;
        dyn_list_push_linear(dest_list, koopa_param, 1);
    }
    return 0;
}

static struct Koopa_Value *Koopa_gen_global_init_value(struct Value *init_value){
    struct Koopa_Value *koopa_global_var_init = malloc(sizeof(struct Koopa_Value));
    assert(koopa_global_var_init);
    if(!init_value){
        koopa_global_var_init->kind = KOOPA_SELF_RVT_ZERO_INIT;
    }else if(init_value->type == Value_Integer){
        koopa_global_var_init->name = NULL;
        koopa_global_var_init->kind = KOOPA_SELF_RVT_INTEGER;
        koopa_global_var_init->data.Integer.value = ((struct Value_Integer *)init_value)->integer;
    }else if(init_value->type == Value_mutil_value){
        koopa_global_var_init->name = NULL;
        koopa_global_var_init->kind = KOOPA_SELF_RVT_AGGREGATE;
        dyn_list_init(&koopa_global_var_init->data.aggregate.sub_list);
        void **objp = NULL;
        dyn_list_for_each(((struct Value_mutil_value *)init_value)->value_list, objp){
            struct Koopa_Value *sub_value = Koopa_gen_global_init_value(*objp);
            dyn_list_push_linear(&koopa_global_var_init->data.aggregate.sub_list, sub_value, 1);
        }
    }else{
        assert(0);
    }
    return koopa_global_var_init;
}

static int Koopa_parser_global_value(struct CompUnitAST *ast, struct Koopa_Global_Values *global_values){
    void **objp = NULL;
    dyn_list_for_each(&ast->global_value, objp){
        struct Variable *global_var = (struct Variable *)(*objp);
        if((global_var->type == Global_Variable_constant) && (global_var->var_type->type == type_i32))
            continue;
        assert(global_var->type != Variable_normal);
        assert(global_var->type != Variable_constant);
        assert(global_var->type != Variable_normal_with_init);
        struct Koopa_Value *koopa_global_var_init = NULL;
        if(global_var->type == Global_Variable_normal)
            koopa_global_var_init = Koopa_gen_global_init_value(NULL);
        else
            koopa_global_var_init = Koopa_gen_global_init_value(((struct Variable_with_init *)global_var)->init_value);
        assert(koopa_global_var_init);
        struct Koopa_Value *koopa_global_var = malloc(sizeof(struct Koopa_Value));
        assert(koopa_global_var);
        koopa_global_var->name = koopa_copy_name(name_symbol, global_var->name);
        koopa_global_var->kind = KOOPA_SELF_RVT_GLOBAL_ALLOC;
        koopa_global_var->data.global_alloc.init = koopa_global_var_init;
        koopa_global_var->data.global_alloc.type = AST2Koopa_type(global_var->var_type);
        int ret = symbol_list_append_global_value(koopa_global_var, koopa_global_var->name);
        if(ret != 0){
            printf("[%s]: symbol_list_append_global_value error\n", __func__);
            assert(0);
        }
        dyn_list_push_linear(&global_values->value_dyn_list, koopa_global_var, 1);
    }
    return 0;
}

static struct Koopa_Value *Koopa_parser_temp_value(struct Value *value, dynamic_list_t *koopa_block_list, struct Koopa_Basic_block **now_block);

static struct Koopa_Value *Koopa_parser_Leftvalue(struct Value_Leftvalue *value, struct Koopa_Value *src, dynamic_list_t *koopa_block_list, struct Koopa_Basic_block **now_block){
    assert(src);
    if(value->var->var_type->type == type_i32){
        struct Koopa_Value *load_inst = Koopa_gen_load_value(src);
        assert(load_inst);
        return load_inst;
    }else if(value->var->var_type->type == type_array){
        if(!value->nd_index){
            struct Koopa_Value *index_value = Koopa_gen_integer_value(0);
            assert(index_value);
            struct Koopa_Value *getelemptr_inst = Koopa_gen_getelemptr_value(src, index_value);
            assert(getelemptr_inst);
            return getelemptr_inst;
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
        struct Koopa_Value *getelemptr_inst = NULL;
        dyn_list_for_each(value->nd_index, objp){
            struct Value *sub_nd_index_value = (struct Value *)(*objp);
            struct Koopa_Value *koopa_sub_value = Koopa_parser_temp_value(sub_nd_index_value, koopa_block_list, now_block);
            assert(koopa_sub_value);
            if(now_nd == 0){
                getelemptr_inst = Koopa_gen_getelemptr_value(src, koopa_sub_value);
                assert(getelemptr_inst);
                dyn_list_push_linear(&(*now_block)->value_dyn_list, getelemptr_inst, 1);
            }else{
                getelemptr_inst = Koopa_gen_getelemptr_value(getelemptr_inst, koopa_sub_value);
                assert(getelemptr_inst);
                dyn_list_push_linear(&(*now_block)->value_dyn_list, getelemptr_inst, 1);
            }
            now_nd++;
        }
        if(now_nd == nd){
            struct Koopa_Value *load_inst = Koopa_gen_load_value(getelemptr_inst);
            assert(load_inst);
            return load_inst;
        }
        else{
            struct Koopa_Value *index_value = Koopa_gen_integer_value(0);
            assert(index_value);
            getelemptr_inst = Koopa_gen_getelemptr_value(getelemptr_inst, index_value);
            assert(getelemptr_inst);
            return getelemptr_inst;
        }
    }else if(value->var->var_type->type == type_point){
        if(!value->nd_index){
            struct Koopa_Value *load_inst = Koopa_gen_load_value(src);
            assert(load_inst);
            return load_inst;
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
        type = value->var->var_type;
        struct Koopa_Value *now_value = NULL;
        dyn_list_for_each(value->nd_index, objp){
            struct Value *sub_value = (struct Value *)(*objp);
            struct Koopa_Value *koopa_sub_value = Koopa_parser_temp_value(sub_value, koopa_block_list, now_block);
            assert(type->type != type_i32);
            assert(type->type != type_void);
            struct Koopa_Value *use_src = (now_nd == 0) ? src : now_value;
            if(type->type == type_point){
                struct Koopa_Value *load_inst = Koopa_gen_load_value(use_src);
                assert(load_inst);
                dyn_list_push_linear(&(*now_block)->value_dyn_list, load_inst, 1);
                now_value = Koopa_gen_getptr_value(load_inst, koopa_sub_value);
                assert(now_value);
                dyn_list_push_linear(&(*now_block)->value_dyn_list, now_value, 1);
            }else if(type->type == type_array){
                now_value = Koopa_gen_getelemptr_value(use_src, koopa_sub_value);
                assert(now_value);
                dyn_list_push_linear(&(*now_block)->value_dyn_list, now_value, 1);
            }else{
                assert(0);
            }
            if(type->type == type_array)
                type = type->data.array.sub_type;
            else
                type = type->data.point.sub_type;
            now_nd++;
        }
        if((dyn_list_value_cnt(value->nd_index) == nd) || (type->type == type_point)){
            struct Koopa_Value *load_inst = Koopa_gen_load_value(now_value);
            assert(load_inst);
            return load_inst;
        }else if(type->type == type_array){
            struct Koopa_Value *index_value = Koopa_gen_integer_value(0);
            assert(index_value);
            struct Koopa_Value *getelemptr_inst = Koopa_gen_getelemptr_value(now_value, index_value);
            assert(getelemptr_inst);
            return getelemptr_inst;
        }
    }else{
        assert(0);
    }
    return NULL;
}

static struct Koopa_Value *Koopa_parser_logic_value(struct Value_operation *value, dynamic_list_t *koopa_block_list, struct Koopa_Basic_block **now_block){
    uint8_t and_left_ne_0 = ((value->left->type == Value_Integer) && (value->op_type == Value_op_logic_and) && (((struct Value_Integer *)value->left)->integer != 0));
    uint8_t  or_left_eq_0 = ((value->left->type == Value_Integer) && (value->op_type == Value_op_logic_or)  && (((struct Value_Integer *)value->left)->integer == 0));
    if(and_left_ne_0 || or_left_eq_0){
        struct Koopa_Value *right_value = Koopa_parser_temp_value(value->right, koopa_block_list, now_block);
        struct Koopa_Value *zero = Koopa_gen_integer_value(0);
        struct Koopa_Value *normalize_value = Koopa_gen_binary_value(right_value, zero, Value_op_ne);
        dyn_list_push_linear(&(*now_block)->value_dyn_list, normalize_value, 1);
        return normalize_value;
    }
    uint32_t logic_index = 0;
    if(value->op_type == Value_op_logic_and)
        logic_index = get_and_index();
    else
        logic_index = get_or_index();
    struct Koopa_Value *left_value = Koopa_parser_temp_value(value->left, koopa_block_list, now_block);
    struct Koopa_Value *logic_alloc = NULL;
    struct Koopa_Basic_block *logic_bb = NULL;
    if(value->op_type == Value_op_logic_and){
        logic_alloc = Koopa_gen_alloc_value(get_bb_name("logic_and_result", logic_index), Koopa_gen_i32_type());
        dyn_list_push_linear(&(*now_block)->value_dyn_list, logic_alloc, 1);
        struct Koopa_Value *zero = Koopa_gen_integer_value(0);
        struct Koopa_Value *store_inst = Koopa_gen_store_value(logic_alloc, zero);
        dyn_list_push_linear(&(*now_block)->value_dyn_list, store_inst, 1);
        logic_bb = Koopa_gen_Basic_block("logic_and", logic_index, koopa_block_list);
    }
    else{
        logic_alloc = Koopa_gen_alloc_value(get_bb_name("logic_or_result", logic_index), Koopa_gen_i32_type());
        dyn_list_push_linear(&(*now_block)->value_dyn_list, logic_alloc, 1);
        struct Koopa_Value *one = Koopa_gen_integer_value(1);
        struct Koopa_Value *store_inst = Koopa_gen_store_value(logic_alloc, one);
        dyn_list_push_linear(&(*now_block)->value_dyn_list, store_inst, 1);
        logic_bb = Koopa_gen_Basic_block("logic_or", logic_index, koopa_block_list);
    }
    struct Koopa_Basic_block *logic_start_end = *now_block;
    *now_block = logic_bb;
    if(value->right->type != Value_Integer){
        struct Koopa_Value *right_value = Koopa_parser_temp_value(value->right, koopa_block_list, now_block);
        struct Koopa_Value *zero = Koopa_gen_integer_value(0);
        struct Koopa_Value *normalize_value = Koopa_gen_binary_value(right_value, zero, Value_op_ne);
        dyn_list_push_linear(&(*now_block)->value_dyn_list, normalize_value, 1);
        struct Koopa_Value *store_inst = Koopa_gen_store_value(logic_alloc, normalize_value);
        dyn_list_push_linear(&(*now_block)->value_dyn_list, store_inst, 1);
    }else{
        struct Koopa_Value *store_value = Koopa_gen_integer_value(0);
        if(((struct Value_Integer *)value->right)->integer)
            store_value = Koopa_gen_integer_value(1);
        else
            store_value = Koopa_gen_integer_value(0);
        struct Koopa_Value *store_inst = Koopa_gen_store_value(logic_alloc, store_value);
        dyn_list_push_linear(&(*now_block)->value_dyn_list, store_inst, 1);
    }
    struct Koopa_Basic_block *logic_end_bb = NULL;
    if(value->op_type == Value_op_logic_and)
        logic_end_bb = Koopa_gen_Basic_block("logic_and_end", logic_index, koopa_block_list);
    else
        logic_end_bb = Koopa_gen_Basic_block("logic_or_end", logic_index, koopa_block_list);
    struct Koopa_Value *jump_inst = Koopa_gen_jump_value(logic_end_bb);
    dyn_list_push_linear(&(*now_block)->value_dyn_list, jump_inst, 1);
    *now_block = logic_end_bb;
    struct Koopa_Value *br_inst = NULL;
    if(value->op_type == Value_op_logic_and)
        br_inst = Koopa_gen_br_value(logic_bb, logic_end_bb, left_value);
    else
        br_inst = Koopa_gen_br_value(logic_end_bb, logic_bb, left_value);
    dyn_list_push_linear(&logic_start_end->value_dyn_list, br_inst, 1);
    struct Koopa_Value *load_inst = Koopa_gen_load_value(logic_alloc);
    dyn_list_push_linear(&(*now_block)->value_dyn_list, load_inst, 1);
    return load_inst;
}

static struct Koopa_Value *Koopa_parser_temp_value(struct Value *value, dynamic_list_t *koopa_block_list, struct Koopa_Basic_block **now_block){
    struct Koopa_Value *koopa_value = NULL;
    switch (value->type) {
        case Value_Integer:
            koopa_value = Koopa_gen_integer_value(((struct Value_Integer *)value)->integer);
            assert(koopa_value);
            koopa_value->kind = KOOPA_SELF_RVT_INTEGER;
            koopa_value->name = NULL;
            koopa_value->data.Integer.value = ((struct Value_Integer *)value)->integer;
            break;
        case Value_call:
            koopa_value = malloc(sizeof(struct Koopa_Value));
            assert(koopa_value);
            koopa_value->kind = KOOPA_SELF_RVT_CALL;
            if(((struct Value_call *)value)->func->type->type != type_void)
                koopa_value->name = get_temp_name();
            else
                koopa_value->name = NULL;
            const char *temp_func_name = koopa_copy_name(name_symbol, ((struct Value_call *)value)->func_name);
            koopa_value->data.call.call_func = symbol_list_find_func(temp_func_name);
            if(koopa_value->data.call.call_func == NULL){
                printf("[%s]: symbol_list_find_func error, func: %s no found\n", __func__, temp_func_name);
                assert(0);
            }
            free((void *)temp_func_name);
            dyn_list_init(&koopa_value->data.call.paramter_list);
            dyn_list_init(&koopa_value->data.call.paramter_kind_list);
            void **objp = NULL;
            dyn_list_for_each(&((struct Value_call *)value)->param_list, objp){
                struct Value *param_value = (struct Value *)(*objp);
                struct Koopa_Value *koopa_param_value = Koopa_parser_temp_value(param_value, koopa_block_list, now_block);
                assert(koopa_param_value);
                dyn_list_push_linear(&koopa_value->data.call.paramter_list, koopa_param_value, 1);
                enum Koopa_Value_kind *kind = malloc(sizeof(enum Koopa_Value_kind));
                *kind = koopa_param_value->kind;
                dyn_list_push_linear(&koopa_value->data.call.paramter_kind_list, kind, 1);
            }
            dyn_list_push_linear(&(*now_block)->value_dyn_list, koopa_value, 1);
            break;
        case Value_operation:;
            if((((struct Value_operation *)value)->op_type == Value_op_logic_and) || (((struct Value_operation *)value)->op_type == Value_op_logic_or))
                return Koopa_parser_logic_value((struct Value_operation *)value, koopa_block_list, now_block);
            struct Koopa_Value *left  = Koopa_parser_temp_value(((struct Value_operation *)value)->left, koopa_block_list, now_block);
            assert(left);
            struct Koopa_Value *right = Koopa_parser_temp_value(((struct Value_operation *)value)->right, koopa_block_list, now_block);
            assert(right);
            koopa_value = Koopa_gen_binary_value(left, right, ((struct Value_operation *)value)->op_type);
            assert(koopa_value);
            dyn_list_push_linear(&(*now_block)->value_dyn_list, koopa_value, 1);
            break;
        case Value_Leftvalue:;
            const char *temp_name = koopa_copy_name(name_symbol, ((struct Value_Leftvalue *)value)->name);
            assert(temp_name);
            koopa_value = Koopa_parser_Leftvalue((struct Value_Leftvalue *)value, symbol_list_find_Variable(temp_name), koopa_block_list, now_block);
            assert(koopa_value);
            free((void *)temp_name);
            dyn_list_push_linear(&(*now_block)->value_dyn_list, koopa_value, 1);
            break;
        case Value_mutil_value:
        default:
            assert(0);
    }
    return koopa_value;
}

static void koopa_local_array_init(struct Value_mutil_value *init_value, dynamic_list_t *koopa_block_list, struct Koopa_Basic_block **now_block){
    void **objp = NULL;
    int index = 0;
    dyn_list_for_each(init_value->value_list, objp){
        struct Value *sub_value = (struct Value *)(*objp);
        if((sub_value->type == Value_mutil_value) && (sub_value->name != NULL)){
            struct Koopa_Value *index_value = Koopa_gen_integer_value(index);
            sub_value->name = (const char *)Koopa_gen_getelemptr_value((struct Koopa_Value *)init_value->base.name, index_value);
            dyn_list_push_linear(&(*now_block)->value_dyn_list, (void *)sub_value->name, 1);
            koopa_local_array_init((struct Value_mutil_value *)sub_value, koopa_block_list, now_block);
        }else if(sub_value->type != Value_mutil_value){
            struct Koopa_Value *index_value = Koopa_gen_integer_value(index);
            struct Koopa_Value *getelemptr_value = Koopa_gen_getelemptr_value((struct Koopa_Value *)init_value->base.name, index_value);
            dyn_list_push_linear(&(*now_block)->value_dyn_list, getelemptr_value, 1);
            struct Koopa_Value *store_value = Koopa_parser_temp_value(sub_value, koopa_block_list, now_block);
            struct Koopa_Value *store_inst = Koopa_gen_store_value(getelemptr_value, store_value);
            dyn_list_push_linear(&(*now_block)->value_dyn_list, store_inst, 1);
        }
        index++;
    }
}

static void koopa_local_array_init_clear(struct Value_mutil_value *init_value){
    void **objp = NULL;
    init_value->base.name = NULL;
    dyn_list_for_each(init_value->value_list, objp){
        struct Value *sub_value = (struct Value *)(*objp);
        if((sub_value->type == Value_mutil_value) && (sub_value->name != NULL))
            koopa_local_array_init_clear((struct Value_mutil_value *)sub_value);
    }
}

static int Koopa_parser_decl(struct Variable *Variable, dynamic_list_t *koopa_block_list, struct Koopa_Basic_block **now_block){
    // 跳过常量语句，因为它的作用已经在reduce中完成了
    if((Variable->type == Variable_constant) && (Variable->var_type->type == type_i32))
        return 0;
    struct Koopa_Value *value = Koopa_gen_alloc_value(koopa_copy_name(name_symbol, Variable->name), AST2Koopa_type(Variable->var_type));
    assert(value);
    dyn_list_push_linear(&(*now_block)->value_dyn_list, value, 1);
    if(Variable->type == Variable_normal)
        return 0;
    if(((struct Variable_with_init *)Variable)->init_value->type != Value_mutil_value){
        struct Koopa_Value *store_value = Koopa_parser_temp_value(((struct Variable_with_init *)Variable)->init_value, koopa_block_list, now_block);
        assert(store_value);
        struct Koopa_Value *store_inst = Koopa_gen_store_value(value, store_value);
        assert(store_inst);
        dyn_list_push_linear(&(*now_block)->value_dyn_list, store_inst, 1);
    }else{
        struct Value_mutil_value *init_value = (struct Value_mutil_value *)((struct Variable_with_init *)Variable)->init_value;
        if(init_value->base.name){
            init_value->base.name = (const char *)value;
        }
        koopa_local_array_init(init_value, koopa_block_list, now_block);
        koopa_local_array_init_clear(init_value);
    }
    return 0;
}

static struct Koopa_Value *get_Value_Leftvalue_point(struct Value_Leftvalue *value, struct Koopa_Value *src, dynamic_list_t *koopa_block_list, struct Koopa_Basic_block **now_block){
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
    struct Koopa_Value *now_value = NULL;
    if(value->var->var_type->type == type_array){
        void **objp = NULL;
        int now_nd = 0;
        dyn_list_for_each(value->nd_index, objp){
            struct Value *sub_nd_index_value = (struct Value *)(*objp);
            struct Koopa_Value *koopa_sub_value = Koopa_parser_temp_value(sub_nd_index_value, koopa_block_list, now_block);
            assert(koopa_sub_value);
            struct Koopa_Value *use_src = (now_nd == 0) ? src : now_value;
            now_value = Koopa_gen_getelemptr_value(use_src, koopa_sub_value);
            assert(now_value);
            dyn_list_push_linear(&(*now_block)->value_dyn_list, now_value, 1);
            now_nd++;
        }
    }else if(value->var->var_type->type == type_point){
        if(!value->nd_index)
            assert(0);
        void **objp = NULL;
        int now_nd = 0;
        type = value->var->var_type;
        dyn_list_for_each(value->nd_index, objp){
            struct Value *sub_value = (struct Value *)(*objp);
            struct Koopa_Value *koopa_sub_value = Koopa_parser_temp_value(sub_value, koopa_block_list, now_block);
            assert(koopa_sub_value);
            assert(type->type != type_i32);
            assert(type->type != type_void);
            struct Koopa_Value *use_src = (now_nd == 0) ? src : now_value;
            if(type->type == type_point){
                struct Koopa_Value *load_inst = Koopa_gen_load_value(use_src);
                assert(load_inst);
                dyn_list_push_linear(&(*now_block)->value_dyn_list, load_inst, 1);
                now_value = Koopa_gen_getptr_value(load_inst, koopa_sub_value);
                assert(now_value);
                dyn_list_push_linear(&(*now_block)->value_dyn_list, now_value, 1);
            }else if(type->type == type_array){
                now_value = Koopa_gen_getelemptr_value(use_src, koopa_sub_value);
                assert(now_value);
                dyn_list_push_linear(&(*now_block)->value_dyn_list, now_value, 1);
            }else{
                assert(0);
            }
            if(type->type == type_array)
                type = type->data.array.sub_type;
            else
                type = type->data.point.sub_type;
            now_nd++;
        }
    }
    return now_value;
}

static int Koopa_parser_Stmt_assign(struct Stmt *ret_stmt, dynamic_list_t *koopa_block_list, struct Koopa_Basic_block **now_block){
    struct assign *ret_assign = (struct assign *)ret_stmt;
    struct Koopa_Value *store_value = Koopa_parser_temp_value(ret_stmt->use_value, koopa_block_list, now_block);
    assert(store_value);
    const char *temp_name = koopa_copy_name(name_symbol, ((struct Value_Leftvalue *)ret_assign->lvalue)->name);
    assert(temp_name);
    struct Koopa_Value *dest  = symbol_list_find_Variable(temp_name);
    assert(dest);
    free((void *)temp_name);
    if(((struct Value_Leftvalue *)ret_assign->lvalue)->nd_index != NULL){
        dest = get_Value_Leftvalue_point((struct Value_Leftvalue *)ret_assign->lvalue, dest, koopa_block_list, now_block);
        assert(dest);
    }
    struct Koopa_Value *value = Koopa_gen_store_value(dest, store_value);
    assert(value);
    dyn_list_push_linear(&(*now_block)->value_dyn_list, value, 1);
    return 0;
}

static int Koopa_parser_Stmt_return(struct Stmt *stmt, dynamic_list_t *koopa_block_list, struct Koopa_Basic_block **now_block){
    struct Koopa_Value *ret_value = NULL;
    if(stmt->use_value){
        ret_value = Koopa_parser_temp_value(stmt->use_value, koopa_block_list, now_block);
        if(ret_value == NULL){
            printf("[Koopa_parser_Stmt_return]: Koopa_parser_temp_value error\n");
            assert(0);
        }
    }
    if(stmt->Statement_type == Statement_exp){
        if(ret_value && (ret_value->kind == KOOPA_SELF_RVT_INTEGER)){
            ret_value->name = get_temp_name();
            dyn_list_push_linear(&(*now_block)->value_dyn_list, ret_value, 1);
            assert(0);
        }
        return 0;
    }
    struct Koopa_Value *value = malloc(sizeof(struct Koopa_Value));
    if(value == NULL){
        printf("[Koopa_parser_Stmt_return]: malloc error\n");
        assert(0);
    }
    value->kind = KOOPA_SELF_RVT_RETURN;
    value->data.Return.value = ret_value;
    if(ret_value)
        value->data.Return.ret_kind = ret_value->kind;
    else
        value->data.Return.ret_kind = KOOPA_SELF_RVT_INTEGER;
    dyn_list_push_linear(&(*now_block)->value_dyn_list, value, 1);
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
            assert(0);
        }
        dyn_list_push_linear(&while_entry_block_list, while_loop_block, 1);
        struct Koopa_Basic_block *while_end_block = Koopa_gen_Basic_block("while_end", while_index, koopa_block_list);
        if(while_end_block == NULL){
            printf("[%s]: Koopa_gen_Basic_block error\n", __func__);
            assert(0);
        }
        dyn_list_push_linear(&while_end_block_list, while_end_block, 1);
        struct Koopa_Value *while_entry_loop_value = Koopa_gen_jump_value(while_loop_block);
        if(while_entry_loop_value == NULL){
            printf("[%s]: Koopa_gen_jump_value error\n", __func__);
            assert(0);
        }
        dyn_list_push_linear(&(*now_block)->value_dyn_list, while_entry_loop_value, 1);
        *now_block = while_loop_block;
        if(while_block->while_Stmt){
            ret = Koopa_parser_stmt(while_block->while_Stmt, koopa_block_list, now_block);
            if(ret < 0){
                printf("[%s]: Koopa_parser_stmt error\n", __func__);
                assert(0);
            }
            if(ret == 0){
                struct Koopa_Value *while_leave_loop_value = Koopa_gen_jump_value(while_end_block);
                if(while_leave_loop_value == NULL){
                    printf("[%s]: Koopa_gen_jump_value error\n", __func__);
                    assert(0);
                }
                dyn_list_push_linear(&(*now_block)->value_dyn_list, while_leave_loop_value, 1);
            }
        }else{
            struct Koopa_Value *while_leave_loop_value = Koopa_gen_jump_value(while_end_block);
            if(while_leave_loop_value == NULL){
                printf("[%s]: Koopa_gen_jump_value error\n", __func__);
                assert(0);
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
        assert(0);
    }
    dyn_list_push_linear(&while_entry_block_list, while_entry_block, 1);
    struct Koopa_Basic_block *while_body_block = Koopa_gen_Basic_block("while_body", while_index, koopa_block_list);
    if(while_body_block == NULL){
        printf("[%s]: Koopa_gen_Basic_block error\n", __func__);
        assert(0);
    }
    struct Koopa_Basic_block *while_end_block = Koopa_gen_Basic_block("while_end", while_index, koopa_block_list);
    if(while_end_block == NULL){
        printf("[%s]: Koopa_gen_Basic_block error\n", __func__);
        assert(0);
    }
    dyn_list_push_linear(&while_end_block_list, while_end_block, 1);
    struct Koopa_Value *while_entry_jump_value = Koopa_gen_jump_value(while_entry_block);
    if(while_entry_jump_value == NULL){
        printf("[%s]: Koopa_gen_jump_value error\n", __func__);
        assert(0);
    }
    dyn_list_push_linear(&(*now_block)->value_dyn_list, while_entry_jump_value, 1);
    *now_block = while_entry_block;
    struct Koopa_Value *while_value = Koopa_parser_temp_value(while_block->exp, koopa_block_list, now_block);
    assert(while_value->kind != KOOPA_SELF_RVT_INTEGER);
    struct Koopa_Value *br_value = Koopa_gen_br_value(while_body_block, while_end_block, while_value);
    if(br_value == NULL){
        printf("[%s]: Koopa_gen_br_value eror\n", __func__);
        assert(0);
    }
    dyn_list_push_linear(&(*now_block)->value_dyn_list, br_value, 1);
    *now_block = while_body_block;
    if(while_block->while_Stmt != NULL){
        ret = Koopa_parser_stmt(while_block->while_Stmt, koopa_block_list, now_block);
        if(ret < 0){
            printf("[%s]: Koopa_parser_stmt error\n", __func__);
            assert(0);
        }
        if(ret == 0){
            struct Koopa_Value *while_body_jump_value = Koopa_gen_jump_value(while_entry_block);
            if(while_body_jump_value == NULL){
                printf("[%s]: Koopa_gen_jump_value error\n", __func__);
                assert(0);
            }
            dyn_list_push_linear(&(*now_block)->value_dyn_list, while_body_jump_value, 1);
        }
    }else{
        struct Koopa_Value *while_body_jump_value = Koopa_gen_jump_value(while_entry_block);
        if(while_body_jump_value == NULL){
            printf("[%s]: Koopa_gen_jump_value error\n", __func__);
            assert(0);
        }
        dyn_list_push_linear(&(*now_block)->value_dyn_list, while_body_jump_value, 1);
    }
    *now_block = while_end_block;
    return 0;
}

static int Koopa_parser_if(struct if_block *if_block, dynamic_list_t *koopa_block_list, struct Koopa_Basic_block **now_block){
    if((if_block->if_Stmt == NULL) && (if_block->else_Stmt == NULL)){
        if(if_block->exp->type != Value_Integer){
            struct Koopa_Value *if_value = Koopa_parser_temp_value(if_block->exp, koopa_block_list, now_block);
            assert(if_value);
        }
        return 0;
    }
    if((if_block->exp->type == Value_Integer) && (((struct Value_Integer *)if_block->exp)->integer) && if_block->if_Stmt){
        int if_block_ret = Koopa_parser_stmt(if_block->if_Stmt, koopa_block_list, now_block);
        if(if_block_ret < 0){
            printf("[%s]: Koopa_parser_stmt error\n", __func__);
            assert(0);
        }
        return if_block_ret;
    }else if((if_block->exp->type == Value_Integer) && (((struct Value_Integer *)if_block->exp)->integer)){
        return 0;
    }else if((if_block->exp->type == Value_Integer) && (if_block->else_Stmt)){
        int if_block_ret = Koopa_parser_stmt(if_block->else_Stmt, koopa_block_list, now_block);
        if(if_block_ret < 0){
            printf("[%s]: Koopa_parser_stmt error\n", __func__);
            assert(0);
        }
        return if_block_ret;
    }else if(if_block->exp->type == Value_Integer){
        return 0;
    }
    struct Koopa_Value *if_value = Koopa_parser_temp_value(if_block->exp, koopa_block_list, now_block);
    struct Koopa_Basic_block *normal_block = *now_block;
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
            assert(0);
        }
        now_block_local = if_then_block;
        if_stmt_ret = Koopa_parser_stmt(if_block->if_Stmt, koopa_block_list, &now_block_local);
        if(if_stmt_ret < 0){
            printf("[%s]: Koopa_parser_stmt error\n", __func__);
            assert(0);
        }
        if_then_final_block = now_block_local;
    }
    if(if_block->else_Stmt != NULL){
        if_else_block = Koopa_gen_Basic_block("if_else", if_index, koopa_block_list);
        if(if_else_block == NULL){
            printf("[Koopa_parser_block]: Koopa_gen_Basic_block error\n");
            assert(0);
        }
        now_block_local = if_else_block;
        else_stmt_ret = Koopa_parser_stmt(if_block->else_Stmt, koopa_block_list, &now_block_local);
        if(else_stmt_ret < 0){
            printf("[%s]: Koopa_parser_stmt error\n", __func__);
            assert(0);
        }
        if_else_final_block = now_block_local;
    }
    if_end_block = Koopa_gen_Basic_block("if_end", if_index, koopa_block_list);
    if(if_end_block == NULL){
        printf("[%s]: Koopa_gen_Basic_block error\n", __func__);
        assert(0);
    }
    if((if_block->if_Stmt != NULL) && (if_stmt_ret == 0)){
        struct Koopa_Value *if_then_jump_value = Koopa_gen_jump_value(if_end_block);
        if(if_then_jump_value == NULL){
            printf("[%s]: Koopa_gen_jump_value error\n", __func__);
            assert(0);
        }
        dyn_list_push_linear(&if_then_final_block->value_dyn_list, if_then_jump_value, 1);
    }
    if((if_block->else_Stmt != NULL) && (else_stmt_ret == 0)){
        struct Koopa_Value *if_else_jump_value = Koopa_gen_jump_value(if_end_block);
        if(if_else_jump_value == NULL){
            printf("[%s]: Koopa_gen_jump_value error\n", __func__);
            assert(0);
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
        assert(0);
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
                assert(0);
            }
            dyn_list_push_linear(&(*now_block)->value_dyn_list, break_continue_jump_value, 1);
            return 1;
        case Statement_while_block:;
            ret = Koopa_parser_while(while_block, koopa_block_list, now_block);
            if(ret < 0){
                printf("[%s]: Koopa_parser_while error\n", __func__);
                assert(0);
            }
            return ret;
        case Statement_if_block:;
            ret = Koopa_parser_if(if_block, koopa_block_list, now_block);
            if(ret < 0){
                printf("[%s]: Koopa_parser_if error\n", __func__);
                assert(0);
            }
            return ret;
        case Statement_sub_block:;
            ret = symbol_list_append_sub_block();
            if(ret != 0){
                printf("[%s]: symbol_list_append_sub_block error\n", __func__);
                assert(0);
            }
            int sub_block_ret = Koopa_parser_block(sub_block->sub_block, koopa_block_list, now_block);
            if(sub_block_ret < 0){
                printf("[%s]: Koopa_parser_block error\n", __func__);
                assert(0);
            }
            ret = symbol_list_del_sub_block();
            if(ret != 0){
                printf("[%s]: symbol_list_del_sub_block error\n", __func__);
                assert(0);
            }
            return sub_block_ret;
        case Statement_Variable:
            ret = Koopa_parser_decl(Variable, koopa_block_list, now_block);
            if(ret != 0){
                printf("[Koopa_parser_block]: Koopa_parser_decl error \n");
                assert(0);
            }
            break;
        case Statement_assign:
            ret = Koopa_parser_Stmt_assign(stmt, koopa_block_list, now_block);
            if(ret != 0){
                printf("[Koopa_parser_block]: Koopa_parser_Stmt_assign error \n");
                assert(0);
            }
            break;
        case Statement_exp:
        case Statement_return:
            ret = Koopa_parser_Stmt_return(stmt, koopa_block_list, now_block);
            if(ret != 0){
                printf("[Koopa_parser_block]: Koopa_parser_Stmt_return error \n");
                assert(0);
            }
            if(stmt->Statement_type == Statement_return)
                return 1;
            break;
        default:
            printf("Unkown type error \n");
            assert(0);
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
            assert(0);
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
        assert(func_def);
        func_def->name = (char *)koopa_copy_name(name_symbol, funcdef->name);
        assert(func_def->name);
        int ret = symbol_list_append_func(func_def, func_def->name);
        assert(ret == 0);
        func_def->type = AST2Koopa_type(funcdef->type);
        dyn_list_init(&func_def->paramter_dyn_list);
        ret = Koopa_parser_parameter(&funcdef->parameter, &func_def->paramter_dyn_list);
        assert(ret == 0);
        dyn_list_init(&func_def->block_dyn_list);
        dyn_list_push_linear(koopa_funcdef_list, func_def, 1);
        if(!funcdef->block)
            continue;
        struct Koopa_Basic_block *Basic_block = Koopa_gen_Basic_block("entry", 0, &func_def->block_dyn_list);
        assert(Basic_block);
        void **objp2 = NULL;
        dyn_list_for_each(&func_def->paramter_dyn_list, objp2){
            struct Koopa_Paramter *parameter = (struct Koopa_Paramter *)(*objp2);
            struct Koopa_Value *alloc_value = Koopa_gen_alloc_value(strdup(parameter->name), typedup(parameter->type));
            assert(alloc_value);
            dyn_list_push_linear(&Basic_block->value_dyn_list, alloc_value, 1);
            parameter->value = malloc(sizeof(struct Koopa_Value));
            assert(parameter->value);
            parameter->value->kind = KOOPA_SELF_RVT_FUNC_ARG_REF;
            parameter->value->name = alloc_value->name;
            struct Koopa_Value *store_inst = Koopa_gen_store_value(alloc_value, parameter->value);
            assert(store_inst);
            dyn_list_push_linear(&Basic_block->value_dyn_list, store_inst, 1);
        }
        ret = Koopa_parser_block(funcdef->block, &func_def->block_dyn_list, &Basic_block);
        if(ret < 0){
            printf("[%s]: Koopa_parser_block error, ret: %d\n", __func__, ret);
            assert(0);
        }
        if((ret == 0) && (funcdef->type->type != type_void)){
            printf("ERROR: func %s has not reutrn Stmt\n", funcdef->name);
            assert(0);
        }
        if(ret == 0){
            struct Koopa_Value *return_stmt = malloc(sizeof(struct Koopa_Value));
            if(return_stmt == NULL){
                printf("[%s]: malloc error\n", __func__);
                assert(0);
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
    void **objp = NULL;
    switch (value->kind) {
        case KOOPA_SELF_RVT_RETURN:
            if(value->data.Return.value && (value->data.Return.ret_kind == KOOPA_SELF_RVT_INTEGER))
                Koopa_self_value_destory(value->data.Return.value);
            break;
        case KOOPA_SELF_RVT_ALLOC:
            Koopa_self_type_destory(value->data.alloc.type);
        case KOOPA_SELF_RVT_INTEGER:
            free((void *)value->name);
            break;
        case KOOPA_SELF_RVT_BINARY:
            if(value->data.Operation.left_kind == KOOPA_SELF_RVT_INTEGER)
                Koopa_self_value_destory(value->data.Operation.left);
            if(value->data.Operation.right_kind == KOOPA_SELF_RVT_INTEGER)
                Koopa_self_value_destory(value->data.Operation.right);
            free((void *)value->name);
            break;
        case KOOPA_SELF_RVT_CALL:;
            uint64_t index = 0;
            dyn_list_for_each(&value->data.call.paramter_list, objp){
                struct Koopa_Value *param_value = (struct Koopa_Value *)(*objp);
                enum Koopa_Value_kind *pkind = dyn_list_get_value(&value->data.call.paramter_kind_list, index);
                if(*pkind == KOOPA_SELF_RVT_INTEGER)
                    Koopa_self_value_destory(param_value);
                index++;
            }
            dyn_list_del(&value->data.call.paramter_list);
            dyn_list_for_each(&value->data.call.paramter_kind_list, objp){
                free(*objp);
            }
            dyn_list_del(&value->data.call.paramter_kind_list);
        case KOOPA_SELF_RVT_LOAD:
            free((void *)value->name);
            break;
        case KOOPA_SELF_RVT_STORE:
            if(value->data.store.store_kind == KOOPA_SELF_RVT_INTEGER)
                Koopa_self_value_destory(value->data.store.value);
            break;
        case KOOPA_SELF_RVT_GLOBAL_ALLOC:
            Koopa_self_type_destory(value->data.global_alloc.type);
            free((void *)value->name);
            Koopa_self_value_destory(value->data.global_alloc.init);
        case KOOPA_SELF_RVT_JUMP:
        case KOOPA_SELF_RVT_BRANCH:
        case KOOPA_SELF_RVT_ZERO_INIT:
        case KOOPA_SELF_RVT_FUNC_ARG_REF:
            break;
        case KOOPA_SELF_RVT_GET_PTR:
            if(value->data.getptr.index_kind == KOOPA_SELF_RVT_INTEGER)
                Koopa_self_value_destory(value->data.getptr.index);
            free((void *)value->name);
            break;
        case KOOPA_SELF_RVT_GET_ELEM_PTR:
            if(value->data.getelemptr.index_kind == KOOPA_SELF_RVT_INTEGER)
                Koopa_self_value_destory(value->data.getelemptr.index);
            free((void *)value->name);
            break;
        case KOOPA_SELF_RVT_AGGREGATE:
            dyn_list_for_each(&value->data.aggregate.sub_list, objp){
                Koopa_self_value_destory(*objp);
            }
            dyn_list_del(&value->data.aggregate.sub_list);
            break;
        case KOOPA_SELF_RVT_UNDEF:
        case KOOPA_SELF_RVT_BLOCK_ARG_REF:
        default:
            printf("[Koopa_self_value_destory]: Unsupport type error\n");
            assert(0);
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
        assert(0);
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
            fprintf(outfile, "[");
            Koopa_self_type_dump(((struct Koopa_type_array *)type)->basic_type, outfile);
            fprintf(outfile, ", %zu]",((struct Koopa_type_array *)type)->len);
            return;
        case KOOPA_SELF_RTT_UNIT:
        default:
            assert(0);
    }
}

static void Koopa_self_integer_value_dump(struct Koopa_Value *value, FILE *outfile){
    fprintf(outfile, "%d", value->data.Integer.value);
}

static void Koopa_self_value_dump(struct Koopa_Value *value, FILE *outfile);

static void Koopa_self_binary_value_dump(struct Koopa_Value *value, FILE *outfile){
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
    fprintf(outfile, "global %s_0 = alloc ", value->name);
    Koopa_self_type_dump(value->data.global_alloc.type, outfile);
    fprintf(outfile, ", ");
    Koopa_self_value_dump(value->data.global_alloc.init, outfile);
    fprintf(outfile, "\n");
}

static void Koopa_self_alloc_value_dump(struct Koopa_Value *value, FILE *outfile){
    dump_indent(outfile, 2); fprintf(outfile, "%s_%d = alloc ", value->name, value->data.alloc.repeat);
    Koopa_self_type_dump(value->data.alloc.type, outfile);
    fprintf(outfile, "\n");
}

static void Koopa_self_load_value_dump(struct Koopa_Value *value, FILE *outfile){
    int repeat = (value->data.load.src->kind == KOOPA_SELF_RVT_GLOBAL_ALLOC) ? 0 : value->data.load.src->data.alloc.repeat;
    dump_indent(outfile, 2);
    if((value->data.load.src->kind == KOOPA_SELF_RVT_GLOBAL_ALLOC) || (value->data.load.src->kind == KOOPA_SELF_RVT_ALLOC))
        fprintf(outfile, "%s = load %s_%d\n", value->name, value->data.load.src->name, repeat);
    else
        fprintf(outfile, "%s = load %s\n", value->name, value->data.load.src->name);
}

static void Koopa_self_store_value_dump(struct Koopa_Value *value, FILE *outfile){
    dump_indent(outfile, 2);
    int repeat = (value->data.store.dest->kind == KOOPA_SELF_RVT_GLOBAL_ALLOC) ? 0 : value->data.store.dest->data.alloc.repeat;
    if((value->data.store.dest->kind == KOOPA_SELF_RVT_GLOBAL_ALLOC) || (value->data.store.dest->kind == KOOPA_SELF_RVT_ALLOC)){
        if(value->data.store.value->kind == KOOPA_SELF_RVT_INTEGER)
            fprintf(outfile, "store %d, %s_%d\n", value->data.store.value->data.Integer.value, value->data.store.dest->name, repeat);
        else
            fprintf(outfile, "store %s, %s_%d\n", value->data.store.value->name, value->data.store.dest->name, repeat);
    }else{
        if(value->data.store.value->kind == KOOPA_SELF_RVT_INTEGER)
            fprintf(outfile, "store %d, %s\n", value->data.store.value->data.Integer.value, value->data.store.dest->name);
        else
            fprintf(outfile, "store %s, %s\n", value->data.store.value->name, value->data.store.dest->name);
    }
}

static void Koopa_self_zero_init_value_dump(struct Koopa_Value *value, FILE *outfile){
    assert(value->kind == KOOPA_SELF_RVT_ZERO_INIT);
    fprintf(outfile, "zeroinit");
}

static void Koopa_self_aggregate_value_dump(struct Koopa_Value *value, FILE *outfile){
    assert(value->kind == KOOPA_SELF_RVT_AGGREGATE);
    fprintf(outfile, "{");
    void **objp = NULL;
    int dotcnt = 0;
    dyn_list_for_each(&value->data.aggregate.sub_list, objp){
        if(dotcnt != 0)
            fprintf(outfile, ", ");
        struct Koopa_Value *sub_value = (struct Koopa_Value *)(*objp);
        Koopa_self_value_dump(sub_value, outfile);
        dotcnt++;
    }
    fprintf(outfile, "}");
}

static void Koopa_self_getptr_value_dump(struct Koopa_Value *value, FILE *outfile){
    assert(value->kind == KOOPA_SELF_RVT_GET_PTR);
    dump_indent(outfile, 2);
    int repeat = (value->data.getptr.src->kind == KOOPA_SELF_RVT_GLOBAL_ALLOC) ? 0 : value->data.getptr.src->data.alloc.repeat;
    if((value->data.getptr.src->kind == KOOPA_SELF_RVT_GLOBAL_ALLOC) || (value->data.getptr.src->kind == KOOPA_SELF_RVT_ALLOC)){
        if(value->data.getptr.index_kind == KOOPA_SELF_RVT_INTEGER)
            fprintf(outfile, "%s = getptr %s_%d, %d\n", value->name, value->data.getptr.src->name, repeat, value->data.getptr.index->data.Integer.value);
        else
            fprintf(outfile, "%s = getptr %s_%d, %s\n", value->name, value->data.getptr.src->name, repeat, value->data.getptr.index->name);
    }else{
        if(value->data.getptr.index_kind == KOOPA_SELF_RVT_INTEGER)
            fprintf(outfile, "%s = getptr %s, %d\n", value->name, value->data.getptr.src->name, value->data.getptr.index->data.Integer.value);
        else
            fprintf(outfile, "%s = getptr %s, %s\n", value->name, value->data.getptr.src->name, value->data.getptr.index->name);
    }
}

static void Koopa_self_getelemptr_value_dump(struct Koopa_Value *value, FILE *outfile){
    assert(value->kind == KOOPA_SELF_RVT_GET_ELEM_PTR);
    dump_indent(outfile, 2);
    int repeat = (value->data.getelemptr.src->kind == KOOPA_SELF_RVT_GLOBAL_ALLOC) ? 0 : value->data.getelemptr.src->data.alloc.repeat;
    if((value->data.getelemptr.src->kind == KOOPA_SELF_RVT_GLOBAL_ALLOC) || (value->data.getelemptr.src->kind == KOOPA_SELF_RVT_ALLOC)){
        if(value->data.getelemptr.index_kind == KOOPA_SELF_RVT_INTEGER)
            fprintf(outfile, "%s = getelemptr %s_%d, %d\n", value->name, value->data.getelemptr.src->name, repeat, value->data.getelemptr.index->data.Integer.value);
        else
            fprintf(outfile, "%s = getelemptr %s_%d, %s\n", value->name, value->data.getelemptr.src->name, repeat, value->data.getelemptr.index->name);
    }else{
        if(value->data.getelemptr.index_kind == KOOPA_SELF_RVT_INTEGER)
            fprintf(outfile, "%s = getelemptr %s, %d\n", value->name, value->data.getelemptr.src->name, value->data.getelemptr.index->data.Integer.value);
        else
            fprintf(outfile, "%s = getelemptr %s, %s\n", value->name, value->data.getelemptr.src->name, value->data.getelemptr.index->name);
    }
}

static void Koopa_self_branch_value_dump(struct Koopa_Value *value, FILE *outfile){
    dump_indent(outfile, 2); fprintf(outfile, "br %s, %s, %s\n", value->data.branch.br_value->name, value->data.branch.true_Basic_block->name, value->data.branch.false_Basic_block->name);
}

static void Koopa_self_jump_value_dump(struct Koopa_Value *value, FILE *outfile){
    dump_indent(outfile, 2); fprintf(outfile, "jump %s\n", value->data.jump.Basic_block->name);
}

static void Koopa_self_call_value_dump(struct Koopa_Value *value, FILE *outfile){
    void **objp = NULL;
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
            assert(0);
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
        case KOOPA_SELF_RVT_AGGREGATE:
            Koopa_self_aggregate_value_dump(value, outfile);
            return;
        case KOOPA_SELF_RVT_GET_PTR:
            Koopa_self_getptr_value_dump(value, outfile);
            return;
        case KOOPA_SELF_RVT_GET_ELEM_PTR:
            Koopa_self_getelemptr_value_dump(value, outfile);
            return;
        case KOOPA_SELF_RVT_UNDEF:
        case KOOPA_SELF_RVT_FUNC_ARG_REF:
        case KOOPA_SELF_RVT_BLOCK_ARG_REF:
        default:
            printf("[value]: Unsupport type error\n");
            assert(0);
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
        assert(0);
    }
    Koopa_self_global_value_dump(&Program->global_value, outfile);
    Koopa_self_func_list_dump(&Program->func_list, outfile);
}
