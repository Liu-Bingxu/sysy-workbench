#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
// 为了解决windows上lint检查
#undef _WIN32
#undef _WIN64
#include "koopa_raw.h"
#include "util.h"

#define _koopa_raw_code2str(code) [code] = #code

const char *koopa_error_code_str_table[] = {
    /// No errors occurred.
    _koopa_raw_code2str(KOOPA_EC_SUCCESS),
    /// UTF-8 string conversion error.
    _koopa_raw_code2str(KOOPA_EC_INVALID_UTF8_STRING),
    /// File operation error.
    _koopa_raw_code2str(KOOPA_EC_INVALID_FILE),
    /// Koopa IR program parsing error.
    _koopa_raw_code2str(KOOPA_EC_INVALID_KOOPA_PROGRAM),
    /// IO operation error.
    _koopa_raw_code2str(KOOPA_EC_IO_ERROR),
    /// Byte array to C string conversion error.
    _koopa_raw_code2str(KOOPA_EC_NULL_BYTE_ERROR),
    /// Insufficient buffer length.
    _koopa_raw_code2str(KOOPA_EC_INSUFFICIENT_BUFFER_LENGTH),
    /// Mismatch of item kind in raw slice.
    _koopa_raw_code2str(KOOPA_EC_RAW_SLICE_ITEM_KIND_MISMATCH),
    /// Passing null pointers to `libkoopa`.
    _koopa_raw_code2str(KOOPA_EC_NULL_POINTER_ERROR),
    /// Mismatch of type.
    _koopa_raw_code2str(KOOPA_EC_TYPE_MISMATCH),
    /// Mismatch of function parameter number.
    _koopa_raw_code2str(KOOPA_EC_FUNC_PARAM_NUM_MISMATCH),
};

const char *koopa_error_code_str(koopa_error_code_t code){
    return koopa_error_code_str_table[code];
}

static koopa_raw_binary_op_t ast_optype2koopa_optype(Value_op_type_enum_t op_type){
    #define _ast_type(type) Value_op_##type 
    #define _koopa_type(type) KOOPA_RBO_##type
    static koopa_raw_binary_op_t ast_optype2koopa_optype_table[] = {
        [_ast_type(ne )]    = _koopa_type(NOT_EQ ),
        [_ast_type(eq )]    = _koopa_type(EQ ),
        [_ast_type(gt )]    = _koopa_type(GT ),
        [_ast_type(lt )]    = _koopa_type(LT ),
        [_ast_type(ge )]    = _koopa_type(GE ),
        [_ast_type(le )]    = _koopa_type(LE ),
        [_ast_type(add)]    = _koopa_type(ADD),
        [_ast_type(sub)]    = _koopa_type(SUB),
        [_ast_type(mul)]    = _koopa_type(MUL),
        [_ast_type(div)]    = _koopa_type(DIV),
        [_ast_type(mod)]    = _koopa_type(MOD),
        [_ast_type(and)]    = _koopa_type(AND),
        [_ast_type(or )]    = _koopa_type(OR ),
        [_ast_type(xor)]    = _koopa_type(XOR),
        [_ast_type(shl)]    = _koopa_type(SHL),
        [_ast_type(shr)]    = _koopa_type(SHR),
        [_ast_type(sar)]    = _koopa_type(SAR),
    };
    return ast_optype2koopa_optype_table[op_type];
}

static koopa_raw_type_t koopa_generate_func_type(struct FuncType *type, koopa_raw_slice_t *params){
    (void)type;
    koopa_raw_type_kind_t *raw_type = malloc(sizeof(koopa_raw_type_kind_t));
    if(raw_type == NULL){
        printf("[koopa_generate_func_type] malloc error\n");
        abort();
    }
    raw_type->tag = KOOPA_RTT_FUNCTION;
    raw_type->data.function.params.len  = params->len;
    raw_type->data.function.params.kind = KOOPA_RSIK_TYPE;
    raw_type->data.function.params.buffer = malloc(sizeof(void *) * params->len);
    if(raw_type->data.function.params.buffer == NULL){
        printf("[koopa_generate_func_type] malloc error\n");
        abort();
    }
    for(uint32_t i = 0; i < params->len; i++){
        koopa_raw_value_t value = params->buffer[i];
        raw_type->data.function.params.buffer[i] = value->ty;
    }
    koopa_raw_type_kind_t *ret = malloc(sizeof(koopa_raw_type_kind_t));
    if(ret == NULL){
        printf("[koopa_generate_func_type] malloc error\n");
        abort();
    }
    // 现在只会返回i32
    ret->tag = KOOPA_RTT_INT32;
    raw_type->data.function.ret = ret;
    return raw_type;
}

static koopa_raw_type_t koopa_generate_unit_type(void){
    koopa_raw_type_kind_t *raw_type = malloc(sizeof(koopa_raw_type_kind_t));
    if(raw_type == NULL){
        printf("[koopa_generate_unit_type] malloc error\n");
        abort();
    }
    raw_type->tag = KOOPA_RTT_UNIT;
    return raw_type;
}

static koopa_raw_type_t koopa_generate_i32_type(void){
    koopa_raw_type_kind_t *raw_type = malloc(sizeof(koopa_raw_type_kind_t));
    if(raw_type == NULL){
        printf("[koopa_generate_i32_type] malloc error\n");
        abort();
    }
    raw_type->tag = KOOPA_RTT_INT32;
    return raw_type;
}

static koopa_raw_type_t koopa_generate_point_type(koopa_raw_type_t subtype){
    koopa_raw_type_kind_t *raw_type = malloc(sizeof(koopa_raw_type_kind_t));
    if(raw_type == NULL){
        printf("[koopa_generate_point_type] malloc error\n");
        abort();
    }
    raw_type->tag = KOOPA_RTT_POINTER;
    raw_type->data.pointer.base = subtype;
    return raw_type;
}


