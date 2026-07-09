#include <stdlib.h>
#include <assert.h>
#include "riscv_asm.h"

static int name_table[15] = {0};
static const char *zero = "x0";

static void riscv_asm_free_temp_reg_name(const char *temp_name){
    if(temp_name == zero)
        return;
    assert(temp_name);
    int i = (temp_name[1] - '0');
    if(temp_name[0] == 't'){
        assert(i >= 0);
        assert(i <= 6);
        name_table[i] = 0;
    }else if(temp_name[0] == 'a'){
        assert(i >= 0);
        assert(i <= 7);
        name_table[i + 7] = 0;
    }else{
        assert(0);
    }
}

static const char *riscv_asm_get_temp_reg_name(void){
    const char *temp_name[] = {"t0", "t1", "t2", "t3", "t4", "t5", "t6",
                                "a0", "a1", "a2", "a3", "a4", "a5", "a6", "a7"};
    for(uint16_t i = 0; i < 15; i++){
        if(name_table[i] == 0){
            name_table[i] = 1;
            return temp_name[i];
        }
    }
    assert(0);
    return NULL;
}

static void riscv_asm_dump_global_value(const koopa_raw_slice_t *values, FILE *out_file){
    // TODO 现在没有全局变量
    (void)out_file;
    assert(values->kind == KOOPA_RSIK_VALUE);
    assert(values->len == 0);
    for (uint32_t i = 0; i < values->len; i++) {
        // koopa_raw_value_t value = values->buffer[i];
    }
}

static void riscv_asm_dump_binary_value(koopa_raw_value_t value, FILE *out_file){
    assert(value->kind.tag == KOOPA_RVT_BINARY);
    switch (value->kind.data.binary.op) {
        case KOOPA_RBO_NOT_EQ:
            fprintf(out_file,"    sub %s, %s, %s\n", value->name, value->kind.data.binary.lhs->name, value->kind.data.binary.rhs->name);
            fprintf(out_file,"    snez %s, %s\n", value->name, value->name);
            return;
            return;
        case KOOPA_RBO_EQ:
            fprintf(out_file,"    sub %s, %s, %s\n", value->name, value->kind.data.binary.lhs->name, value->kind.data.binary.rhs->name);
            fprintf(out_file,"    seqz %s, %s\n", value->name, value->name);
            return;
        case KOOPA_RBO_GT:
            fprintf(out_file,"    sgt %s, %s, %s\n", value->name, value->kind.data.binary.lhs->name, value->kind.data.binary.rhs->name);
            return;
        case KOOPA_RBO_LT:
            fprintf(out_file,"    slt %s, %s, %s\n", value->name, value->kind.data.binary.lhs->name, value->kind.data.binary.rhs->name);
            return;
        case KOOPA_RBO_GE:
            fprintf(out_file,"    slt %s, %s, %s\n", value->name, value->kind.data.binary.lhs->name, value->kind.data.binary.rhs->name);
            fprintf(out_file,"    seqz %s, %s\n", value->name, value->name);
            return;
        case KOOPA_RBO_LE:
            fprintf(out_file,"    sgt %s, %s, %s\n",value->name, value->kind.data.binary.lhs->name, value->kind.data.binary.rhs->name);
            fprintf(out_file,"    seqz %s, %s\n", value->name, value->name);
            return;
        case KOOPA_RBO_ADD:
            fprintf(out_file,"    add %s, %s, %s\n",value->name, value->kind.data.binary.lhs->name, value->kind.data.binary.rhs->name);
            return;
        case KOOPA_RBO_SUB:
            fprintf(out_file,"    sub %s, %s, %s\n",value->name, value->kind.data.binary.lhs->name, value->kind.data.binary.rhs->name);
            return;
        case KOOPA_RBO_MUL:
            fprintf(out_file,"    mul %s, %s, %s\n",value->name, value->kind.data.binary.lhs->name, value->kind.data.binary.rhs->name);
            return;
        case KOOPA_RBO_DIV:
            fprintf(out_file,"    div %s, %s, %s\n",value->name, value->kind.data.binary.lhs->name, value->kind.data.binary.rhs->name);
            return;
        case KOOPA_RBO_MOD:
            fprintf(out_file,"    rem %s, %s, %s\n",value->name, value->kind.data.binary.lhs->name, value->kind.data.binary.rhs->name);
            return;
        case KOOPA_RBO_AND:
            fprintf(out_file,"    and %s, %s, %s\n",value->name, value->kind.data.binary.lhs->name, value->kind.data.binary.rhs->name);
            return;
        case KOOPA_RBO_OR:
            fprintf(out_file,"    or %s, %s, %s\n",value->name, value->kind.data.binary.lhs->name, value->kind.data.binary.rhs->name);
            return;
        case KOOPA_RBO_XOR:
            fprintf(out_file,"    xor %s, %s, %s\n",value->name, value->kind.data.binary.lhs->name, value->kind.data.binary.rhs->name);
            return;
        case KOOPA_RBO_SHL:
            fprintf(out_file,"    sll %s, %s, %s\n",value->name, value->kind.data.binary.lhs->name, value->kind.data.binary.rhs->name);
            return;
        case KOOPA_RBO_SHR:
            fprintf(out_file,"    srl %s, %s, %s\n",value->name, value->kind.data.binary.lhs->name, value->kind.data.binary.rhs->name);
            return;
        case KOOPA_RBO_SAR:
            fprintf(out_file,"    sra %s, %s, %s\n",value->name, value->kind.data.binary.lhs->name, value->kind.data.binary.rhs->name);
            return;
        default:
            printf("Unsupport type error\n");
            abort();
    }
}

