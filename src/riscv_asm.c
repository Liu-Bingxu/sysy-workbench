#include <stdlib.h>
#include <assert.h>
#include "riscv_asm.h"

static int riscv_asm_dump_global_value(const koopa_raw_slice_t *values, FILE *out_file){
    // TODO 现在没有全局变量
    (void)out_file;
    assert(values->kind == KOOPA_RSIK_VALUE);
    for (uint32_t i = 0; i < values->len; i++) {
        // koopa_raw_value_t value = values->buffer[i];
    }
    return 0;
}

static int riscv_asm_dump_insts(const koopa_raw_slice_t *insts, FILE *out_file){
    assert(insts->kind == KOOPA_RSIK_VALUE);
    for (uint32_t i = 0; i < insts->len; i++) {
        koopa_raw_value_t inst = insts->buffer[i];
        assert(inst->ty->tag == KOOPA_RTT_UNIT);
        switch (inst->kind.tag) {
            case KOOPA_RVT_RETURN:
                ;
                koopa_raw_value_t ret_value = inst->kind.data.ret.value;
                assert(ret_value->ty->tag == KOOPA_RTT_INT32);
                fprintf(out_file,"    li a0, %d\n",ret_value->kind.data.integer.value);
                fprintf(out_file,"    ret\n");
                break;
            case KOOPA_RVT_INTEGER:
            case KOOPA_RVT_ZERO_INIT:
            case KOOPA_RVT_UNDEF:
            case KOOPA_RVT_AGGREGATE:
            case KOOPA_RVT_FUNC_ARG_REF:
            case KOOPA_RVT_BLOCK_ARG_REF:
            case KOOPA_RVT_ALLOC:
            case KOOPA_RVT_GLOBAL_ALLOC:
            case KOOPA_RVT_LOAD:
            case KOOPA_RVT_STORE:
            case KOOPA_RVT_GET_PTR:
            case KOOPA_RVT_GET_ELEM_PTR:
            case KOOPA_RVT_BINARY:
            case KOOPA_RVT_BRANCH:
            case KOOPA_RVT_JUMP:
            case KOOPA_RVT_CALL:
            default:
                assert(0);
        }
    }
    return 0;
}

static int riscv_asm_dump_bbs(const koopa_raw_slice_t *bbs, FILE *out_file){
    assert(bbs->kind == KOOPA_RSIK_BASIC_BLOCK);
    for (uint32_t i = 0; i < bbs->len; i++) {
        koopa_raw_basic_block_t bb = bbs->buffer[i];
        riscv_asm_dump_insts(&bb->insts, out_file);
    }
    return 0;
}

static int riscv_asm_dump_funcs(const koopa_raw_slice_t *funcs, FILE *out_file){
    assert(funcs->kind == KOOPA_RSIK_FUNCTION);
    for (uint32_t i = 0; i < funcs->len; i++) {
        koopa_raw_function_t func = funcs->buffer[i];
        assert(func->ty->tag == KOOPA_RTT_FUNCTION);
        fprintf(out_file,"    .text\n"
                                        "    .global %s\n"
                                        "%s:\n", (func->name + 1), (func->name + 1));
        riscv_asm_dump_bbs(&func->bbs, out_file);
    }
    return 0;
}

int riscv_asm_dump_file(const koopa_raw_program_t *Program, FILE *out_file){
    if(Program == NULL){
        printf("[riscv_asm_dump_file]: Program is NULL\n");
        abort();
    }
    if(out_file == NULL){
        printf("[riscv_asm_dump_file]: out_file is NULL\n");
        abort();
    }
    int ret = riscv_asm_dump_global_value(&Program->values, out_file);
    if(ret != 0){
        printf("[riscv_asm_dump_file]: dump global value error\n");
        abort();
    }
    ret = riscv_asm_dump_funcs(&Program->funcs, out_file);
    if(ret != 0){
        printf("[riscv_asm_dump_file]: dump funcs error\n");
        abort();
    }
    return 0;
}