static int koopa_type_eq(koopa_raw_type_t ltype, koopa_raw_type_t rtype){
    #define KOOPA_TYPE_EQ  1
    #define KOOPA_TYPE_NE  0
    assert(ltype->tag == rtype->tag);
    switch (ltype->tag) {
        case KOOPA_RTT_POINTER:
            return koopa_type_eq(ltype->data.pointer.base, rtype->data.pointer.base);
        case KOOPA_RTT_ARRAY:
            assert(ltype->data.array.len == rtype->data.array.len);
            return koopa_type_eq(ltype->data.array.base, rtype->data.array.base);
        case KOOPA_RTT_FUNCTION:
            assert(ltype->data.function.params.kind == KOOPA_RSIK_TYPE);
            assert(rtype->data.function.params.kind == KOOPA_RSIK_TYPE);
            assert(ltype->data.function.params.len == rtype->data.function.params.len);
            for(uint32_t i = 0; i < ltype->data.function.params.len; i++){
                if(koopa_type_eq(ltype->data.function.params.buffer[i], rtype->data.function.params.buffer[i]) == KOOPA_TYPE_NE)
                    return KOOPA_TYPE_NE;
            }
            return koopa_type_eq(ltype->data.function.ret, rtype->data.function.ret);
        case KOOPA_RTT_INT32:
        case KOOPA_RTT_UNIT:
            return KOOPA_TYPE_EQ;
        default:
            printf("[koopa_type_eq]: Unkown type errror\n");
            abort();
    }
}

static koopa_raw_type_t koopa_typedup(koopa_raw_type_t type){
    switch (type->tag) {
        case KOOPA_RTT_POINTER:
            return koopa_generate_point_type(koopa_typedup(type->data.pointer.base));
        case KOOPA_RTT_INT32:
            return koopa_generate_i32_type();
        case KOOPA_RTT_UNIT:
            return koopa_generate_unit_type();
        case KOOPA_RTT_ARRAY:
        case KOOPA_RTT_FUNCTION:
        default:
            printf("[koopa_type_eq]: Unkown type errror\n");
            abort();
    }
}

static koopa_error_code_t slice_insert(koopa_raw_slice_t *slice, const void *pvalue){
    slice->buffer = realloc(slice->buffer, sizeof(void *) * (slice->len + 1));
    if(slice->buffer == NULL){
        printf("[slice_insert] realloc error\n");
        abort();
    }
    slice->buffer[slice->len] = pvalue;
    slice->len++;
    return KOOPA_EC_SUCCESS;
}

static koopa_error_code_t koopa_generate_param(dynamic_list_t *param_list, koopa_raw_slice_t *params){
    params->kind = KOOPA_RSIK_VALUE;
    params->len  = (uint32_t)param_list->len;
    params->buffer = malloc(sizeof(void *) * param_list->len);
    if(params->buffer == NULL){
        printf("[koopa_generate_param] malloc error\n");
        abort();
    }
    void **objp = NULL;
    // uint32_t index = 0;
    dyn_list_for_each(param_list, objp){
        // TODO 现在没有参数
        abort();
    }
    return KOOPA_EC_SUCCESS;
}

static koopa_raw_value_t koopa_generate_integer_value(int value){
    koopa_raw_value_data_t *integer_value = malloc(sizeof(koopa_raw_value_data_t));
    if(integer_value == NULL){
        printf("[koopa_generate_integer_value] malloc error\n");
        abort();
    }
    integer_value->name = NULL;
    integer_value->kind.tag = KOOPA_RVT_INTEGER;
    integer_value->kind.data.integer.value = value;
    integer_value->ty = koopa_generate_i32_type();
    if(integer_value->ty == NULL){
        printf("[koopa_generate_integer_value]: koopa_generate_i32_type error\n");
        abort();
    }
    integer_value->used_by.kind = KOOPA_RSIK_VALUE;
    integer_value->used_by.len  = 0;
    integer_value->used_by.buffer = NULL;
    return integer_value;
}

static koopa_raw_value_t koopa_generate_alloc_value(const char *name){
    koopa_raw_value_data_t *alloc_value = malloc(sizeof(koopa_raw_value_data_t));
    if(alloc_value == NULL){
        printf("[koopa_generate_alloc_value] malloc error\n");
        abort();
    }
    alloc_value->name = name;
    alloc_value->kind.tag = KOOPA_RVT_ALLOC;
    koopa_raw_type_t subtype = koopa_generate_i32_type();
    if(subtype == NULL){
        printf("[koopa_generate_alloc_value]: koopa_generate_i32_type error\n");
        abort();
    }
    alloc_value->ty = koopa_generate_point_type(subtype);
    if(alloc_value->ty == NULL){
        printf("[koopa_generate_alloc_value]: koopa_generate_point_type error\n");
        abort();
    }
    alloc_value->used_by.kind = KOOPA_RSIK_VALUE;
    alloc_value->used_by.len  = 0;
    alloc_value->used_by.buffer = NULL;
    return alloc_value;
}

static koopa_raw_value_t koopa_generate_load_value(koopa_raw_value_t alloc_value){
    koopa_raw_value_data_t *load_value = malloc(sizeof(koopa_raw_value_data_t));
    if(load_value == NULL){
        printf("[koopa_generate_load_value] malloc error\n");
        abort();
    }
    load_value->name = NULL;
    load_value->kind.tag = KOOPA_RVT_LOAD;
    load_value->kind.data.load.src = alloc_value;
    koopa_error_code_t code = slice_insert((koopa_raw_slice_t *)&alloc_value->used_by, load_value);
    if(code != KOOPA_EC_SUCCESS){
        printf("[koopa_generate_load_value] increase used by error: %s\n", koopa_error_code_str(code));
        abort();
    }
    assert(alloc_value->ty->tag == KOOPA_RTT_POINTER);
    load_value->ty = koopa_typedup(alloc_value->ty->data.pointer.base);
    if(load_value->ty == NULL){
        printf("[koopa_generate_load_value]: koopa_typedup error\n");
        abort();
    }
    load_value->used_by.kind = KOOPA_RSIK_VALUE;
    load_value->used_by.len  = 0;
    load_value->used_by.buffer = NULL;
    return load_value;
}

