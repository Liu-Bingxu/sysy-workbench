#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "util.h"

static struct symbol_list symbol_list;

int symbol_list_append_global_value(void *data, const char *name){
    (void)data;
    (void)name;
    abort();
}

int symbol_list_append_func(void *data, const char *name){
    void **objp = NULL;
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
    dyn_list_for_each(&symbol_list.global_value, objp){
        struct symbol_node *node = (struct symbol_node *)(*objp);
        if(strcmp(node->name, symbol->name) == 0){
            printf("Declaration shadows a variable in the global scope;name:%s clang(-Wshadow)\n", symbol->name);
        }
    }
    dyn_list_for_each(&symbol_list.func_value, objp){
        struct symbol_node *node = (struct symbol_node *)(*objp);
        if(strcmp(node->name, symbol->name) == 0){
            printf("Redefinition of '%s' clang(redefinition)\n", symbol->name);
            abort();
        }
    }
    dyn_list_push_double(&symbol_list.func_value, symbol);
    return 0;
}

void *symbol_list_find_Variable(const char *name){
    void **objp = NULL;
    dyn_list_for_each(&symbol_list.global_value, objp){
        struct symbol_node *symbol = (struct symbol_node *)(*objp);
        if(strcmp(symbol->name, name) == 0)
            return symbol->data;
    }
    dyn_list_for_each(&symbol_list.func_value, objp){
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
}

void symbol_list_del(void){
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
}

void dump_indent(FILE *outfile, int indent){
    for(; indent > 0; indent--)
        fprintf(outfile, "    ");
}

const char *koopa_num2str(int num){
    int n = snprintf(NULL, 0, "%d", num);
    if(n < 0){
        printf("[koopa_num2str]: first snprintf error\n");
        abort();
    }
    char *str = malloc((size_t)n +1);
    if(str == NULL){
        printf("[koopa_num2str]: malloc error\n");
        abort();
    }
    int new_n = snprintf(str, (size_t)n +1, "%d", num);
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