static void riscv_asm_dump_value(koopa_raw_value_t value, FILE *out_file){
    switch (value->kind.tag) {
        case KOOPA_RVT_RETURN:;
            koopa_raw_value_t ret_value = value->kind.data.ret.value;
            assert(ret_value->ty->tag == KOOPA_RTT_INT32);
            if(ret_value->kind.tag == KOOPA_RVT_INTEGER)
                fprintf(out_file,"    li a0, %d\n",ret_value->kind.data.integer.value);
            else if(ret_value->kind.tag == KOOPA_RVT_BINARY){
                fprintf(out_file,"    mv a0, %s\n",ret_value->name);
                riscv_asm_free_temp_reg_name(ret_value->name);
                ((koopa_raw_value_data_t *)ret_value)->name = NULL;
            }
            fprintf(out_file,"    ret\n");
            return;
        case KOOPA_RVT_INTEGER:
            ((koopa_raw_value_data_t *)value)->name = riscv_asm_get_temp_reg_name();
            fprintf(out_file,"    li %s, %d\n", value->name, value->kind.data.integer.value);
            return;
        case KOOPA_RVT_BINARY:;
            koopa_raw_value_t lvalue = value->kind.data.binary.lhs;
            if((lvalue->kind.tag == KOOPA_RVT_INTEGER) && (lvalue->kind.data.integer.value == 0))
                ((koopa_raw_value_data_t *)lvalue)->name = zero;
            else if(lvalue->kind.tag == KOOPA_RVT_INTEGER)
                riscv_asm_dump_value(lvalue, out_file);
            koopa_raw_value_t rvalue = value->kind.data.binary.rhs;
            if((rvalue->kind.tag == KOOPA_RVT_INTEGER) && (rvalue->kind.data.integer.value == 0))
                ((koopa_raw_value_data_t *)rvalue)->name = zero;
            else if(rvalue->kind.tag == KOOPA_RVT_INTEGER)
                riscv_asm_dump_value(rvalue, out_file);
            if(lvalue->name != zero)
                ((koopa_raw_value_data_t *)value)->name = lvalue->name;
            else
                ((koopa_raw_value_data_t *)value)->name = riscv_asm_get_temp_reg_name();
            riscv_asm_dump_binary_value(value, out_file);
            ((koopa_raw_value_data_t *)lvalue)->name = NULL;
            riscv_asm_free_temp_reg_name(rvalue->name);
            ((koopa_raw_value_data_t *)rvalue)->name = NULL;
            return;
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
        case KOOPA_RVT_BRANCH:
        case KOOPA_RVT_JUMP:
        case KOOPA_RVT_CALL:
        default:
            assert(0);
    }
}

static void riscv_asm_dump_insts(const koopa_raw_slice_t *insts, FILE *out_file){
    assert(insts->kind == KOOPA_RSIK_VALUE);
    for (uint32_t i = 0; i < insts->len; i++) {
        koopa_raw_value_t inst = insts->buffer[i];
        riscv_asm_dump_value(inst, out_file);
    }
}

static void riscv_asm_dump_bbs(const koopa_raw_slice_t *bbs, FILE *out_file){
    assert(bbs->kind == KOOPA_RSIK_BASIC_BLOCK);
    for (uint32_t i = 0; i < bbs->len; i++) {
        koopa_raw_basic_block_t bb = bbs->buffer[i];
        riscv_asm_dump_insts(&bb->insts, out_file);
    }
}

static void riscv_asm_dump_funcs(const koopa_raw_slice_t *funcs, FILE *out_file){
    assert(funcs->kind == KOOPA_RSIK_FUNCTION);
    for (uint32_t i = 0; i < funcs->len; i++) {
        koopa_raw_function_t func = funcs->buffer[i];
        assert(func->ty->tag == KOOPA_RTT_FUNCTION);
        fprintf(out_file,"    .text\n"
                                        "    .global %s\n"
                                        "%s:\n", (func->name + 1), (func->name + 1));
        riscv_asm_dump_bbs(&func->bbs, out_file);
    }
}

void riscv_asm_dump_file(const koopa_raw_program_t *Program, FILE *out_file){
    if(Program == NULL){
        printf("[riscv_asm_dump_file]: Program is NULL\n");
        abort();
    }
    if(out_file == NULL){
        printf("[riscv_asm_dump_file]: out_file is NULL\n");
        abort();
    }
    riscv_asm_dump_global_value(&Program->values, out_file);
    riscv_asm_dump_funcs(&Program->funcs, out_file);
}
