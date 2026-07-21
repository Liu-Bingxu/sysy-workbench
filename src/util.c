#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "util.h"

static uint32_t if_index = (uint32_t)-1;
static uint32_t while_index = (uint32_t)-1;
static uint32_t and_index = (uint32_t)-1;
static uint32_t or_index = (uint32_t)-1;
static uint32_t temp_index = (uint32_t)-1;

uint32_t get_if_index(void){
    if_index++;
    return if_index;
}

uint32_t get_while_index(void){
    while_index++;
    return while_index;
}

uint32_t get_and_index(void){
    and_index++;
    return and_index;
}

uint32_t get_or_index(void){
    or_index++;
    return or_index;
}

void temp_index_clear(void){
    if_index = (uint32_t)-1;
    while_index = (uint32_t)-1;
    and_index = (uint32_t)-1;
    or_index = (uint32_t)-1;
    temp_index = (uint32_t)-1;
}

static struct symbol_list symbol_list;

int symbol_list_append_global_value(void *data, const char *name){
    struct symbol_node *symbol = malloc(sizeof(struct symbol_node));
    if(symbol == NULL){
        printf("[%s]: malloc error\n", __func__);
        abort();
    }
    symbol->data = data;
    symbol->name = name;
    void **objp = NULL;
    dyn_list_for_each(&symbol_list.global_value, objp){
        struct symbol_name *node = (struct symbol_name *)(*objp);
        if(strcmp(node->name, symbol->name) == 0){
            printf("Redefinition of '%s' as global value symbol clang(Redefinition)\n", symbol->name);
            abort();
        }
    }
    dyn_list_push_double(&symbol_list.global_value, symbol);
    return 0;
}

int symbol_list_append_func(void *data, const char *name){
    assert(symbol_list.sub_block_symbol == NULL);
    assert(symbol_list.sub_block_symbol_final == NULL);
    void **objp = NULL;
    dyn_list_for_each(&symbol_list.func_value_name, objp){
        struct symbol_name *node = (struct symbol_name *)(*objp);
        free((void *)node->name);
        free(node);
    }
    dyn_list_del(&symbol_list.func_value_name);
    dyn_list_init(&symbol_list.func_value_name);
    dyn_list_for_each(&symbol_list.func_value, objp){
        struct symbol_node *node = (struct symbol_node *)(*objp);
        free(node);
    }
    dyn_list_del(&symbol_list.func_value);
    dyn_list_init(&symbol_list.func_value);
    struct symbol_node *symbol = malloc(sizeof(struct symbol_node));
    if(symbol == NULL){
        printf("[symbol_list_append_func]: malloc error\n");
        abort();
    }
    symbol->data = data;
    symbol->name = name;
    dyn_list_for_each(&symbol_list.global_value, objp){
        struct symbol_node *node = (struct symbol_node *)(*objp);
        if(strcmp(node->name, symbol->name) == 0){
            printf("Redefinition of '%s' as different kind of symbol clang(redefinition_different_kind)\n", symbol->name);
            abort();
        }
    }
    dyn_list_for_each(&symbol_list.func_list, objp){
        struct symbol_node *node = (struct symbol_node *)(*objp);
        if(strcmp(node->name, symbol->name) == 0){
            printf("Redefinition of '%s' clang(redefinition)\n", symbol->name);
            abort();
        }
    }
    dyn_list_push_double(&symbol_list.func_list, symbol);
    return 0;
}

