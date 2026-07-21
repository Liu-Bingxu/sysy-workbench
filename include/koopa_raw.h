#ifndef __KOOPA_RAW_H__
#define __KOOPA_RAW_H__

#include "ast_type.h"
#include "koopa.h"

const char *koopa_error_code_str(koopa_error_code_t code);

koopa_raw_program_t koopa_generate_ast_to_raw(const struct BaseAST *ast);

void koopa_raw_destory(const koopa_raw_program_t *raw);

koopa_error_code_t koopa_raw_dump(const koopa_raw_program_t *raw, FILE *outfile);

const char *value_kind2str(koopa_raw_value_kind_t kind);

void koopa_raw_dump_debug(const koopa_raw_program_t *raw, FILE *outfile);

#endif //KOOPA_RAW
