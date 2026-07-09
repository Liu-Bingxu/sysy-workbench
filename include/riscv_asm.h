#ifndef __RISCV_ASM_H__
#define __RISCV_ASM_H__

#include <stdio.h>
#include "koopa.h"

void riscv_asm_dump_file(const koopa_raw_program_t *Program, FILE *out_file);

#endif //RISCV_ASM