int symbol_list_append_value(void *data, const char *name){
    struct symbol_node *symbol = malloc(sizeof(struct symbol_node));
    if(symbol == NULL){
        printf("[symbol_list_append_value]: malloc error\n");
        abort();
    }
    symbol->data = data;
    symbol->name = name;
    void **objp = NULL;
    int repeat = 0;
    dyn_list_for_each(&symbol_list.func_value_name, objp){
        struct symbol_name *node = (struct symbol_name *)(*objp);
        if(strcmp(node->name, symbol->name) == 0){
            repeat = node->repeat + 1;
            node->repeat++;
            break;
        }
    }
    if(repeat == 0){
        struct symbol_name *node = malloc(sizeof(struct symbol_name ));
        node->name = strdup(symbol->name);
        node->repeat = 0;
        dyn_list_push_double(&symbol_list.func_value_name, node);
    }
    dyn_list_for_each(&symbol_list.global_value, objp){
        struct symbol_node *node = (struct symbol_node *)(*objp);
        if(strcmp(node->name, symbol->name) == 0){
            printf("[Warning]: Declaration shadows a variable in the global scope;name:%s clang(-Wshadow)\n", symbol->name);
            repeat++;
        }
    }
    dyn_list_for_each(&symbol_list.func_value, objp){
        struct symbol_node *node = (struct symbol_node *)(*objp);
        if(strcmp(node->name, symbol->name) == 0){
            if(symbol_list.sub_block_symbol_final == NULL){
                printf("Redefinition of '%s' clang(redefinition)\n", symbol->name);
                abort();
            }else{
                printf("[Warning]: Declaration shadows a variable in the local scope;name:%s clang(-Wshadow)\n", symbol->name);
            }
        }
    }
    struct sub_block_symbol *sub_list = symbol_list.sub_block_symbol;
    while(sub_list != NULL){
        dyn_list_for_each(&sub_list->sub_block_symbol, objp){
            struct symbol_node *node = (struct symbol_node *)(*objp);
            if(strcmp(node->name, symbol->name) == 0){
                if(symbol_list.sub_block_symbol_final == sub_list){
                    printf("Redefinition of '%s' clang(redefinition)\n", symbol->name);
                    abort();
                }else{
                    printf("[Warning]: Declaration shadows a variable in the local scope;name:%s clang(-Wshadow)\n", symbol->name);
                }
            }
        }
        sub_list = sub_list->next;
    }
    if(symbol_list.sub_block_symbol_final == NULL)
        dyn_list_push_double(&symbol_list.func_value, symbol);
    else
        dyn_list_push_double(&symbol_list.sub_block_symbol_final->sub_block_symbol, symbol);
    return repeat;
}

int symbol_list_append_sub_block(void){
    struct sub_block_symbol *sub_list = malloc(sizeof(struct sub_block_symbol));
    if(sub_list == NULL){
        printf("[symbol_list_append_sub_block]: malloc error\n");
        abort();
    }
    dyn_list_init(&sub_list->sub_block_symbol);
    if(symbol_list.sub_block_symbol == NULL){
        symbol_list.sub_block_symbol = sub_list;
        symbol_list.sub_block_symbol_final = sub_list;
        sub_list->prev = sub_list->next = NULL;
        return 0;
    }
    symbol_list.sub_block_symbol_final->next = sub_list;
    sub_list->prev = symbol_list.sub_block_symbol_final;
    symbol_list.sub_block_symbol_final = sub_list;
    sub_list->next = NULL;
    return 0;
}

int symbol_list_del_sub_block(void){
    assert(symbol_list.sub_block_symbol_final);
    struct sub_block_symbol *sub_list = symbol_list.sub_block_symbol_final;
    void **objp = NULL;
    dyn_list_for_each(&symbol_list.sub_block_symbol_final->sub_block_symbol, objp){
        struct symbol_node *symbol = (struct symbol_node *)(*objp);
        free(symbol);
    }
    dyn_list_del(&symbol_list.sub_block_symbol_final->sub_block_symbol);
    symbol_list.sub_block_symbol_final = symbol_list.sub_block_symbol_final->prev;
    free(sub_list);
    if(symbol_list.sub_block_symbol_final == NULL)
        symbol_list.sub_block_symbol = NULL;
    else
        symbol_list.sub_block_symbol_final->next = NULL;
    return 0;
}

void *symbol_list_find_func(const char *name){
    void **objp = NULL;
    dyn_list_for_each(&symbol_list.func_list, objp){
        struct symbol_node *symbol = (struct symbol_node *)(*objp);
        if(strcmp(symbol->name, name) == 0)
            return symbol->data;
    }
    return NULL;
}

void *symbol_list_find_Variable(const char *name){
    void **objp = NULL;
    struct sub_block_symbol *sub_list = symbol_list.sub_block_symbol_final;
    while(sub_list != NULL){
        dyn_list_for_each(&sub_list->sub_block_symbol, objp){
            struct symbol_node *node = (struct symbol_node *)(*objp);
            if(strcmp(node->name, name) == 0)
                return node->data;
        }
        sub_list = sub_list->prev;
    }
    dyn_list_for_each(&symbol_list.func_value, objp){
        struct symbol_node *symbol = (struct symbol_node *)(*objp);
        if(strcmp(symbol->name, name) == 0)
            return symbol->data;
    }
    dyn_list_for_each(&symbol_list.global_value, objp){
        struct symbol_node *symbol = (struct symbol_node *)(*objp);
        if(strcmp(symbol->name, name) == 0)
            return symbol->data;
    }
    return NULL;
}

void symbol_list_init(void){
    dyn_list_init(&symbol_list.global_value);
    dyn_list_init(&symbol_list.func_list);
    dyn_list_init(&symbol_list.func_value);
    dyn_list_init(&symbol_list.func_value_name);
    symbol_list.sub_block_symbol = NULL;
    symbol_list.sub_block_symbol_final = NULL;
}

