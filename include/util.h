#ifndef __UTIL_H__
#define __UTIL_H__

#include <stdio.h>
#include "dynamic_list.h"

struct symbol_node{
    void        *data;
    const char  *name;
};

struct sub_block_symbol{
    struct sub_block_symbol *prev;
    struct sub_block_symbol *next;
    dynamic_list_t          sub_block_symbol;
};

struct symbol_name{
    const char *name;
    int         repeat;
};

struct symbol_list{
    dynamic_list_t global_value;
    dynamic_list_t func_list;
    dynamic_list_t func_value;
    dynamic_list_t func_value_name;
    struct sub_block_symbol *sub_block_symbol;
    struct sub_block_symbol *sub_block_symbol_final;
};

int symbol_list_append_global_value(void *data, const char *name);

int symbol_list_append_func(void *data, const char *name);

int symbol_list_append_value(void *data, const char *name);

int symbol_list_append_sub_block(void);
int symbol_list_del_sub_block(void);

void *symbol_list_find_func(const char *name);
void *symbol_list_find_Variable(const char *name);

void symbol_list_init(void);

void symbol_list_del(void);

const char *get_temp_name(void);

uint32_t get_if_index(void);

uint32_t get_while_index(void);

uint32_t get_and_index(void);

uint32_t get_or_index(void);

void     temp_index_clear(void);

void dump_indent(FILE *outfile, int indent);

// 返回一个spintf(retstr, "%d", num)处理之后的retstr; 输出可以free掉
const char *koopa_num2str(uint32_t num);

const char *get_named_name(const char *prefix, uint32_t index);

const char *get_bb_name(const char *prefix, uint32_t index);

#define temp_symbol 1
#define name_symbol 0
// 返回一个spintf(retstr, "@%s" or "%%%s", name)处理之后的retstr; 输出可以free掉
const char *koopa_copy_name(int is_temp, const char *name);


// 返回一个被读取文件读取到内存的指针; 输出可以free掉
const char *koopa_read_from_file(FILE *file);

#endif //UTIL
