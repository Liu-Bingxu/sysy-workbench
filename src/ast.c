#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "ast_type.h"

static const char *koopa_type_str(char *type){
    if(strcmp(type, "int") == 0)
        return "i32";
    fprintf(stderr, "Unkown type: %s\n", type);
    assert(0);
    return NULL;
}

static void dump_indent(FILE *outfile, int indent){
    for(; indent > 0; indent--)
        fprintf(outfile, "    ");
}

static void Stmt_dump_koopa_text(struct BaseAST *self, int indent, FILE *outfile){
    struct Stmt *Stmt = (struct Stmt *)self;
    dump_indent(outfile, indent); fprintf(outfile, "ret %d\n", Stmt->int_const);
}

static void Stmt_dump(struct BaseAST *self, int indent, FILE *outfile){
    struct Stmt *Stmt = (struct Stmt *)self;
    dump_indent(outfile, indent); fprintf(outfile, "Stmt { \n");
    dump_indent(outfile, indent + 1); fprintf(outfile, "num: %d\n", Stmt->int_const);
    dump_indent(outfile, indent); fprintf(outfile, "}\n");
}

static void Stmt_free(struct BaseAST *self){
    struct Stmt *Stmt = (struct Stmt *)self;
    free(Stmt);
}

static void Block_dump_koopa_text(struct BaseAST *self, int indent, FILE *outfile){
    struct Block *Block = (struct Block *)self;
    // TODO 现在认为只有一个基本块
    dump_indent(outfile, indent); fprintf(outfile, "%%entry:\n");
    void **objp = NULL;
    dyn_list_for_each(&Block->stmt, objp){
        struct Stmt *stmt = (struct Stmt *)(*objp);
        stmt->base.dump_koopa_text((struct BaseAST *)stmt, indent + 1, outfile);
    }
}

static void Block_dump(struct BaseAST *self, int indent, FILE *outfile){
    struct Block *Block = (struct Block *)self;
    dump_indent(outfile, indent); fprintf(outfile, "Block { \n");
    void **objp = NULL;
    dyn_list_for_each(&Block->stmt, objp){
        struct Stmt *stmt = (struct Stmt *)(*objp);
        stmt->base.dump((struct BaseAST *)stmt, indent + 1, outfile);
    }
    dump_indent(outfile, indent); fprintf(outfile, "}\n");
}

static void Block_free(struct BaseAST *self){
    struct Block *Block = (struct Block *)self;
    void **objp = NULL;
    dyn_list_for_each(&Block->stmt, objp){
        struct Stmt *stmt = (struct Stmt *)(*objp);
        stmt->base.free((struct BaseAST *)stmt);
    }
    dyn_list_del(&Block->stmt);
    free(Block);
}

static void FuncType_dump_koopa_text(struct BaseAST *self, int indent, FILE *outfile){
    (void)indent;
    struct FuncType *FuncType = (struct FuncType *)self;
    fprintf(outfile, "%s", koopa_type_str(FuncType->type));
}

static void FuncType_dump(struct BaseAST *self, int indent, FILE *outfile){
    struct FuncType *FuncType = (struct FuncType *)self;
    dump_indent(outfile, indent);  fprintf(outfile, "FuncType: %s,\n", FuncType->type);
}

static void FuncType_free(struct BaseAST *self){
    struct FuncType *FuncType = (struct FuncType *)self;
    free(FuncType->type);
    free(FuncType);
}

static void FuncDef_dump_koopa_text(struct BaseAST *self, int indent, FILE *outfile){
    struct FuncDef *FuncDef = (struct FuncDef *)self;
    dump_indent(outfile, indent); fprintf(outfile, "fun @%s(): ", FuncDef->ident);
    FuncDef->type->base.dump_koopa_text((struct BaseAST *)FuncDef->type, indent + 1, outfile);
    fprintf(outfile, "{\n");
    FuncDef->block->base.dump_koopa_text((struct BaseAST *)FuncDef->block, indent + 1, outfile);
    dump_indent(outfile, indent); fprintf(outfile, "}\n");
}

static void FuncDef_dump(struct BaseAST *self, int indent, FILE *outfile){
    struct FuncDef *FuncDef = (struct FuncDef *)self;
    dump_indent(outfile, indent); fprintf(outfile, "FuncDef { \n");
    FuncDef->type->base.dump((struct BaseAST *)FuncDef->type, indent + 1, outfile);
    dump_indent(outfile, indent + 1); fprintf(outfile, "ident: \"%s\",\n", FuncDef->ident);
    FuncDef->block->base.dump((struct BaseAST *)FuncDef->block, indent + 1, outfile);
    dump_indent(outfile, indent); fprintf(outfile, "},\n");
}