void symbol_list_del(void){
    assert(symbol_list.sub_block_symbol == NULL);
    assert(symbol_list.sub_block_symbol_final == NULL);
    void **objp = NULL;
    dyn_list_for_each(&symbol_list.global_value, objp){
        struct symbol_node *symbol = (struct symbol_node *)(*objp);
        free(symbol);
    }
    dyn_list_del(&symbol_list.global_value);
    dyn_list_for_each(&symbol_list.func_list, objp){
        struct symbol_node *symbol = (struct symbol_node *)(*objp);
        free(symbol);
    }
    dyn_list_del(&symbol_list.func_list);
    dyn_list_for_each(&symbol_list.func_value, objp){
        struct symbol_node *symbol = (struct symbol_node *)(*objp);
        free(symbol);
    }
    dyn_list_del(&symbol_list.func_value);
    dyn_list_for_each(&symbol_list.func_value_name, objp){
        struct symbol_name *symbol = (struct symbol_name *)(*objp);
        free((void *)symbol->name);
        free(symbol);
    }
    dyn_list_del(&symbol_list.func_value_name);
}

static uint32_t get_temp_label_num(void){
    temp_index++;
    return temp_index;
}

const char *get_temp_name(void){
    char *str = (char *)koopa_num2str(get_temp_label_num());
    const char *name = koopa_copy_name(temp_symbol, str);
    free(str);
    return name;
}

const char *get_named_name(const char *prefix, uint32_t index){
    int n = snprintf(NULL, 0, "@%s_%d", prefix, index);
    if(n < 0){
        printf("[%s]: first snprintf error\n", __func__);
        abort();
    }
    char *str = malloc((size_t)n +1);
    if(str == NULL){
        printf("[%s]: malloc error\n", __func__);
        abort();
    }
    int new_n = snprintf(str, (size_t)n +1, "@%s_%d", prefix, index);
    if(new_n != n){
        printf("[%s]: second snprintf error\n", __func__);
        abort();
    }
    return str;
}

const char *get_bb_name(const char *prefix, uint32_t index){
    int n = snprintf(NULL, 0, "%%%s_%d", prefix, index);
    if(n < 0){
        printf("[get_bb_name]: first snprintf error\n");
        abort();
    }
    char *str = malloc((size_t)n +1);
    if(str == NULL){
        printf("[get_bb_name]: malloc error\n");
        abort();
    }
    int new_n = snprintf(str, (size_t)n +1, "%%%s_%d", prefix, index);
    if(new_n != n){
        printf("[get_bb_name]: second snprintf error\n");
        abort();
    }
    return str;
}

void dump_indent(FILE *outfile, int indent){
    for(; indent > 0; indent--)
        fprintf(outfile, "    ");
}

const char *koopa_num2str(uint32_t num){
    int n = snprintf(NULL, 0, "%u", num);
    if(n < 0){
        printf("[koopa_num2str]: first snprintf error\n");
        abort();
    }
    char *str = malloc((size_t)n +1);
    if(str == NULL){
        printf("[koopa_num2str]: malloc error\n");
        abort();
    }
    int new_n = snprintf(str, (size_t)n +1, "%u", num);
    if(new_n != n){
        printf("[koopa_num2str]: second snprintf error\n");
        abort();
    }
    return str;
}

const char *koopa_copy_name(int is_temp, const char *name){
    int n = -1;
    if(is_temp)
        n = snprintf(NULL, 0, "%%%s", name);
    else
        n = snprintf(NULL, 0, "@%s", name);
    if(n < 0){
        printf("[koopa_copy_name]: first snprintf error\n");
        abort();
    }
    char *name_str = malloc((size_t)n +1);
    if(name_str == NULL){
        printf("[koopa_copy_name]: malloc error\n");
        abort();
    }
    int new_n = -1;
    if(is_temp)
        new_n = snprintf(name_str, (size_t)n +1, "%%%s", name);
    else
        new_n = snprintf(name_str, (size_t)n +1, "@%s", name);
    if(new_n != n){
        printf("[koopa_copy_name]: second snprintf error\n");
        abort();
    }
    return name_str;
}

const char *koopa_read_from_file(FILE *fp){
    if (fp == NULL) {
        printf("No file is given.");
        assert(0);
    }

    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);

    fseek(fp, 0, SEEK_SET);
    char *str = malloc((size_t)size + 1);
    size_t ret = fread(str, (size_t)size, 1, fp);
    assert(ret == 1);
    str[size] = '\0';

    return str;
}
