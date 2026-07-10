#include <stdlib.h>
#include <string.h>
#include "util.h"
#include "koopa_self.h"

static int get_temp_label_num(void){
    static int num = -1;
    num++;
    return num;
}

static const char *get_temp_name(void){
    char *str = (char *)koopa_num2str(get_temp_label_num());
    const char *name = koopa_copy_name(temp_symbol, str);
    free(str);
    return name;
}

static void dump_indent(FILE *outfile, int indent){
    for(; indent > 0; indent--)
        fprintf(outfile, "    ");
}

static struct Koopa_type *AST2Koopa_type(struct FuncType *ast_type){
    struct Koopa_type *type = malloc(sizeof(struct Koopa_type));
    if(type == NULL){
        printf("[AST2Koopa_type]: malloc error\n");
        abort();
    }
    type->type = KOOPA_SELF_RTT_INT32;
    // TODO 现在没有其他类型
    (void)ast_type;
    return type;
}

static int Koopa_parser_global_value(struct CompUnitAST *ast, struct Koopa_Global_Values *global_values){
    // TODO 现在没有全局变量
    (void)ast;
    (void)global_values;
    return 0;
}

static struct Koopa_Value * Koopa_parser_temp_value(struct Value *value, dynamic_list_t *value_dyn_list){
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
        case Value_Leftvalue:
            printf("Unsupport type error\n");
            abort();
        case Value_operation:;
            struct Koopa_Value *left  = Koopa_parser_temp_value(((struct Value_operation *)value)->left, value_dyn_list);
            if(left == NULL){
                printf("[Koopa_parser_temp_value]: Koopa_parser_temp_value left error\n");
                abort();
            }
            struct Koopa_Value *right = Koopa_parser_temp_value(((struct Value_operation *)value)->right, value_dyn_list);
            if(right == NULL){
                printf("[Koopa_parser_temp_value]: Koopa_parser_temp_value right error\n");
                abort();
            }
            koopa_value->kind = KOOPA_SELF_RVT_BINARY;
            koopa_value->name = get_temp_name();
            koopa_value->data.Operation.left  = left;
            koopa_value->data.Operation.right = right;
            koopa_value->data.Operation.op_type = ((struct Value_operation *)value)->op_type;
            dyn_list_push_linear(value_dyn_list, koopa_value, 1);
            break;
        default:
            printf("Unsupport type error\n");
            abort();
            break;
    }
    return koopa_value;
}

static int Koopa_parser_block(struct Block *Block, dynamic_list_t *koopa_block_list){
    struct Koopa_Basic_block *Basic_block = malloc(sizeof(struct Koopa_Basic_block));
    if(Basic_block == NULL){
        printf("[Koopa_parser_block]: malloc error\n");
        abort();
    }
    Basic_block->name = strdup("%entry");
    dyn_list_init(&Basic_block->value_dyn_list);
    void **objp = NULL;
    dyn_list_for_each(&Block->stmt, objp){
        struct Stmt *stmt = (struct Stmt *)(*objp);
        struct Variable *Variable = (struct Variable *)(*objp);
        // 跳过常量语句，因为它的作用已经在reduce中完成了
        if((stmt->Statement_type == Statement_Variable) && (Variable->type == Variable_constant))
            continue;
        struct Koopa_Value *value = malloc(sizeof(struct Koopa_Value));
        if(value == NULL){
            printf("[Koopa_parser_block]: malloc error\n");
            abort();
        }
        struct Koopa_Value *ret_value = Koopa_parser_temp_value(stmt->ret_value, &Basic_block->value_dyn_list);
        if(ret_value == NULL){
            printf("[Koopa_parser_block]: Koopa_parser_temp_value error\n");
            abort();
        }
        value->kind = KOOPA_SELF_RVT_RETURN;
        value->data.Return.value = ret_value;
        dyn_list_push_linear(&Basic_block->value_dyn_list, value, 1);
    }
    dyn_list_push_linear(koopa_block_list, Basic_block, 1);
    return 0;
}