static koopa_raw_value_t koopa_generate_store_value(koopa_raw_value_t alloc_value, koopa_raw_value_t data_value){
    koopa_raw_value_data_t *store_value = malloc(sizeof(koopa_raw_value_data_t));
    if(store_value == NULL){
        printf("[koopa_generate_store_value] malloc error\n");
        abort();
    }
    store_value->name = NULL;
    store_value->kind.tag = KOOPA_RVT_STORE;
    store_value->kind.data.store.dest = alloc_value;
    store_value->kind.data.store.value = data_value;
    koopa_error_code_t code = slice_insert((koopa_raw_slice_t *)&alloc_value->used_by, store_value);
    if(code != KOOPA_EC_SUCCESS){
        printf("[koopa_generate_store_value] increase used by error: %s\n", koopa_error_code_str(code));
        abort();
    }
    code = slice_insert((koopa_raw_slice_t *)&data_value->used_by, store_value);
    if(code != KOOPA_EC_SUCCESS){
        printf("[koopa_generate_store_value] increase used by error: %s\n", koopa_error_code_str(code));
        abort();
    }
    store_value->ty = koopa_generate_unit_type();
    if(store_value->ty == NULL){
        printf("[koopa_generate_store_value]: koopa_generate_unit_type error\n");
        abort();
    }
    store_value->used_by.kind = KOOPA_RSIK_VALUE;
    store_value->used_by.len  = 0;
    store_value->used_by.buffer = NULL;
    return store_value;
}

static koopa_raw_value_t koopa_generate_binary_value(koopa_raw_value_t lvalue, koopa_raw_value_t rvalue, koopa_raw_binary_op_t op){
    koopa_raw_value_data_t *binary_value = malloc(sizeof(koopa_raw_value_data_t));
    if(binary_value == NULL){
        printf("[koopa_generate_binary_value] malloc error\n");
        abort();
    }
    binary_value->name = NULL;
    binary_value->kind.tag = KOOPA_RVT_BINARY;
    binary_value->kind.data.binary.op  = op;
    binary_value->kind.data.binary.lhs = lvalue;
    binary_value->kind.data.binary.rhs = rvalue;
    koopa_error_code_t code = slice_insert((koopa_raw_slice_t *)&lvalue->used_by, binary_value);
    if(code != KOOPA_EC_SUCCESS){
        printf("[koopa_generate_binary_value] increase used by error: %s\n", koopa_error_code_str(code));
        abort();
    }
    code = slice_insert((koopa_raw_slice_t *)&rvalue->used_by, binary_value);
    if(code != KOOPA_EC_SUCCESS){
        printf("[koopa_generate_binary_value] increase used by error: %s\n", koopa_error_code_str(code));
        abort();
    }
    assert(koopa_type_eq(lvalue->ty, rvalue->ty));
    binary_value->ty = koopa_typedup(lvalue->ty);
    if(binary_value->ty == NULL){
        printf("[koopa_generate_binary_value]: koopa_typedup error\n");
        abort();
    }
    binary_value->used_by.kind = KOOPA_RSIK_VALUE;
    binary_value->used_by.len  = 0;
    binary_value->used_by.buffer = NULL;
    return binary_value;
}

static koopa_raw_value_t koopa_generate_ret_value(koopa_raw_value_t ret_value){
    koopa_raw_value_data_t *return_value = malloc(sizeof(koopa_raw_value_data_t));
    if(return_value == NULL){
        printf("[koopa_generate_ret_value] malloc error\n");
        abort();
    }
    return_value->name = NULL;
    return_value->kind.tag = KOOPA_RVT_RETURN;
    return_value->kind.data.ret.value = ret_value;
    koopa_error_code_t code = slice_insert((koopa_raw_slice_t *)&ret_value->used_by, return_value);
    if(code != KOOPA_EC_SUCCESS){
        printf("[koopa_generate_ret_value] increase used by error: %s\n", koopa_error_code_str(code));
        abort();
    }
    return_value->ty = koopa_generate_unit_type();
    return_value->used_by.kind = KOOPA_RSIK_VALUE;
    return_value->used_by.len  = 0;
    return_value->used_by.buffer = NULL;
    return return_value;
}

static koopa_raw_value_t koopa_generate_value_for_exp(struct Value *value, koopa_raw_slice_t *insts){
    koopa_error_code_t code = KOOPA_EC_SUCCESS;
    switch (value->type) {
        case Value_Integer:;
            koopa_raw_value_t value_Integer = koopa_generate_integer_value(((struct Value_Integer *)value)->integer);
            if(value_Integer == NULL){
                printf("[koopa_generate_value_for_exp] generate_integer error\n");
                abort();
            }
            return value_Integer;
        case Value_operation:;
            koopa_raw_value_t lvalue = koopa_generate_value_for_exp(((struct Value_operation *)value)->left, insts);
            if(lvalue == NULL){
                printf("[koopa_generate_value_for_exp] generate lvalue_for_exp error\n");
                abort();
            }
            koopa_raw_value_t rvalue = koopa_generate_value_for_exp(((struct Value_operation *)value)->right, insts);
            if(rvalue == NULL){
                printf("[koopa_generate_value_for_exp] generate rvalue_for_exp error\n");
                abort();
            }
            koopa_raw_value_t op_value = koopa_generate_binary_value(lvalue, rvalue, ast_optype2koopa_optype(((struct Value_operation *)value)->op_type));
            if(op_value == NULL){
                printf("[koopa_generate_value_for_exp] malloc error\n");
                abort();
            }
            code = slice_insert(insts, op_value);
            if(code != KOOPA_EC_SUCCESS){
                printf("[koopa_generate_value_for_exp] insert op inst error: %s\n", koopa_error_code_str(code));
                abort();
            }
            return op_value;
        case Value_Leftvalue:;
            koopa_raw_value_t alloc_value = symbol_list_find_Variable(value->name);
            if(alloc_value == NULL){
                printf("[koopa_generate_inst_from_assign] couldn't find value decl, name: %s\n", value->name);
                abort();
            }
            koopa_raw_value_t load_value = koopa_generate_load_value(alloc_value);
            if(load_value == NULL){
                printf("[koopa_generate_value_for_exp] generate load error\n");
                abort();
            }
            code = slice_insert(insts, load_value);
            if(code != KOOPA_EC_SUCCESS){
                printf("[koopa_generate_value_for_exp] insert load inst error: %s\n", koopa_error_code_str(code));
                abort();
            }
            return load_value;
        default:
            printf("Unkown type error\n");
            abort();
            break;
    }
}