static void FuncDef_free(struct BaseAST *self){
    struct FuncDef *FuncDef = (struct FuncDef *)self;
    FuncDef->type->base.free((struct BaseAST *)FuncDef->type);
    free(FuncDef->ident);
    FuncDef->block->base.free((struct BaseAST *)FuncDef->block);
    free(FuncDef);
}

static void CompUnit_dump_koopa_text(struct BaseAST *self, int indent, FILE *outfile){
    struct CompUnitAST *CompUnitAST = (struct CompUnitAST *)self;
    void **FuncDef_objp = NULL;
    dyn_list_for_each(&CompUnitAST->funcdef, FuncDef_objp){
        struct FuncDef *funcdef = (struct FuncDef *)(*FuncDef_objp);
        funcdef->base.dump_koopa_text((struct BaseAST *)funcdef, indent, outfile);
    }
}

static void CompUnit_dump(struct BaseAST *self, int indent, FILE *outfile){
    struct CompUnitAST *CompUnitAST = (struct CompUnitAST *)self;
    dump_indent(outfile, indent); fprintf(outfile, "CompUnit { \n");
    void **FuncDef_objp = NULL;
    dyn_list_for_each(&CompUnitAST->funcdef, FuncDef_objp){
        struct FuncDef *funcdef = (struct FuncDef *)(*FuncDef_objp);
        funcdef->base.dump((struct BaseAST *)funcdef, indent + 1, outfile);
    }
    dump_indent(outfile, indent); fprintf(outfile, "}\n");
}

static void CompUnit_free(struct BaseAST *self){
    struct CompUnitAST *CompUnitAST = (struct CompUnitAST *)self;
    void **FuncDef_objp = NULL;
    dyn_list_for_each(&CompUnitAST->funcdef, FuncDef_objp){
        struct FuncDef *funcdef = (struct FuncDef *)(*FuncDef_objp);
        funcdef->base.free((struct BaseAST *)funcdef);
    }
    dyn_list_del(&CompUnitAST->funcdef);
    free(CompUnitAST);
}

struct Stmt *Stmt_alloc(int int_const){
    struct Stmt *Stmt = malloc(sizeof(struct Stmt));
    if(Stmt == NULL)
        return NULL;
    Stmt->base.dump_koopa_text = Stmt_dump_koopa_text;
    Stmt->base.dump = Stmt_dump;
    Stmt->base.free = Stmt_free;
    Stmt->int_const = int_const;
    return Stmt;
}

struct Block *Block_alloc(struct BaseAST *stmt){
    struct Block *Block = malloc(sizeof(struct Block));
    if(Block == NULL)
        return NULL;
    Block->base.dump_koopa_text = Block_dump_koopa_text;
    Block->base.dump = Block_dump;
    Block->base.free = Block_free;
    dyn_list_init(&Block->stmt);
    dyn_list_push_linear(&Block->stmt, stmt, 1);
    return Block;
}

struct FuncType *FuncType_alloc(char *type){
    struct FuncType *FuncType = malloc(sizeof(struct FuncType));
    if(FuncType == NULL)
        return NULL;
    FuncType->base.dump_koopa_text = FuncType_dump_koopa_text;
    FuncType->base.dump = FuncType_dump;
    FuncType->base.free = FuncType_free;
    FuncType->type      = type;
    return FuncType;
}

struct FuncDef *FuncDef_alloc(struct BaseAST *functype, char *ident, struct BaseAST *block){
    struct FuncDef *FuncDef = malloc(sizeof(struct FuncDef));
    if(FuncDef == NULL)
        return NULL;
    FuncDef->base.dump_koopa_text = FuncDef_dump_koopa_text;
    FuncDef->base.dump = FuncDef_dump;
    FuncDef->base.free = FuncDef_free;
    FuncDef->block     = (struct Block *)block;
    FuncDef->type      = (struct FuncType *)functype;
    FuncDef->ident     = ident;
    return FuncDef;
}

struct CompUnitAST *CompUnit_alloc(struct BaseAST *funcdef){
    struct CompUnitAST *CompUnitAST = malloc(sizeof(struct CompUnitAST));
    if(CompUnitAST == NULL)
        return NULL;
    CompUnitAST->base.dump_koopa_text = CompUnit_dump_koopa_text;
    CompUnitAST->base.dump = CompUnit_dump;
    CompUnitAST->base.free = CompUnit_free;
    dyn_list_init(&CompUnitAST->funcdef);
    dyn_list_push_linear(&CompUnitAST->funcdef, funcdef, 1);
    return CompUnitAST;
}
