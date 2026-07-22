#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "util.h"
#include "ast_type.h"
#include "koopa_self.h"
#include "koopa_raw.h"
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

enum output_mode{
    out_ast = 0,        // ast直接输出
    out_koopa_self = 1, // koopa_self库输出
    out_koopa = 2,      // koopa库输出
};

void output_koopa(struct BaseAST *ast, FILE *fp, enum output_mode mode){
    switch (mode) {
        case out_ast:
            ast->dump_koopa_text(ast, fp);
            return;
        case out_koopa_self:;
            struct Koopa_Program *Program = NULL;
            int ret = Koopa_self_Program_parser((struct CompUnitAST *)ast, &Program);
            if(ret != 0){
                printf("error in Koopa_self_Program_parser %d\n", ret);
                assert(0);
            }
            Koopa_self_Program_dump(Program, fp);
            Koopa_self_Program_destory(Program);
            return;
        case out_koopa:;
            koopa_raw_program_t raw_program = koopa_generate_ast_to_raw(ast);
            koopa_error_code_t code = koopa_raw_dump(&raw_program, fp);
            assert(code == KOOPA_EC_SUCCESS);
            koopa_raw_destory(&raw_program);
            return;
        default:
            printf("Unsupport output mode\n");
            abort();
    }
}

void output_riscv(const char *src_file_name, struct BaseAST *ast, FILE *fp, enum output_mode mode){
    FILE *tempfile = tmpfile();
    koopa_raw_program_t raw_program;
    struct Koopa_Program *Program = NULL;
    switch (mode) {
        case out_koopa:
            raw_program = koopa_generate_ast_to_raw(ast);
            riscv_asm_dump_file(src_file_name, &raw_program, fp);
            // koopa_raw_dump_debug(&raw_program, fp);
            koopa_raw_destory(&raw_program);
            return;
        case out_ast:
            ast->dump_koopa_text(ast, tempfile);
            break;
        case out_koopa_self:;
            int ret = Koopa_self_Program_parser((struct CompUnitAST *)ast, &Program);
            if(ret != 0){
                printf("error in Koopa_self_Program_parser %d\n", ret);
                assert(0);
            }
            Koopa_self_Program_dump(Program, tempfile);
            Koopa_self_Program_destory(Program);
            break;
        default:
            printf("Unsupport output mode\n");
            abort();
    }
    const char *str = koopa_read_from_file(tempfile);
    fclose(tempfile);
    koopa_program_t Koopa_Program;
    koopa_error_code_t code = koopa_parse_from_string(str, &Koopa_Program);
    assert(code == KOOPA_EC_SUCCESS);  // 确保解析时没有出错
    free((void *)str);
    // 创建一个 raw program builder, 用来构建 raw program
    koopa_raw_program_builder_t builder = koopa_new_raw_program_builder();
    raw_program = koopa_build_raw_program(builder, Koopa_Program);
    koopa_delete_program(Koopa_Program);
    riscv_asm_dump_file(src_file_name, &raw_program, fp);
    // koopa_raw_dump_debug(&raw_program, fp);
    koopa_delete_raw_program_builder(builder);
    return;
}

int main(int argc, const char *argv[]) {
    // 解析命令行参数. 测试脚本/评测平台要求你的编译器能接收如下参数:
    // compiler 模式 输入文件 -o 输出文件 输出模式（0：ast直接输出 | 1：koopa_self库输出 | 2：koopa库输出）
    assert(argc >= 5);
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

    enum output_mode output_mode = out_koopa_self;
    if(argc > 5){
        if(strcmp(argv[5], "-ast") == 0)
            output_mode = out_ast;
        else if(strcmp(argv[5], "-koopa") == 0)
            output_mode = out_koopa;
        else if(strcmp(argv[5], "-koopa_self") == 0)
            output_mode = out_koopa_self;
        else{
            printf("output_mode error: Unkown mode %s\n", argv[5]);
            return -1;
        }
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

    ret = reduce_ast(ast);
    assert(!ret);

    switch (compile_mode) {
        case koopa:
            output_koopa(ast, outfile, output_mode);
            break;
        case riscv:
            output_riscv(input, ast, outfile, output_mode);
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