static koopa_error_code_t koopa_generate_inst_from_Variable(struct Variable *Variable, koopa_raw_slice_t *insts){
    if(Variable->type == Variable_constant)
        return KOOPA_EC_SUCCESS;
    koopa_raw_value_t  alloc_value = koopa_generate_alloc_value(koopa_copy_name(name_symbol, Variable->name));
    int ret = symbol_list_append_value((void *)alloc_value, alloc_value->name);
    if(ret < 0){
        printf("[koopa_generate_inst_from_Variable] append_value error\n");
        abort();
    }
    koopa_error_code_t code = slice_insert(insts, alloc_value);
    if(code != KOOPA_EC_SUCCESS){
        printf("[koopa_generate_inst_from_Variable] insert inst error: %s\n", koopa_error_code_str(code));
        abort();
    }
    if(Variable->type == Variable_normal)
        return KOOPA_EC_SUCCESS;
    koopa_raw_value_t init_value = koopa_generate_value_for_exp(((struct Variable_with_init *)Variable)->init_value, insts);
    if(init_value == NULL){
        printf("[koopa_generate_inst_from_Variable] generate value_for_exp error\n");
        abort();
    }
    koopa_raw_value_t store_value = koopa_generate_store_value(alloc_value, init_value);
    code = slice_insert(insts, store_value);
    if(code != KOOPA_EC_SUCCESS){
        printf("[koopa_generate_inst_from_Variable] insert inst error: %s\n", koopa_error_code_str(code));
        abort();
    }
    return KOOPA_EC_SUCCESS;
}

static koopa_error_code_t koopa_generate_inst_from_assign(struct assign *assign, koopa_raw_slice_t *insts){
    koopa_raw_value_t store_value = koopa_generate_value_for_exp(assign->base.use_value, insts);
    if(store_value == NULL){
        printf("[koopa_generate_inst_from_assign] generate value_for_inst error\n");
        abort();
    }
    koopa_raw_value_t alloc_value = symbol_list_find_Variable(assign->lvalue->name);
    if(alloc_value == NULL){
        printf("[koopa_generate_inst_from_assign] couldn't find value decl, name: %s\n", assign->lvalue->name);
        abort();
    }
    koopa_raw_value_t value = koopa_generate_store_value(alloc_value, store_value);
    koopa_error_code_t code = slice_insert(insts, value);
    if(code != KOOPA_EC_SUCCESS){
        printf("[koopa_generate_inst_from_assign] insert inst error: %s\n", koopa_error_code_str(code));
        abort();
    }
    return KOOPA_EC_SUCCESS;
}

static koopa_error_code_t koopa_generate_inst_from_Stmt(struct Stmt *stmt, koopa_raw_slice_t *insts){
    koopa_raw_value_t ret_value = koopa_generate_value_for_exp(stmt->use_value, insts);
    if(ret_value == NULL){
        printf("[koopa_generate_inst_from_Stmt] generate value_for_exp error\n");
        abort();
    }
    if(stmt->Statement_type == Statement_exp){
        if(ret_value->kind.tag == KOOPA_RVT_INTEGER){
            koopa_error_code_t code = slice_insert(insts, ret_value);
            if(code != KOOPA_EC_SUCCESS){
                printf("[koopa_generate_inst_from_Stmt] insert exp inst error: %s\n", koopa_error_code_str(code));
                abort();
            }
        }
        return KOOPA_EC_SUCCESS;
    }
    koopa_raw_value_t value = koopa_generate_ret_value(ret_value);
    koopa_error_code_t code = slice_insert(insts, value);
    if(code != KOOPA_EC_SUCCESS){
        printf("[koopa_generate_inst] insert inst error: %s\n", koopa_error_code_str(code));
        abort();
    }
    return KOOPA_EC_SUCCESS;
}

static koopa_error_code_t koopa_generate_basic_block(struct Block *block, koopa_raw_slice_t *bbs, koopa_raw_basic_block_data_t *basic_block){
    koopa_error_code_t code = KOOPA_EC_SUCCESS;
    void **objp = NULL;
    // TODO 现在不会增加基本块
    (void)bbs;
    dyn_list_for_each(&block->stmt, objp){
        struct Stmt *stmt = (struct Stmt *)(*objp);
        struct Variable *Variable = (struct Variable *)(*objp);
        struct sub_block *sub_block = (struct sub_block *)(*objp);
        switch (stmt->Statement_type) {
            case Statement_sub_block:;
                int ret = symbol_list_append_sub_block();
                if(ret != 0){
                    printf("[%s]: symbol_list_append_sub_block error\n", __func__);
                    abort();
                }
                ret = koopa_generate_basic_block(sub_block->sub_block, bbs, basic_block);
                if(ret != 0){
                    printf("[%s]: koopa_generate_basic_block error\n", __func__);
                    abort();
                }
                ret = symbol_list_del_sub_block();
                if(ret != 0){
                    printf("[%s]: symbol_list_del_sub_block error\n", __func__);
                    abort();
                }
                break;
            case Statement_Variable:
                code = koopa_generate_inst_from_Variable(Variable, &basic_block->insts);
                if(code != KOOPA_EC_SUCCESS){
                    printf("[koopa_generate_basic_block] koopa_generate_inst_from_Variable error: %s\n", koopa_error_code_str(code));
                    abort();
                }
                break;
            case Statement_assign:
                code = koopa_generate_inst_from_assign((struct assign *)stmt, &basic_block->insts);
                if(code != KOOPA_EC_SUCCESS){
                    printf("[koopa_generate_basic_block] koopa_generate_inst_from_assign error: %s\n", koopa_error_code_str(code));
                    abort();
                }
                break;
            case Statement_exp:
            case Statement_return:
                code = koopa_generate_inst_from_Stmt(stmt, &basic_block->insts);
                if(code != KOOPA_EC_SUCCESS){
                    printf("[koopa_generate_basic_block] koopa_generate_inst_from_Stmt error: %s\n", koopa_error_code_str(code));
                    abort();
                }
                break;
            default:
                printf("Unkown type error\n");
                abort();
            }
    }
    return KOOPA_EC_SUCCESS;
}

