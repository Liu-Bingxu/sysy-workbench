#include <stdlib.h>
#include <string.h>
#include "koopa_self.h"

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
    type->type = KOOPA_RTT_INT32;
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

static int Koopa_parser_block(struct Block *Block, dynamic_list_t *koopa_block_list){
    void **objp = NULL;
    dyn_list_for_each(&Block->stmt, objp){
        struct Stmt *stmt = (struct Stmt *)(*objp);
        struct Koopa_Basic_block *Basic_block = malloc(sizeof(struct Koopa_Basic_block));
        if(Basic_block == NULL){
            printf("[Koopa_parser_block]: malloc error\n");
            abort();
        }
        Basic_block->name = strdup("%entry");
        dyn_list_init(&Basic_block->value_dyn_list);
        struct Koopa_Value *value = malloc(sizeof(struct Koopa_Value));
        if(value == NULL){
            printf("[Koopa_parser_block]: malloc error\n");
            abort();
        }
        value->kind = KOOPA_RVT_RETURN;
        value->Return.value = stmt->int_const;
        dyn_list_push_linear(&Basic_block->value_dyn_list, value, 1);
        dyn_list_push_linear(koopa_block_list, Basic_block, 1);
    }
    return 0;
}

static int Koopa_parser_func_def_list(dynamic_list_t *funcdef_list, dynamic_list_t *koopa_funcdef_list){
    void **objp = NULL;
    dyn_list_for_each(funcdef_list, objp){
        struct FuncDef *funcdef = (struct FuncDef *)(*objp);
        struct Koopa_Function *func_def = malloc(sizeof(struct Koopa_Function));
        if(func_def == NULL)
            return -1;
        int n = snprintf(NULL, 0, "@%s", funcdef->ident);
        if(n < 0){
            printf("[Koopa_parser_func_def_list]: first snprintf error\n");
            abort();
        }
        char *name = malloc((size_t)n +1);
        if(name == NULL){
            printf("[Koopa_parser_func_def_list]: malloc error\n");
            abort();
        }
        int new_n = snprintf(name, (size_t)n + 1, "@%s", funcdef->ident);
        if(new_n != n){
            printf("[Koopa_parser_func_def_list]: second snprintf error\n");
            abort();
        }
        func_def->name = name;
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
    if(type->type == KOOPA_RTT_POINTER){
        struct Koopa_type_point *point = (struct Koopa_type_point *)type;
        Koopa_self_type_destory(point->basic_type);
    }
    free(type);
}

static void Koopa_self_value_destory(struct Koopa_Value *value){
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
    if(type->type != KOOPA_RTT_INT32){
        printf("Now don't support other type(not i32)\n");
        abort();
    }
    fprintf(outfile, "i32");
}

static void Koopa_self_value_dump(struct Koopa_Value *value, FILE *outfile, int indent){
    if(value->kind != KOOPA_RVT_RETURN){
        printf("Now don't support other type(not return)\n");
        abort();
    }
    dump_indent(outfile, indent); fprintf(outfile, "ret %d\n", value->Return.value);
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