static int Koopa_parser_func_def_list(dynamic_list_t *funcdef_list, dynamic_list_t *koopa_funcdef_list){
    void **objp = NULL;
    dyn_list_for_each(funcdef_list, objp){
        struct FuncDef *funcdef = (struct FuncDef *)(*objp);
        struct Koopa_Function *func_def = malloc(sizeof(struct Koopa_Function));
        if(func_def == NULL)
            return -1;
        func_def->name = (char *)koopa_copy_name(name_symbol, funcdef->ident);
        if(func_def->name == NULL){
            printf("[Koopa_parser_func_def_list]: koopa_copy_name error\n");
            abort();
        }
        func_def->type = AST2Koopa_type(funcdef->type);
        // TODO 现在没有函数参数
        dyn_list_init(&func_def->paramter_dyn_list);
        dyn_list_init(&func_def->block_dyn_list);
        Koopa_parser_block(funcdef->block, &func_def->block_dyn_list);
        dyn_list_push_linear(koopa_funcdef_list, func_def, 1);
    }
    return 0;
}

int Koopa_self_Program_parser(struct CompUnitAST *ast, struct Koopa_Program **Programp){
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
    return 0;
}

static void Koopa_self_type_destory(struct Koopa_type *type){
    if(type->type == KOOPA_SELF_RTT_POINTER){
        struct Koopa_type_point *point = (struct Koopa_type_point *)type;
        Koopa_self_type_destory(point->basic_type);
    }
    free(type);
}