static koopa_error_code_t koopa_generate_func_list(const dynamic_list_t *func_list, koopa_raw_slice_t *funcs){
    funcs->kind = KOOPA_RSIK_FUNCTION;
    funcs->len  = (uint32_t)func_list->len;
    funcs->buffer = malloc(sizeof(void *) * func_list->len);
    if(funcs->buffer == NULL){
        printf("[koopa_generate_func_list] malloc error\n");
        abort();
    }
    void **objp = NULL;
    uint32_t index = 0;
    dyn_list_for_each(func_list, objp){
        struct FuncDef *funcdef = (struct FuncDef *)(*objp);
        koopa_raw_function_data_t *func = malloc(sizeof(koopa_raw_function_data_t));
        if(func == NULL){
            printf("[koopa_generate_func_list] malloc error\n");
            abort();
        }
        func->name = koopa_copy_name(name_symbol, funcdef->ident);
        int ret = symbol_list_append_func(func, func->name);
        if(ret != 0){
            printf("[koopa_generate_func_list] symbol_list_append_func error\n");
            abort();
        }
        // TODO 现在没有参数
        dynamic_list_t param_list;
        dyn_list_init(&param_list);
        koopa_error_code_t code = koopa_generate_param(&param_list, &func->params);
        if(code != KOOPA_EC_SUCCESS){
            printf("[koopa_generate_ast_to_raw] generate param error: %s\n", koopa_error_code_str(code));
            abort();
        }
        func->ty = koopa_generate_func_type(funcdef->type, &func->params);
        if(func->ty == NULL){
            printf("[koopa_generate_ast_to_raw] generate type error\n");
            abort();
        }
        func->bbs.kind = KOOPA_RSIK_BASIC_BLOCK;
        func->bbs.len  = 1;
        func->bbs.buffer = malloc(sizeof(void *) * func->bbs.len);
        if(func->bbs.buffer == NULL){
            printf("[koopa_generate_ast_to_raw] malloc error\n");
            abort();
        }
        koopa_raw_basic_block_data_t *basic_block = malloc(sizeof(koopa_raw_basic_block_data_t));
        if(basic_block == NULL){
            printf("[koopa_generate_ast_to_raw] malloc error\n");
            abort();
        }
        // TODO 现在基本块没有参数
        code = koopa_generate_param(&param_list, &basic_block->params);
        if(code != KOOPA_EC_SUCCESS){
            printf("[koopa_generate_basic_block] generate param error: %s\n", koopa_error_code_str(code));
            abort();
        }
        // TODO 现在基本块没有被引用
        basic_block->used_by.len = 0;
        basic_block->used_by.kind = KOOPA_RSIK_VALUE;
        basic_block->used_by.buffer = NULL;
        basic_block->name = koopa_copy_name(temp_symbol, "entry");
        basic_block->insts.kind = KOOPA_RSIK_VALUE;
        basic_block->insts.len  = 0;
        basic_block->insts.buffer = NULL;
        func->bbs.buffer[0] = basic_block;
        code = koopa_generate_basic_block(funcdef->block, &func->bbs, basic_block);
        if(code != KOOPA_EC_SUCCESS){
            printf("[koopa_generate_ast_to_raw] generate basic block error: %s\n", koopa_error_code_str(code));
            abort();
        }
        funcs->buffer[index] = func;
        index++;
    }
    return KOOPA_EC_SUCCESS;
}

static koopa_error_code_t koopa_generate_global_value(const dynamic_list_t *global_value, koopa_raw_slice_t *values){
    values->kind = KOOPA_RSIK_VALUE;
    values->len  = (uint32_t)global_value->len;
    values->buffer = malloc(sizeof(void *) * values->len);
    if(values->buffer == NULL){
        printf("[koopa_generate_global_value] malloc error\n");
        abort();
    }
    void **objp = NULL;
    dyn_list_for_each(global_value, objp){
        // TODO 现在没有全局变量
        // struct Koopa_Value *value = (struct Koopa_Value *)(*objp);
        // koopa_raw_basic_block_data_t *Basic_block = malloc(sizeof(koopa_raw_basic_block_data_t));
    }
    return KOOPA_EC_SUCCESS;
}

koopa_raw_program_t koopa_generate_ast_to_raw(const struct BaseAST *ast){
    struct CompUnitAST *CompUnitAST = (struct CompUnitAST *)ast;
    symbol_list_init();
    koopa_raw_program_t raw;
    dynamic_list_t global_value;
    dyn_list_init(&global_value);
    koopa_error_code_t code = koopa_generate_global_value(&global_value, &raw.values);
    if(code != KOOPA_EC_SUCCESS){
        printf("[koopa_generate_ast_to_raw] generate global value error: %s\n", koopa_error_code_str(code));
        abort();
    }
    code = koopa_generate_func_list(&CompUnitAST->funcdef, &raw.funcs);
    if(code != KOOPA_EC_SUCCESS){
        printf("[koopa_generate_ast_to_raw] generate global value error: %s\n", koopa_error_code_str(code));
        abort();
    }
    symbol_list_del();
    return raw;
}

static void koopa_raw_destory_type(koopa_raw_type_t type);

// value 之间的依赖关系应该是有向无环图

