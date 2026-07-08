#ifndef __UTIL_H__
#define __UTIL_H__

#include <stdio.h>

// 返回一个spintf(retstr, "%d", num)处理之后的retstr; 输出可以free掉
const char *koopa_num2str(int num);

#define temp_symbol 1
#define name_symbol 0
// 返回一个spintf(retstr, "@%s" or "%%%s", name)处理之后的retstr; 输出可以free掉
const char *koopa_copy_name(int is_temp, const char *name);


// 返回一个被读取文件读取到内存的指针; 输出可以free掉
const char *koopa_read_from_file(FILE *file);

#endif //UTIL
