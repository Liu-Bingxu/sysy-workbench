#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "util.h"
#include "ast_type.h"
#include "koopa_self.h"
#include "riscv_asm.h"

// 声明 lexer 的输入, 以及 parser 函数
// 为什么不引用 sysy.tab.h 呢? 因为首先里面没有 yyin 的定义
// 其次, 因为这个文件不是我们自己写的, 而是被 Bison 生成出来的
// 你的代码编辑器/IDE 很可能找不到这个文件, 然后会给你报错 (虽然编译不会出错)
// 看起来会很烦人, 于是干脆采用这种看起来 dirty 但实际很有效的手段
extern FILE *yyin;
extern int yyparse(struct BaseAST **ast);

enum compile_mode{
    koopa, // SysY 到 Koopa IR 阶段的功能测试, 此时你的编译器必须向输出文件中输出输入的 SysY 程序编译后的 Koopa IR.
    riscv, // SysY 到 RISC-V 阶段的功能测试, 此时你的编译器必须向输出文件中输出输入的 SysY 程序编译后的 RISC-V 汇编.
    perf   // 性能测试, 此时你的编译器必须向输出文件中输出输入的 SysY 程序编译后的 RISC-V 汇编.
};

int main(int argc, const char *argv[]) {
    // 解析命令行参数. 测试脚本/评测平台要求你的编译器能接收如下参数:
    // compiler 模式 输入文件 -o 输出文件
    assert(argc == 5);
    const char *mode   = argv[1];
    const char *input  = argv[2];
    const char *output = argv[4];

    enum compile_mode compile_mode = 0;
    if(strcmp(mode, "-koopa") == 0)
        compile_mode = koopa;
    else if(strcmp(mode, "-riscv") == 0)
        compile_mode = riscv;
    else if(strcmp(mode, "-perf") == 0)
        compile_mode = perf;
    else{
        printf("compile_mode error: Unkown mode %s\n", mode);
        return -1;
    }

    if(strcmp(argv[3], "-o") != 0){
        printf("compile cmdline error, the three token isn't '-o'\n");
        return -1;
    }

    // 打开输入文件, 并且指定 lexer 在解析的时候读取这个文件
    yyin = fopen(input, "r");
    assert(yyin);

    // 打开输出文件
    FILE *outfile = fopen(output, "w");
    assert(outfile);

    // 调用 parser 函数, parser 函数会进一步调用 lexer 解析输入文件的
    struct BaseAST *ast;
    int ret = yyparse(&ast);
    assert(!ret);

    struct Koopa_Program *Program = NULL;

    switch (compile_mode) {
        case koopa:
            // ast->dump_koopa_text(ast, 0, outfile);
            ret = Koopa_self_Program_parser((struct CompUnitAST *)ast, &Program);
            if(ret != 0){
                printf("error in Koopa_self_Program_parser %d\n", ret);
                assert(0);
            }
            Koopa_self_Program_dump(Program, outfile);
            Koopa_self_Program_destory(Program);
            break;
        case riscv:
            ;
            FILE *tempfile = tmpfile();
            ast->dump_koopa_text(ast, 0, tempfile);
            // ret = Koopa_self_Program_parser((struct CompUnitAST *)ast, &Program);
            // if(ret != 0){
            //     printf("error in Koopa_self_Program_parser %d\n", ret);
            //     assert(0);
            // }
            // Koopa_self_Program_dump(Program, tempfile);
            // Koopa_self_Program_destory(Program);
            const char *str = koopa_read_from_file(tempfile);
            fclose(tempfile);
            koopa_program_t Koopa_Program;
            koopa_error_code_t code = koopa_parse_from_string(str, &Koopa_Program);
            assert(code == KOOPA_EC_SUCCESS);  // 确保解析时没有出错
            free((void *)str);
            // 创建一个 raw program builder, 用来构建 raw program
            koopa_raw_program_builder_t builder = koopa_new_raw_program_builder();
            koopa_raw_program_t raw_program = koopa_build_raw_program(builder, Koopa_Program);
            koopa_delete_program(Koopa_Program);
            ret = riscv_asm_dump_file(&raw_program, outfile);
            if(ret != 0){
                printf("riscv_asm_dump_file error\n");
                abort();
            }
            koopa_delete_raw_program_builder(builder);
            break;
        case perf:
        default:
            fprintf(stderr, "Now don't support perf mode\n");
            return -1;
    }
    ast->free(ast);
    fclose(yyin);
    fclose(outfile);
    return 0;
}