static void koopa_raw_destory_value_used_by(koopa_raw_value_t value, const koopa_raw_slice_t *used_by){
    assert(used_by->kind == KOOPA_RSIK_VALUE);
    for (uint32_t i = 0; i < used_by->len; i++) {
        koopa_raw_value_data_t *used_value = (koopa_raw_value_data_t *)used_by->buffer[i];
        switch (used_value->kind.tag) {
            case KOOPA_RVT_BINARY:
                if(used_value->kind.data.binary.lhs == value)
                    used_value->kind.data.binary.lhs = NULL;
                if(used_value->kind.data.binary.rhs == value)
                    used_value->kind.data.binary.rhs = NULL;
                break;
            case KOOPA_RVT_RETURN:
                if(used_value->kind.data.ret.value == value)
                    used_value->kind.data.ret.value = NULL;
                break;
            case KOOPA_RVT_STORE:
                if(used_value->kind.data.store.value == value)
                    used_value->kind.data.store.value = NULL;
            case KOOPA_RVT_LOAD:
                break;
            case KOOPA_RVT_INTEGER:
            case KOOPA_RVT_ZERO_INIT:
            case KOOPA_RVT_UNDEF:
            case KOOPA_RVT_AGGREGATE:
            case KOOPA_RVT_FUNC_ARG_REF:
            case KOOPA_RVT_BLOCK_ARG_REF:
            case KOOPA_RVT_ALLOC:
            case KOOPA_RVT_GLOBAL_ALLOC:
            case KOOPA_RVT_GET_PTR:
            case KOOPA_RVT_GET_ELEM_PTR:
            case KOOPA_RVT_BRANCH:
            case KOOPA_RVT_JUMP:
            case KOOPA_RVT_CALL:
            default:
                printf("[koopa_raw_destory_value_used_by] Unsupport this type have sub type\n");
                abort();
        }
    }
}

static void koopa_raw_destory_value(koopa_raw_value_t value){
    if(value->name)
        free((void *)value->name);
    koopa_raw_destory_type(value->ty);
    switch (value->kind.tag) {
        case KOOPA_RVT_BINARY:
            if((value->kind.data.binary.lhs != NULL) && (value->kind.data.binary.lhs->kind.tag == KOOPA_RVT_INTEGER))
                koopa_raw_destory_value(value->kind.data.binary.lhs);
            if((value->kind.data.binary.rhs != NULL) && (value->kind.data.binary.rhs->kind.tag == KOOPA_RVT_INTEGER))
                koopa_raw_destory_value(value->kind.data.binary.rhs);
            break;
        case KOOPA_RVT_RETURN:
            if((value->kind.data.ret.value != NULL) && (value->kind.data.ret.value->kind.tag == KOOPA_RVT_INTEGER))
                koopa_raw_destory_value(value->kind.data.ret.value);
            break;
        case KOOPA_RVT_STORE:
            if((value->kind.data.store.value != NULL) && (value->kind.data.store.value->kind.tag == KOOPA_RVT_INTEGER))
                koopa_raw_destory_value(value->kind.data.store.value);
            break;
        case KOOPA_RVT_LOAD:
        case KOOPA_RVT_INTEGER:
        case KOOPA_RVT_ALLOC:
            break;
        case KOOPA_RVT_ZERO_INIT:
        case KOOPA_RVT_UNDEF:
        case KOOPA_RVT_AGGREGATE:
        case KOOPA_RVT_FUNC_ARG_REF:
        case KOOPA_RVT_BLOCK_ARG_REF:
        case KOOPA_RVT_GLOBAL_ALLOC:
        case KOOPA_RVT_GET_PTR:
        case KOOPA_RVT_GET_ELEM_PTR:
        case KOOPA_RVT_BRANCH:
        case KOOPA_RVT_JUMP:
        case KOOPA_RVT_CALL:
        default:
            printf("[koopa_raw_destory_value] Unsupport type error\n");
            abort();
    }
    koopa_raw_destory_value_used_by(value, &value->used_by);
    free(value->used_by.buffer);
    free((void *)value);
}

static void koopa_raw_destory_global_value(const koopa_raw_slice_t *values){
    // TODO 目前没有全局变量
    assert(values->kind == KOOPA_RSIK_VALUE);
    assert(values->len == 0);
    free(values->buffer);
}

static void koopa_raw_destory_type(koopa_raw_type_t type){
    switch (type->tag) {
        case KOOPA_RTT_FUNCTION:
            assert(type->data.function.params.kind == KOOPA_RSIK_TYPE);
            for (uint32_t i = 0; i < type->data.function.params.len; i++) {
                koopa_raw_type_t sub_type = type->data.function.params.buffer[i];
                assert(sub_type->tag != KOOPA_RTT_FUNCTION);
                koopa_raw_destory_type(sub_type);
            }
            free(type->data.function.params.buffer);
            assert(type->data.function.ret->tag != KOOPA_RTT_FUNCTION);
            koopa_raw_destory_type(type->data.function.ret);
        case KOOPA_RTT_INT32:
        case KOOPA_RTT_UNIT:
            free((void *)type);
            return;
        case KOOPA_RTT_POINTER:
            koopa_raw_destory_type(type->data.pointer.base);
            free((void *)type);
            return;
        case KOOPA_RTT_ARRAY:
        default:
            printf("Unsupport type error\n");
            abort();
    }
}

static void koopa_raw_destory_params(const koopa_raw_slice_t *params){
    // TODO 目前没有参数
    assert(params->kind == KOOPA_RSIK_VALUE);
    assert(params->len == 0);
    free(params->buffer);
}

static void koopa_raw_destory_insts(const koopa_raw_slice_t *insts){
    assert(insts->kind == KOOPA_RSIK_VALUE);
    for (uint32_t i = 0; i < insts->len; i++) {
        koopa_raw_value_t value = insts->buffer[i];
        koopa_raw_destory_value(value);
    }
    free(insts->buffer);
}

static void koopa_raw_destory_basic_block(koopa_raw_basic_block_t bb){
    if(bb->name)
        free((void *)bb->name);
    koopa_raw_destory_params(&bb->params);
    koopa_raw_destory_insts(&bb->insts);
    free(bb->used_by.buffer);
    free((void *)bb);
}

static void koopa_raw_destory_bbs(const koopa_raw_slice_t *bbs){
    assert(bbs->kind == KOOPA_RSIK_BASIC_BLOCK);
    for (uint32_t i = 0; i < bbs->len; i++) {
        koopa_raw_basic_block_t bb = bbs->buffer[i];
        koopa_raw_destory_basic_block(bb);
    }
    free(bbs->buffer);
}

static void koopa_raw_destory_func(koopa_raw_function_t func){
    if(func->name)
        free((void *)func->name);
    koopa_raw_destory_type(func->ty);
    koopa_raw_destory_params(&func->params);
    koopa_raw_destory_bbs(&func->bbs);
    free((void *)func);
}

