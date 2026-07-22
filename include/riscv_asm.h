#ifndef __RISCV_ASM_H__
#define __RISCV_ASM_H__

#include <stdio.h>
#include "koopa.h"

struct riscv_asm_stack_map{
    koopa_raw_value_t   value;
    const char          *name;
    uint32_t            offset;
};

void riscv_asm_dump_file(const char *src_file_name, const koopa_raw_program_t *Program, FILE *out_file);

#endif //RISCV_ASM
