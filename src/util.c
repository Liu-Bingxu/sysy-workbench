#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
#include "util.h"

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