static void Koopa_self_value_destory(struct Koopa_Value *value){
    switch (value->kind) {
        case KOOPA_SELF_RVT_RETURN:
            if(value->data.Return.value->kind != KOOPA_SELF_RVT_BINARY)
                Koopa_self_value_destory(value->data.Return.value);
        case KOOPA_SELF_RVT_INTEGER:
            break;
        case KOOPA_SELF_RVT_ZERO_INIT:
        case KOOPA_SELF_RVT_UNDEF:
        case KOOPA_SELF_RVT_AGGREGATE:
        case KOOPA_SELF_RVT_FUNC_ARG_REF:
        case KOOPA_SELF_RVT_BLOCK_ARG_REF:
        case KOOPA_SELF_RVT_ALLOC:
        case KOOPA_SELF_RVT_GLOBAL_ALLOC:
        case KOOPA_SELF_RVT_LOAD:
        case KOOPA_SELF_RVT_STORE:
        case KOOPA_SELF_RVT_GET_PTR:
        case KOOPA_SELF_RVT_GET_ELEM_PTR:
        case KOOPA_SELF_RVT_BINARY:
        case KOOPA_SELF_RVT_BRANCH:
        case KOOPA_SELF_RVT_JUMP:
        case KOOPA_SELF_RVT_CALL:
        default:
            printf("Unsupport type error\n");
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
    free(Block->name);
    void **objp;
    dyn_list_for_each(&Block->value_dyn_list, objp){
        struct Koopa_Value *value = (struct Koopa_Value *)(*objp);
        Koopa_self_value_destory(value);
    }
    dyn_list_del(&Block->value_dyn_list);
    free(Block);
}

static void Koopa_self_param_destory(struct Koopa_Paramter *param){
    free(param->name);
    Koopa_self_type_destory(param->type);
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
    if(type->type != KOOPA_SELF_RTT_INT32){
        printf("Now don't support other type(not i32)\n");
        abort();
    }
    fprintf(outfile, "i32");
}

static void Koopa_self_integer_value_dump(struct Koopa_Value *value, FILE *outfile, int indent){
    dump_indent(outfile, indent); fprintf(outfile, "%s = %d\n", value->name, value->data.Integer.value);
}

static void Koopa_self_binary_value_dump(struct Koopa_Value *value, FILE *outfile, int indent){
    dump_indent(outfile, indent); 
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

static void Koopa_self_ret_value_dump(struct Koopa_Value *value, FILE *outfile, int indent){
    switch (value->data.Return.value->kind) {
        case KOOPA_SELF_RVT_INTEGER:
            dump_indent(outfile, indent); fprintf(outfile, "ret %d\n", value->data.Return.value->data.Integer.value);
            return;
        case KOOPA_SELF_RVT_BINARY:
            dump_indent(outfile, indent); fprintf(outfile, "ret %s\n", value->data.Return.value->name);
            return;
        case KOOPA_SELF_RVT_RETURN:
        case KOOPA_SELF_RVT_ZERO_INIT:
        case KOOPA_SELF_RVT_UNDEF:
        case KOOPA_SELF_RVT_AGGREGATE:
        case KOOPA_SELF_RVT_FUNC_ARG_REF:
        case KOOPA_SELF_RVT_BLOCK_ARG_REF:
        case KOOPA_SELF_RVT_ALLOC:
        case KOOPA_SELF_RVT_GLOBAL_ALLOC:
        case KOOPA_SELF_RVT_LOAD:
        case KOOPA_SELF_RVT_STORE:
        case KOOPA_SELF_RVT_GET_PTR:
        case KOOPA_SELF_RVT_GET_ELEM_PTR:
        case KOOPA_SELF_RVT_BRANCH:
        case KOOPA_SELF_RVT_JUMP:
        case KOOPA_SELF_RVT_CALL:
        default:
            printf("Unsupport type error\n");
            abort();
            break;
    }

}

static void Koopa_self_value_dump(struct Koopa_Value *value, FILE *outfile, int indent){
    switch (value->kind) {
        case KOOPA_SELF_RVT_INTEGER:
            Koopa_self_integer_value_dump(value, outfile, indent);
            return;
        case KOOPA_SELF_RVT_BINARY:
            Koopa_self_binary_value_dump(value, outfile, indent);
            return;
        case KOOPA_SELF_RVT_RETURN:
            Koopa_self_ret_value_dump(value, outfile, indent);
            return;
        case KOOPA_SELF_RVT_ZERO_INIT:
        case KOOPA_SELF_RVT_UNDEF:
        case KOOPA_SELF_RVT_AGGREGATE:
        case KOOPA_SELF_RVT_FUNC_ARG_REF:
        case KOOPA_SELF_RVT_BLOCK_ARG_REF:
        case KOOPA_SELF_RVT_ALLOC:
        case KOOPA_SELF_RVT_GLOBAL_ALLOC:
        case KOOPA_SELF_RVT_LOAD:
        case KOOPA_SELF_RVT_STORE:
        case KOOPA_SELF_RVT_GET_PTR:
        case KOOPA_SELF_RVT_GET_ELEM_PTR:
        case KOOPA_SELF_RVT_BRANCH:
        case KOOPA_SELF_RVT_JUMP:
        case KOOPA_SELF_RVT_CALL:
        default:
            printf("Unsupport type error\n");
            abort();
            break;
    }
}

static void Koopa_self_global_value_dump(struct Koopa_Global_Values *global_value, FILE *outfile, int indent){
    // TODO 现在没有全局参数
    (void)global_value;
    (void)outfile;
    (void)indent;
}

static void Koopa_self_block_dump(struct Koopa_Basic_block *Block, FILE *outfile, int indent){
    dump_indent(outfile, indent); fprintf(outfile, "%s:\n", Block->name);
    void **objp;
    dyn_list_for_each(&Block->value_dyn_list, objp){
        struct Koopa_Value *value = (struct Koopa_Value *)(*objp);
        Koopa_self_value_dump(value, outfile, indent + 1);
    }
}

static void Koopa_self_param_dump(struct Koopa_Paramter *param, FILE *outfile){
    // TODO 现在没有参数
    (void)param;
    (void)outfile;
}

static void Koopa_self_func_def_dump(struct Koopa_Function *func, FILE *outfile, int indent){
    dump_indent(outfile, indent); fprintf(outfile, "fun %s(", func->name);
    void **objp;
    dyn_list_for_each(&func->paramter_dyn_list, objp){
        struct Koopa_Paramter *param = (struct Koopa_Paramter *)(*objp);
        Koopa_self_param_dump(param, outfile);
    }
    fprintf(outfile, "): ");
    Koopa_self_type_dump(func->type, outfile);
    fprintf(outfile, " {\n");
    dyn_list_for_each(&func->block_dyn_list, objp){
        struct Koopa_Basic_block *Block = (struct Koopa_Basic_block *)(*objp);
        Koopa_self_block_dump(Block, outfile, indent + 1);
    }
    dump_indent(outfile, indent); fprintf(outfile, "}\n");
}

static void Koopa_self_func_list_dump(struct Koopa_Func_list *func_list, FILE *outfile, int indent){
    void **objp;
    dyn_list_for_each(&func_list->func_dyn_list, objp){
        struct Koopa_Function *func = (struct Koopa_Function *)(*objp);
        Koopa_self_func_def_dump(func, outfile, indent);
    }
}

void Koopa_self_Program_dump(struct Koopa_Program *Program, FILE *outfile){
    if(Program == NULL){
        printf("[Koopa_self_Program_dump]: Program is NULL\n");
        abort();
    }
    Koopa_self_global_value_dump(&Program->global_value, outfile, 0);
    Koopa_self_func_list_dump(&Program->func_list, outfile, 0);
}
