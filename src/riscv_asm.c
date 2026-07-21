#include <stdlib.h>
#include <assert.h>
#include "riscv_asm.h"
#include "dynamic_list.h"
#include "koopa_raw.h"

// static int name_table[13] = {0};
// static const char *zero = "x0";

// static void riscv_asm_free_temp_reg_name(const char *temp_name){
//     if(temp_name == zero)
//         return;
//     assert(temp_name);
//     int i = (temp_name[1] - '0');
//     if(temp_name[0] == 't'){
//         assert(i >= 0);
//         assert(i <= 4);
//         name_table[i] = 0;
//     }else if(temp_name[0] == 'a'){
//         assert(i >= 0);
//         assert(i <= 7);
//         name_table[i + 5] = 0;
//     }else{
//         assert(0);
//     }
// }

// static const char *riscv_asm_get_temp_reg_name(void){
//     const char *temp_name[] = {"t0", "t1", "t2", "t3", "t4",
//                                 "a0", "a1", "a2", "a3", "a4", "a5", "a6", "a7"};
//     for(uint16_t i = 0; i < 13; i++){
//         if(name_table[i] == 0){
//             name_table[i] = 1;
//             return temp_name[i];
//         }
//     }
//     return NULL;
// }

static void riscv_asm_dump_global_value(const koopa_raw_slice_t *values, FILE *out_file){
    assert(values->kind == KOOPA_RSIK_VALUE);
    for (uint32_t i = 0; i < values->len; i++) {
        koopa_raw_value_t value = values->buffer[i];
        fprintf(out_file, "    .data\n"
                                        "    .globl %s\n"
                                        "%s:\n", (value->name + 1), (value->name + 1));
        assert(value->ty->tag == KOOPA_RTT_POINTER);
        assert(value->ty->data.pointer.base->tag == KOOPA_RTT_INT32);
        if(value->kind.data.global_alloc.init->kind.tag == KOOPA_RVT_ZERO_INIT)
            fprintf(out_file,"    .zero 4\n");
        else if(value->kind.data.global_alloc.init->kind.tag == KOOPA_RVT_INTEGER)
            fprintf(out_file,"    .word %d\n", value->kind.data.global_alloc.init->kind.data.integer.value);
        else{
            printf("ERROR: global value init type error\n");
            abort();
        }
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

static uint32_t get_stack_map(koopa_raw_value_t value, dynamic_list_t *list){
    void **objp = NULL;
    dyn_list_for_each(list, objp){
        struct riscv_asm_stack_map *map = (struct riscv_asm_stack_map *)(*objp);
        if(map->value == value){
            return map->offset;
        }
    }
    printf("[get_stack_map]: couldn't find stack map: kind = %s\n", value_kind2str(value->kind));
    abort();
}

static void riscv_asm_dump_value(const char *func_name, koopa_raw_value_t value, FILE *out_file, uint32_t size, dynamic_list_t *list, uint32_t have_call, uint32_t have_fp){
    switch (value->kind.tag) {
        case KOOPA_RVT_RETURN:;
            koopa_raw_value_t ret_value = value->kind.data.ret.value;
            if(ret_value){
                assert(ret_value->ty->tag == KOOPA_RTT_INT32);
                if((ret_value->kind.tag == KOOPA_RVT_INTEGER) || (ret_value->kind.tag == KOOPA_RVT_GLOBAL_ALLOC))
                    fprintf(out_file,"    li a0, %d\n", ret_value->kind.data.integer.value);
                else if(ret_value->kind.tag == KOOPA_RVT_GLOBAL_ALLOC){
                    fprintf(out_file,"    la t0, %s\n", (ret_value->name + 1));
                    fprintf(out_file,"    lw a0, 0(t0)\n");
                }
                else if((ret_value->kind.tag == KOOPA_RVT_BINARY) || (ret_value->kind.tag == KOOPA_RVT_LOAD) || (ret_value->kind.tag == KOOPA_RVT_CALL)){
                    fprintf(out_file,"    lw a0, %d(sp)\n", get_stack_map(ret_value, list));
                }else{
                    printf("[riscv_asm_dump_value]: ret value unkown type error\n");
                    abort();
                }
            }
            if(have_fp)
                fprintf(out_file, "    lw s0, %d(sp)\n", (size - 8));
            if(have_call)
                fprintf(out_file, "    lw ra, %d(sp)\n", (size - 4));
            if(size != 0)
                fprintf(out_file,"    addi sp, sp, %d\n", size);
            fprintf(out_file,"    ret\n");
            return;
        case KOOPA_RVT_INTEGER:;
            fprintf(out_file,"    li t0, %d\n", value->kind.data.integer.value);
            return;
        case KOOPA_RVT_BINARY:;
            koopa_raw_value_t rvalue = value->kind.data.binary.rhs;
            if((rvalue->kind.tag == KOOPA_RVT_INTEGER) || (rvalue->kind.tag == KOOPA_RVT_GLOBAL_ALLOC)){
                riscv_asm_dump_value(func_name, rvalue, out_file, size, list,  have_call, have_fp);
                fprintf(out_file,"    mv t1, t0\n");
            }
            else
                fprintf(out_file,"    lw t1, %d(sp)\n", get_stack_map(rvalue, list));
            ((koopa_raw_value_data_t *)rvalue)->name = "t1";
            koopa_raw_value_t lvalue = value->kind.data.binary.lhs;
            if((lvalue->kind.tag == KOOPA_RVT_INTEGER) || (lvalue->kind.tag == KOOPA_RVT_GLOBAL_ALLOC))
                riscv_asm_dump_value(func_name, lvalue, out_file, size, list,  have_call, have_fp);
            else
                fprintf(out_file,"    lw t0, %d(sp)\n", get_stack_map(lvalue, list));
            ((koopa_raw_value_data_t *)lvalue)->name = "t0";
            ((koopa_raw_value_data_t *) value)->name = "t0";
            riscv_asm_dump_binary_value(value, out_file);
            fprintf(out_file,"    sw t0, %d(sp)\n", get_stack_map(value, list));
            ((koopa_raw_value_data_t *)value)->name = NULL;
            ((koopa_raw_value_data_t *)lvalue)->name = NULL;
            ((koopa_raw_value_data_t *)rvalue)->name = NULL;
            return;
        case KOOPA_RVT_LOAD:
            if(value->kind.data.load.src->kind.tag == KOOPA_RVT_GLOBAL_ALLOC)
                riscv_asm_dump_value(func_name, value->kind.data.load.src, out_file, size, list,  have_call, have_fp);
            else
                fprintf(out_file,"    lw t0, %d(sp)\n", get_stack_map(value->kind.data.load.src, list));
            fprintf(out_file,"    sw t0, %d(sp)\n", get_stack_map(value, list));
            return;
        case KOOPA_RVT_STORE:
            if((value->kind.data.store.value->kind.tag == KOOPA_RVT_INTEGER) || (value->kind.data.store.value->kind.tag == KOOPA_RVT_GLOBAL_ALLOC) || (value->kind.data.store.value->kind.tag == KOOPA_RVT_FUNC_ARG_REF))
                riscv_asm_dump_value(func_name, value->kind.data.store.value, out_file, size, list,  have_call, have_fp);
            else
                fprintf(out_file,"    lw t0, %d(sp)\n", get_stack_map(value->kind.data.store.value, list));
            if(value->kind.data.store.dest->kind.tag == KOOPA_RVT_GLOBAL_ALLOC){
                fprintf(out_file,"    la t1, %s\n", (value->kind.data.store.dest->name + 1));
                fprintf(out_file,"    sw t0, (t1)\n");
            }
            else
                fprintf(out_file,"    sw t0, %d(sp)\n", get_stack_map(value->kind.data.store.dest, list));
            return;
        case KOOPA_RVT_ALLOC:
            return;
        case KOOPA_RVT_BRANCH:
            if(value->kind.data.branch.cond->kind.tag == KOOPA_RVT_GLOBAL_ALLOC)
                riscv_asm_dump_value(func_name, value->kind.data.branch.cond, out_file, size, list,  have_call, have_fp);
            else
                fprintf(out_file,"    lw t0, %d(sp)\n", get_stack_map(value->kind.data.branch.cond, list));
            fprintf(out_file,"    bnez t0, .L%s_%s\n", func_name, (value->kind.data.branch.true_bb->name + 1));
            fprintf(out_file,"    j .L%s_%s\n", func_name, (value->kind.data.branch.false_bb->name + 1));
            return;
        case KOOPA_RVT_JUMP:
            fprintf(out_file,"    j .L%s_%s\n", func_name, (value->kind.data.jump.target->name + 1));
            return;
        case KOOPA_RVT_FUNC_ARG_REF:
            if(value->kind.data.func_arg_ref.index > 7)
                fprintf(out_file,"    lw t0, %zu(s0)\n", ((value->kind.data.func_arg_ref.index - 8) * 4));
            else
                fprintf(out_file,"    mv t0, a%zu\n", value->kind.data.func_arg_ref.index);
            return;
        case KOOPA_RVT_CALL:
            for(uint32_t i = 0; i < value->kind.data.call.args.len; i++){
                if((((koopa_raw_value_t)value->kind.data.call.args.buffer[i])->kind.tag == KOOPA_RVT_INTEGER) || (((koopa_raw_value_t)value->kind.data.call.args.buffer[i])->kind.tag == KOOPA_RVT_GLOBAL_ALLOC))
                    riscv_asm_dump_value(func_name, value->kind.data.call.args.buffer[i], out_file, size, list,  have_call, have_fp);
                else
                    fprintf(out_file,"    lw t0, %d(sp)\n", get_stack_map(value->kind.data.call.args.buffer[i], list));
                if(i > 7)
                    fprintf(out_file,"    sw t0, %d(sp)\n", ((i - 8) * 4));
                else
                    fprintf(out_file,"    mv a%u, t0\n", i);
            }
            fprintf(out_file,"    call %s\n", (value->kind.data.call.callee->name + 1));
            if(value->kind.data.call.callee->ty->data.function.ret->tag != KOOPA_RTT_UNIT)
                fprintf(out_file,"    sw a0, %d(sp)\n", get_stack_map(value, list));
            return;
        case KOOPA_RVT_GLOBAL_ALLOC:
            fprintf(out_file,"    la t0, %s\n", (value->name + 1));
            fprintf(out_file,"    lw t0, 0(t0)\n");
            return;
        case KOOPA_RVT_ZERO_INIT:
        case KOOPA_RVT_UNDEF:
        case KOOPA_RVT_AGGREGATE:
        case KOOPA_RVT_BLOCK_ARG_REF:
        case KOOPA_RVT_GET_PTR:
        case KOOPA_RVT_GET_ELEM_PTR:
        default:
            assert(0);
    }
}

static void riscv_asm_dump_insts(const char *func_name, const koopa_raw_slice_t *insts, FILE *out_file, uint32_t size, dynamic_list_t *list, uint32_t have_call, uint32_t have_fp){
    assert(insts->kind == KOOPA_RSIK_VALUE);
    for (uint32_t i = 0; i < insts->len; i++) {
        koopa_raw_value_t inst = insts->buffer[i];
        riscv_asm_dump_value(func_name, inst, out_file, size, list, have_call, have_fp);
    }
}

static void riscv_asm_dump_bbs(const char *func_name, const koopa_raw_slice_t *bbs, FILE *out_file, uint32_t size, dynamic_list_t *list, uint32_t have_call, uint32_t have_fp){
    assert(bbs->kind == KOOPA_RSIK_BASIC_BLOCK);
    for (uint32_t i = 0; i < bbs->len; i++) {
        koopa_raw_basic_block_t bb = bbs->buffer[i];
        fprintf(out_file, ".L%s_%s:\n", func_name, (bb->name + 1));
        riscv_asm_dump_insts(func_name, &bb->insts, out_file, size, list, have_call, have_fp);
    }
}

static uint32_t riscv_asm_stack_size_and_test_call(koopa_raw_function_t func, dynamic_list_t *list, uint32_t *test_call, uint32_t *max_call){
    uint32_t size = 0;
    for (uint32_t i = 0; i < func->bbs.len; i++) {
        koopa_raw_basic_block_t bb = func->bbs.buffer[i];
        for (uint32_t y = 0; y < bb->insts.len; y++) {
            koopa_raw_value_t inst = bb->insts.buffer[y];
            struct riscv_asm_stack_map *map = NULL;
            switch(inst->kind.tag){
                case KOOPA_RVT_RETURN:
                case KOOPA_RVT_INTEGER:
                case KOOPA_RVT_STORE:
                case KOOPA_RVT_BRANCH:
                case KOOPA_RVT_JUMP:
                    continue;
                case KOOPA_RVT_CALL:
                    *test_call = 1;
                    *max_call = (*max_call < inst->kind.data.call.args.len) ? inst->kind.data.call.args.len : *max_call;
                    if(inst->kind.data.call.callee->ty->data.function.ret->tag == KOOPA_RTT_UNIT)
                        continue;
                case KOOPA_RVT_LOAD:
                case KOOPA_RVT_ALLOC:
                case KOOPA_RVT_BINARY:
                    map = malloc(sizeof(struct riscv_asm_stack_map));
                    if(map == NULL){
                        printf("[riscv_asm_stack_size]: malloc error\n");
                        abort();
                    }
                    map->value = inst;
                    map->offset = size;
                    map->name = inst->name;
                    ((koopa_raw_value_data_t *)inst)->name = NULL;
                    dyn_list_push_linear(list, map, 1);
                    size += 4;
                    continue;
                case KOOPA_RVT_ZERO_INIT:
                case KOOPA_RVT_UNDEF:
                case KOOPA_RVT_AGGREGATE:
                case KOOPA_RVT_FUNC_ARG_REF:
                case KOOPA_RVT_BLOCK_ARG_REF:
                case KOOPA_RVT_GLOBAL_ALLOC:
                case KOOPA_RVT_GET_PTR:
                case KOOPA_RVT_GET_ELEM_PTR:
                default:
                    assert(0);
            }
        }
    }
    if(func->params.len > 8)
        size += 4;
    if(*test_call)
        size += 4;
    if(*max_call > 8){
        size += (4 * (*max_call - 8));
        void **objp = NULL;
        dyn_list_for_each(list, objp){
            struct riscv_asm_stack_map *map = (struct riscv_asm_stack_map *)(*objp);
            map->offset += (4 * (*max_call - 8));
        }
    }
    size = (size + 15) & (~((uint32_t)15));
    return size;
}

static void riscv_asm_dump_funcs(const koopa_raw_slice_t *funcs, FILE *out_file){
    assert(funcs->kind == KOOPA_RSIK_FUNCTION);
    for (uint32_t i = 0; i < funcs->len; i++) {
        koopa_raw_function_t func = funcs->buffer[i];
        // 跳过函数声明
        if(func->bbs.len == 0)
            continue;
        dynamic_list_t list;
        dyn_list_init(&list);
        uint32_t test_call = 0, max_call = 0;
        uint32_t size = riscv_asm_stack_size_and_test_call(func, &list, &test_call, &max_call);
        assert(size < 2048);
        assert(func->ty->tag == KOOPA_RTT_FUNCTION);
        fprintf(out_file,"    .text\n"
                                        "    .global %s\n"
                                        "%s:\n",
                                        (func->name + 1), (func->name + 1));
        if(size != 0)
            fprintf(out_file, "    addi sp, sp, -%d\n",  size);
        if(test_call)
            fprintf(out_file, "    sw ra, %d(sp)\n", (size - 4));
        if(func->params.len > 8){
            fprintf(out_file, "    sw s0, %d(sp)\n", (size - 8));
            fprintf(out_file, "    addi s0, sp, %d\n", size);
        }
        riscv_asm_dump_bbs((func->name + 1), &func->bbs, out_file, size, &list, test_call, (func->params.len > 8));
        void **objp = NULL;
        dyn_list_for_each(&list, objp){
            struct riscv_asm_stack_map *map = (struct riscv_asm_stack_map *)(*objp);
            ((koopa_raw_value_data_t *)map->value)->name = map->name;
            free(map);
        }
        dyn_list_del(&list);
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