static void koopa_raw_destory_funcs(const koopa_raw_slice_t *funcs){
    assert(funcs->kind == KOOPA_RSIK_FUNCTION);
    for (uint32_t i = 0; i < funcs->len; i++) {
        koopa_raw_function_t func = funcs->buffer[i];
        koopa_raw_destory_func(func);
    }
    free(funcs->buffer);
}

void koopa_raw_destory(const koopa_raw_program_t *raw){
    koopa_raw_destory_global_value(&raw->values);
    koopa_raw_destory_funcs(&raw->funcs);
}

koopa_error_code_t koopa_raw_dump(const koopa_raw_program_t *raw, FILE *outfile){
    koopa_program_t program = NULL;
    koopa_error_code_t code = koopa_generate_raw_to_koopa(raw, &program);
    if(code != KOOPA_EC_SUCCESS){
        printf("[koopa_raw_dump] generate error: %s\n", koopa_error_code_str(code));
        abort();
    }
    code = koopa_dump_to_raw(program, fileno(outfile));
    if(code != KOOPA_EC_SUCCESS){
        printf("[koopa_raw_dump] dump error: %s\n", koopa_error_code_str(code));
        abort();
    }
    koopa_delete_program(program);
    return KOOPA_EC_SUCCESS;
}

static void koopa_dump_type_debug(koopa_raw_type_t type, FILE *outfile, int indent){
    switch (type->tag) {
        case KOOPA_RTT_INT32:
            dump_indent(outfile, indent); fprintf(outfile, "type: i32\n");
            return;
        case KOOPA_RTT_UNIT:
            dump_indent(outfile, indent); fprintf(outfile, "type: no type is a unit\n");
            return;
        case KOOPA_RTT_FUNCTION:
            dump_indent(outfile, indent); fprintf(outfile, "type: func; param type: (\n");
            assert(type->data.function.params.kind == KOOPA_RSIK_TYPE);
            for(uint32_t i = 0; i < type->data.function.params.len; i++){
                koopa_raw_type_t param_sub_type = type->data.function.params.buffer[i];
                assert(param_sub_type->tag != KOOPA_RTT_UNIT);
                assert(param_sub_type->tag != KOOPA_RTT_FUNCTION);
                koopa_dump_type_debug(param_sub_type, outfile, indent + 1);
            }
            dump_indent(outfile, indent); fprintf(outfile, "); ret type: \n");
            koopa_dump_type_debug(type->data.function.ret, outfile, indent + 1);
            return;
        case KOOPA_RTT_POINTER:
            dump_indent(outfile, indent); fprintf(outfile, "type: point; subtype: \n");
            koopa_dump_type_debug(type->data.pointer.base, outfile, indent + 1);
            return;
        case KOOPA_RTT_ARRAY:
        default:
            printf("[koopa_dump_type_debug]: Unkown type error\n");
            abort();
    }
}

static void koopa_dump_inst_debug(koopa_raw_value_t value, FILE *outfile, int indent, const char *prefix);

static void koopa_dump_inst_kind_debug(koopa_raw_value_kind_t kind, FILE *outfile, int indent){
    #define __value_kind2str(code, str) [code] = #str,
    const char *value_kind2str_table[] = {
        __value_kind2str(KOOPA_RVT_INTEGER, 整数常量.)
        __value_kind2str(KOOPA_RVT_ZERO_INIT, 零初始化常量 (zeroinit).)
        __value_kind2str(KOOPA_RVT_UNDEF, 未定义值 (undef).)
        __value_kind2str(KOOPA_RVT_AGGREGATE, 聚合常量(如数组初始化列表).)
        __value_kind2str(KOOPA_RVT_FUNC_ARG_REF, 函数参数引用.)
        __value_kind2str(KOOPA_RVT_BLOCK_ARG_REF, 基本块参数引用.)
        __value_kind2str(KOOPA_RVT_ALLOC, 局部内存分配 (alloc).)
        __value_kind2str(KOOPA_RVT_GLOBAL_ALLOC, 全局内存分配 (global alloc).)
        __value_kind2str(KOOPA_RVT_LOAD, 内存读取 (load).)
        __value_kind2str(KOOPA_RVT_STORE, 内存写入 (store).)
        __value_kind2str(KOOPA_RVT_GET_PTR, 指针计算 (getptr).)
        __value_kind2str(KOOPA_RVT_GET_ELEM_PTR, 元素指针计算 (getelemptr).)
        __value_kind2str(KOOPA_RVT_BINARY, 二元运算.)
        __value_kind2str(KOOPA_RVT_BRANCH, 条件分支 (br).)
        __value_kind2str(KOOPA_RVT_JUMP, 无条件跳转 (jump).)
        __value_kind2str(KOOPA_RVT_CALL, 函数调用 (call).)
        __value_kind2str(KOOPA_RVT_RETURN, 函数返回 (ret).)
    };
    const char *op_type2str_table[] = {
        __value_kind2str(KOOPA_RBO_NOT_EQ, 不等于 (ne))
        __value_kind2str(KOOPA_RBO_EQ, 等于 (eq))
        __value_kind2str(KOOPA_RBO_GT, 大于 (gt))
        __value_kind2str(KOOPA_RBO_LT, 小于 (lt))
        __value_kind2str(KOOPA_RBO_GE, 大于等于 (ge))
        __value_kind2str(KOOPA_RBO_LE, 小于等于 (le))
        __value_kind2str(KOOPA_RBO_ADD, 加法 (add))
        __value_kind2str(KOOPA_RBO_SUB, 减法 (sub))
        __value_kind2str(KOOPA_RBO_MUL, 乘法 (mul))
        __value_kind2str(KOOPA_RBO_DIV, 除法 (div))
        __value_kind2str(KOOPA_RBO_MOD, 取模 (mod))
        __value_kind2str(KOOPA_RBO_AND, 按位与 (and))
        __value_kind2str(KOOPA_RBO_OR, 按位或 (or))
        __value_kind2str(KOOPA_RBO_XOR, 按位异或 (xor))
        __value_kind2str(KOOPA_RBO_SHL, 左移 (shl))
        __value_kind2str(KOOPA_RBO_SHR, 逻辑右移 (shr))
        __value_kind2str(KOOPA_RBO_SAR, 算术右移 (sar))
    };
    dump_indent(outfile, indent); fprintf(outfile, "kind-tag is %s\n", value_kind2str_table[kind.tag]);
    #define __value_kind(kind, str) case kind:
    switch (kind.tag) {
        __value_kind(KOOPA_RVT_INTEGER, 整数常量.)
            dump_indent(outfile, indent); fprintf(outfile, "kind-integer-value: %d\n", kind.data.integer.value);
            return;
        __value_kind(KOOPA_RVT_ZERO_INIT, 零初始化常量 (zeroinit).)
            abort();
        __value_kind(KOOPA_RVT_UNDEF, 未定义值 (undef).)
            abort();
        __value_kind(KOOPA_RVT_AGGREGATE, 聚合常量(如数组初始化列表).)
            abort();
        __value_kind(KOOPA_RVT_FUNC_ARG_REF, 函数参数引用.)
            abort();
        __value_kind(KOOPA_RVT_BLOCK_ARG_REF, 基本块参数引用.)
            abort();
        __value_kind(KOOPA_RVT_ALLOC, 局部内存分配 (alloc).)
            dump_indent(outfile, indent); fprintf(outfile, "normal alloc\n");
            return;
        __value_kind(KOOPA_RVT_GLOBAL_ALLOC, 全局内存分配 (global alloc).)
            abort();
        __value_kind(KOOPA_RVT_LOAD, 内存读取 (load).)
            dump_indent(outfile, indent); fprintf(outfile, "memory load\n");
            koopa_dump_inst_debug(kind.data.load.src, outfile, indent + 1, "src-");
            return;
        __value_kind(KOOPA_RVT_STORE, 内存写入 (store).)
            dump_indent(outfile, indent); fprintf(outfile, "memory store\n");
            koopa_dump_inst_debug(kind.data.store.dest, outfile, indent + 1, "dest-");
            koopa_dump_inst_debug(kind.data.store.value, outfile, indent + 1, "value-");
            return;
        __value_kind(KOOPA_RVT_GET_PTR, 指针计算 (getptr).)
            abort();
        __value_kind(KOOPA_RVT_GET_ELEM_PTR, 元素指针计算 (getelemptr).)
            abort();
        __value_kind(KOOPA_RVT_BINARY, 二元运算.)
            dump_indent(outfile, indent); fprintf(outfile, "kind-binary-op: %s\n", op_type2str_table[kind.data.binary.op]);
            koopa_dump_inst_debug(kind.data.binary.lhs, outfile, indent + 1, "left-");
            koopa_dump_inst_debug(kind.data.binary.rhs, outfile, indent + 1, "right-");
            return;
        __value_kind(KOOPA_RVT_BRANCH, 条件分支 (br).)
            abort();
        __value_kind(KOOPA_RVT_JUMP, 无条件跳转 (jump).)
            abort();
        __value_kind(KOOPA_RVT_CALL, 函数调用 (call).)
            abort();
        __value_kind(KOOPA_RVT_RETURN, 函数返回 (ret).)
            dump_indent(outfile, indent); fprintf(outfile, "kind-ret:\n");
            koopa_dump_inst_debug(kind.data.ret.value, outfile, indent + 1, "ret-");
            return;
    }
}

static void koopa_dump_inst_debug(koopa_raw_value_t value, FILE *outfile, int indent, const char *prefix){
    dump_indent(outfile, indent); fprintf(outfile, "%svalue: %s\n", prefix, (value->name) ? value->name : "(null)");
    koopa_dump_type_debug(value->ty, outfile, indent + 1);
    dump_indent(outfile, indent + 1); fprintf(outfile, "used-by-len:%d\n", value->used_by.len);
    // assert(value->used_by.len == 0);
    assert(value->used_by.kind == KOOPA_RSIK_VALUE);
    koopa_dump_inst_kind_debug(value->kind, outfile, indent + 1);
}

static void koopa_dump_bb_debug(koopa_raw_basic_block_t basic_block, FILE *outfile){
    // 不用indent。默认层级为2
    dump_indent(outfile, 2); fprintf(outfile, "basic_block :%s\n", basic_block->name);
    assert(basic_block->params.len == 0);
    assert(basic_block->params.kind == KOOPA_RSIK_VALUE);
    assert(basic_block->used_by.len == 0);
    assert(basic_block->used_by.kind == KOOPA_RSIK_VALUE);
    assert(basic_block->insts.kind == KOOPA_RSIK_VALUE);
    dump_indent(outfile, 2); fprintf(outfile, "values:\n");
    for(uint32_t i = 0; i < basic_block->insts.len; i++){
        koopa_raw_value_t value = basic_block->insts.buffer[i];
        koopa_dump_inst_debug(value, outfile, 3, "");
    }
}

static void koopa_dump_func_debug(koopa_raw_function_t func, FILE *outfile){
    // 不用indent。默认层级为1
    dump_indent(outfile, 1); fprintf(outfile, "func :%s\n", func->name);
    assert(func->ty->tag == KOOPA_RTT_FUNCTION);
    koopa_dump_type_debug(func->ty, outfile, 1);
    assert(func->params.len == 0);
    assert(func->params.kind == KOOPA_RSIK_VALUE);
    assert(func->bbs.kind == KOOPA_RSIK_BASIC_BLOCK);
    dump_indent(outfile, 1); fprintf(outfile, "bbs:\n");
    for(uint32_t i = 0; i < func->bbs.len; i++){
        koopa_raw_basic_block_t bb = func->bbs.buffer[i];
        koopa_dump_bb_debug(bb, outfile);
    }
}

static void koopa_dump_funcs_debug(const koopa_raw_slice_t *funcs, FILE *outfile){
    // 不用indent。默认层级为0
    assert(funcs->kind == KOOPA_RSIK_FUNCTION);
    assert(funcs->len == 1);
    fprintf(outfile, "funcs:\n");
    koopa_dump_func_debug(funcs->buffer[0], outfile);
}

void koopa_raw_dump_debug(const koopa_raw_program_t *raw, FILE *outfile){
    // global value 不管
    koopa_dump_funcs_debug(&raw->funcs, outfile);
}


