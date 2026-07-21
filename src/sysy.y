// 这里写一些选项, 可以控制 Flex/Bison 的某些行为
%code requires {
    #include <stdio.h>
    #include <string.h>
    #include <stdint.h>
    #include <stdlib.h>
    #include "dynamic_list.h"
}

%{

// 这里写一些全局的代码
// 因为最后要生成 C/C++ 文件, 实现主要逻辑的部分都是用 C/C++ 写的
// 难免会用到头文件, 所以通常头文件和一些全局声明/定义写在这里

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include "dynamic_list.h"

/* AST 的定义 */
#include "ast_type.h"

// 声明 lexer 函数和错误处理函数
int yylex();
void yyerror(struct BaseAST **ast, const char *s);

%}

// 这里写一些 Flex/Bison 相关的定义
// 对于 Bison, 这里可以定义终结符/非终结符的类型

// 定义 parser 函数和错误处理函数的附加参数
// 我们需要返回一个字符串作为 AST, 所以我们把附加参数定义成字符串指针
// 解析完成后, 我们要手动修改这个参数, 把它设置成解析得到的字符串
%parse-param { struct BaseAST **ast }

// yylval 的定义, 我们把它定义成了一个联合体 (union)
// 因为 token 的值有的是字符串指针, 有的是整数
// 之前我们在 lexer 中用到的 str_val 和 int_val 就是在这里被定义的
%union {
    char            *str_val;
    int              int_val;
    struct BaseAST  *ast_val;
    dynamic_list_t  *list_val;
}

// lexer 返回的所有 token 种类的声明
// 注意 IDENT 和 INT_CONST 会返回 token 的值, 分别对应 str_val 和 int_val
%token  RETURN CONST IF ELSE WHILE BREAK CONTINUE GE LE EQ NE AND OR
%token INT VOID
%token <str_val> IDENT
%token <int_val> INT_CONST

%define parse.error verbose

%left OR
%left AND
%left '|'
%left '^'
%left '&'
%left EQ NE
%left GE LE '<' '>'
%left '+' '-'
%left '*' '/' '%'
%nonassoc THEN
%nonassoc ELSE

// 非终结符的类型定义
%type <ast_val> FuncDef Block Stmt Number CompUnit
%type <ast_val> Exp PrimaryExp UnaryExp MulExp AddExp RelExp EqExp LogicExp // lv3：运算符
%type <ast_val> BlockItem LVal // lv4：变量和常量
%type <list_val> Decl ConstDecl VarDecl // lv4：变量和常量
%type <ast_val> sub_block // lv5：子语句块
%type <ast_val> if_else_block // lv6：if语句块
%type <ast_val> while_block // lv7：while语句块
%type <ast_val> FuncFParam BType // lv8：全局变量和函数
%type <list_val> FuncFParams FuncRParams // lv8：全局变量和函数
%type <ast_val> InitVal // lv9：数组
%type <list_val> mutil_val_left n_dimension // lv9：数组

%%

// 这里写 Flex/Bison 的规则描述
// 对于 Bison, 这里写的是 parser 遇到某种语法规则后做的操作

// 开始符, CompUnit ::= FuncDef, 大括号后声明了解析完成后 parser 要做的事情
// 之前我们定义了 FuncDef 会返回一个 str_val, 也就是字符串指针
// 而 parser 一旦解析完 CompUnit, 就说明所有的 token 都被解析了, 即解析结束了
// 此时我们应该把 FuncDef 返回的结果收集起来, 作为 AST 传给调用 parser 的函数
// $1 指代规则里第一个符号的返回值, 也就是 FuncDef 的返回值
CompUnit: FuncDef {
    struct CompUnitAST *CompUnit = CompUnit_alloc();
    if(CompUnit == NULL)
        yyerror(NULL, "[CompUnit]: memory not enough");
    int ret = append_lib_func((struct BaseAST *)CompUnit);
    if(ret != 0)
        yyerror(NULL, "[CompUnit]: append_lib_func error");
    ret = CompUnit_append_func((struct BaseAST *)CompUnit, $1);
    if(ret != 0)
        yyerror(NULL, "[CompUnit]: CompUnit_append_func error");
    *ast = (struct BaseAST *)CompUnit;
    $$ = (struct BaseAST *)CompUnit;
}
    | CompUnit FuncDef {
    int ret = CompUnit_append_func($1, $2);
    if(ret != 0)
        yyerror(NULL, "[CompUnit]: CompUnit_append_func error");
    *ast = $1;
    $$ = $1;
}
    | Decl {
    struct CompUnitAST *CompUnit = CompUnit_alloc();
    if(CompUnit == NULL)
        yyerror(NULL, "[CompUnit]: memory not enough");
    int ret = append_lib_func((struct BaseAST *)CompUnit);
    if(ret != 0)
        yyerror(NULL, "[CompUnit]: append_lib_func error");
    ret = CompUnit_append_decl((struct BaseAST *)CompUnit, $1);
    if(ret != 0)
        yyerror(NULL, "[CompUnit]: CompUnit_append_decl error");
    *ast = (struct BaseAST *)CompUnit;
    $$ = (struct BaseAST *)CompUnit;
}
    | CompUnit Decl {
    int ret = CompUnit_append_decl($1, $2);
    if(ret != 0)
        yyerror(NULL, "[CompUnit]: CompUnit_append_decl error");
    *ast = $1;
    $$ = $1;
}

// FuncDef ::= FuncType IDENT '(' ')' Block;
// 我们这里可以直接写 '(' 和 ')', 因为之前在 lexer 里已经处理了单个字符的情况
// 解析完成后, 把这些符号的结果收集起来, 然后拼成一个新的字符串, 作为结果返回
// $$ 表示非终结符的返回值, 我们可以通过给这个符号赋值的方法来返回结果
FuncDef: BType IDENT '(' ')' Block {
    struct FuncDef *funcdef = FuncDef_alloc($1, $2, NULL, $5);
    if(funcdef == NULL)
        yyerror(NULL, "[FuncDef]: memory not enough");
    $$ = (struct BaseAST *)funcdef;
}
    | BType IDENT '(' FuncFParams ')' Block {
    struct FuncDef *funcdef = FuncDef_alloc($1, $2, $4, $6);
    if(funcdef == NULL)
        yyerror(NULL, "[FuncDef]: memory not enough");
    $$ = (struct BaseAST *)funcdef;
}
    | VOID IDENT '(' ')' Block {
    struct FuncType *functype = FuncType_void_alloc();
    if(functype == NULL)
        yyerror(NULL, "[FuncDef]: memory not enough");
    $$ = (struct BaseAST *)functype;
    struct FuncDef *funcdef = FuncDef_alloc((struct BaseAST *)functype, $2, NULL, $5);
    if(funcdef == NULL)
        yyerror(NULL, "[FuncDef]: memory not enough");
    $$ = (struct BaseAST *)funcdef;
}
    | VOID IDENT '(' FuncFParams ')' Block {
    struct FuncType *functype = FuncType_void_alloc();
    if(functype == NULL)
        yyerror(NULL, "[FuncDef]: memory not enough");
    $$ = (struct BaseAST *)functype;
    struct FuncDef *funcdef = FuncDef_alloc((struct BaseAST *)functype, $2, $4, $6);
    if(funcdef == NULL)
        yyerror(NULL, "[FuncDef]: memory not enough");
    $$ = (struct BaseAST *)funcdef;
}

FuncFParams: FuncFParam {
    dynamic_list_t *list = malloc(sizeof(dynamic_list_t));
    if(list == NULL)
        yyerror(NULL, "[FuncFParams]: memory not enough");
    dyn_list_init(list);
    dyn_list_push_double(list, $1);
    $$ = list;
}
    | FuncFParams ',' FuncFParam {
    dyn_list_push_double($1, $3);
    $$ = $1;
}

FuncFParam: BType IDENT {
    struct parameter *parameter = parameter_alloc($1, $2, NULL, 0);
    if(parameter == NULL)
        yyerror(NULL, "[FuncFParam]: memory not enough");
    $$ = (struct BaseAST *)parameter;
}
    | BType IDENT '[' ']' {
    struct parameter *parameter = parameter_alloc($1, $2, NULL, 1);
    if(parameter == NULL)
        yyerror(NULL, "[FuncFParam]: memory not enough");
    $$ = (struct BaseAST *)parameter;
}
    | BType IDENT '[' ']' n_dimension {
    struct parameter *parameter = parameter_alloc($1, $2, $5, 1);
    if(parameter == NULL)
        yyerror(NULL, "[FuncFParam]: memory not enough");
    $$ = (struct BaseAST *)parameter;
}

BType: INT {
    struct FuncType *btype = FuncType_i32_alloc();
    if(btype == NULL)
        yyerror(NULL, "[BType]: memory not enough");
    $$ = (struct BaseAST *)btype;
}

Block: '{' BlockItem '}' {
    $$ = $2;
}
    | '{' '}' {
    struct Block *block = Block_alloc();
    if(block == NULL)
        yyerror(NULL, "[Block]: memory not enough");
    $$ = (struct BaseAST *)block;
};

BlockItem: Decl {
    struct Block *block = Block_alloc();
    if(block == NULL)
        yyerror(NULL, "[BlockItem]: memory not enough");
    int ret = Block_append_Decl((struct BaseAST *)block, $1);
    if(ret != 0)
        yyerror(NULL, "[BlockItem]: Block append Stmt error");
    $$ = (struct BaseAST *)block;
} 
    | BlockItem Decl {
    int ret = Block_append_Decl($1, $2);
    if(ret != 0)
        yyerror(NULL, "[BlockItem]: Block append Stmt error");
    $$ = $1;
}
    | Stmt {
    struct Block *block = Block_alloc();
    if(block == NULL)
        yyerror(NULL, "[BlockItem]: memory not enough");
    int ret = Block_append_Stmt((struct BaseAST *)block, $1);
    if(ret != 0)
        yyerror(NULL, "[BlockItem]: Block append Stmt error");
    $$ = (struct BaseAST *)block;
}
    | BlockItem Stmt {
    int ret = Block_append_Stmt($1, $2);
    if(ret != 0)
        yyerror(NULL, "[BlockItem]: Block append Stmt error");
    $$ = $1;
};

Decl: ConstDecl ';'{ $$ = $1; };
    |   VarDecl ';'{ $$ = $1; };

ConstDecl: CONST BType IDENT '=' InitVal {
    struct BaseAST *btype = $2;
    btype->free(btype);
    struct Variable_with_init *constant = Variable_constant_alloc($3, NULL, $5);
    if(constant == NULL)
        yyerror(NULL, "[ConstDecl]: memory not enough");
    dynamic_list_t *list = malloc(sizeof(dynamic_list_t));
    if(list == NULL)
        yyerror(NULL, "[ConstDecl]: memory not enough");
    dyn_list_init(list);
    dyn_list_push_double(list, constant);
    $$ = list;
}
    | ConstDecl ',' IDENT '=' InitVal {
    struct Variable_with_init *constant = Variable_constant_alloc($3, NULL, $5);
    if(constant == NULL)
        yyerror(NULL, "[ConstDecl]: memory not enough");
    dyn_list_push_double($1, constant);
    $$ = $1;
}
    | CONST BType IDENT n_dimension '=' InitVal {
    struct BaseAST *btype = $2;
    btype->free(btype);
    struct Variable_with_init *constant = Variable_constant_alloc($3, $4, $6);
    if(constant == NULL)
        yyerror(NULL, "[ConstDecl]: memory not enough");
    dynamic_list_t *list = malloc(sizeof(dynamic_list_t));
    if(list == NULL)
        yyerror(NULL, "[ConstDecl]: memory not enough");
    dyn_list_init(list);
    dyn_list_push_double(list, constant);
    $$ = list;
}
    | ConstDecl ',' IDENT n_dimension '=' InitVal {
    struct Variable_with_init *constant = Variable_constant_alloc($3, $4, $6);
    if(constant == NULL)
        yyerror(NULL, "[ConstDecl]: memory not enough");
    dyn_list_push_double($1, constant);
    $$ = $1;
}

VarDecl: BType IDENT{
    struct BaseAST *btype = $1;
    btype->free(btype);
    struct Variable *var = Variable_alloc($2, NULL);
    if(var == NULL)
        yyerror(NULL, "[VarDecl]: Variable_alloc error");
    dynamic_list_t *list = malloc(sizeof(dynamic_list_t));
    if(list == NULL)
        yyerror(NULL, "[VarDecl]: memory not enough");
    dyn_list_init(list);
    dyn_list_push_double(list, var);
    $$ = list;
}
    | BType IDENT '=' InitVal {
    struct BaseAST *btype = $1;
    btype->free(btype);
    struct Variable_with_init *var_init = Variable_with_init_alloc($2, NULL, $4);
    if(var_init == NULL)
        yyerror(NULL, "[VarDecl]: Variable_with_init_alloc error");
    dynamic_list_t *list = malloc(sizeof(dynamic_list_t));
    if(list == NULL)
        yyerror(NULL, "[VarDecl]: memory not enough");
    dyn_list_init(list);
    dyn_list_push_double(list, var_init);
    $$ = list;
}
    | VarDecl ',' IDENT {
    struct Variable *var = Variable_alloc($3, NULL);
    if(var == NULL)
        yyerror(NULL, "[VarDecl]: Variable_alloc error");
    dyn_list_push_double($1, var);
    $$ = $1;
}
    | VarDecl ',' IDENT '=' InitVal {
    struct Variable_with_init *var_init = Variable_with_init_alloc($3, NULL, $5);
    if(var_init == NULL)
        yyerror(NULL, "[VarDecl]: Variable_with_init_alloc error");
    dyn_list_push_double($1, var_init);
    $$ = $1;
}
    | BType IDENT n_dimension {
    struct BaseAST *btype = $1;
    btype->free(btype);
    struct Variable *var = Variable_alloc($2, $3);
    if(var == NULL)
        yyerror(NULL, "[VarDecl]: Variable_alloc error");
    dynamic_list_t *list = malloc(sizeof(dynamic_list_t));
    if(list == NULL)
        yyerror(NULL, "[VarDecl]: memory not enough");
    dyn_list_init(list);
    dyn_list_push_double(list, var);
    $$ = list;
}
    | BType IDENT n_dimension '=' InitVal {
    struct BaseAST *btype = $1;
    btype->free(btype);
    struct Variable_with_init *var_init = Variable_with_init_alloc($2, $3, $5);
    if(var_init == NULL)
        yyerror(NULL, "[VarDecl]: Variable_with_init_alloc error");
    dynamic_list_t *list = malloc(sizeof(dynamic_list_t));
    if(list == NULL)
        yyerror(NULL, "[VarDecl]: memory not enough");
    dyn_list_init(list);
    dyn_list_push_double(list, var_init);
    $$ = list;
}
    | VarDecl ',' IDENT n_dimension {
    struct Variable *var = Variable_alloc($3, $4);
    if(var == NULL)
        yyerror(NULL, "[VarDecl]: Variable_alloc error");
    dyn_list_push_double($1, var);
    $$ = $1;
}
    | VarDecl ',' IDENT n_dimension '=' InitVal {
    struct Variable_with_init *var_init = Variable_with_init_alloc($3, $4, $6);
    if(var_init == NULL)
        yyerror(NULL, "[VarDecl]: Variable_with_init_alloc error");
    dyn_list_push_double($1, var_init);
    $$ = $1;
}

n_dimension: '[' Exp ']' {
    dynamic_list_t *list = malloc(sizeof(dynamic_list_t));
    if(list == NULL)
        yyerror(NULL, "[n_dimension]: memory not enough");
    dyn_list_init(list);
    dyn_list_push_double(list, $2);
    $$ = list;
}
    | n_dimension '[' Exp ']' {
    dyn_list_push_double($1, $3);
    $$ = $1;
}

InitVal: Exp {
    $$ = $1;
}
    | '{' mutil_val_left '}' {
    struct Value_mutil_value *Value_mutil_value = Value_mutil_value_alloc($2);
    if(Value_mutil_value == NULL)
        yyerror(NULL, "[InitVal]: Value_mutil_value_alloc error");
    $$ = (struct BaseAST *)Value_mutil_value;
}
    | '{' '}' {
    dynamic_list_t *list = malloc(sizeof(dynamic_list_t));
    if(list == NULL)
        yyerror(NULL, "[VarDecl]: memory not enough");
    dyn_list_init(list);
    struct Value_mutil_value *Value_mutil_value = Value_mutil_value_alloc(list);
    if(Value_mutil_value == NULL)
        yyerror(NULL, "[InitVal]: Value_mutil_value_alloc error");
    $$ = (struct BaseAST *)Value_mutil_value;
}

mutil_val_left: InitVal {
    dynamic_list_t *list = malloc(sizeof(dynamic_list_t));
    if(list == NULL)
        yyerror(NULL, "[mutil_val_left]: memory not enough");
    dyn_list_init(list);
    dyn_list_push_double(list, $1);
    $$ = list;
}
    | mutil_val_left ',' InitVal {
    dyn_list_push_double($1, $3);
    $$ = $1;
}

Stmt: LVal '=' Exp ';' {
    struct assign *assign = assign_alloc($1, $3);
    if(assign == NULL)
        yyerror(NULL, "[Stmt]: memory not enough");
    $$ = (struct BaseAST *)assign;
}
    | sub_block {
    struct sub_block *sub_block = sub_block_alloc($1);
    if(sub_block == NULL)
        yyerror(NULL, "[Stmt]: memory not enough");
    $$ = (struct BaseAST *)sub_block;
}
    | if_else_block {
    $$ = $1;
}
    | while_block {
    $$ = $1;
}
    | BREAK ';' {
    struct Break *Break_stmt = Break_alloc();
    if(Break_stmt == NULL)
        yyerror(NULL, "[Stmt]: memory not enough");
    $$ = (struct BaseAST *)Break_stmt;
} 
    | CONTINUE ';' {
    struct Break *continue_stmt = continue_alloc();
    if(continue_stmt == NULL)
        yyerror(NULL, "[Stmt]: memory not enough");
    $$ = (struct BaseAST *)continue_stmt;
} 
    | Exp ';' {
    struct Stmt *stmt = Stmt_exp_alloc($1);
    if(stmt == NULL)
        yyerror(NULL, "[Stmt]: memory not enough");
    $$ = (struct BaseAST *)stmt;
}
    | ';' {
    $$ = NULL;
}
    | RETURN ';' {
    struct Stmt *stmt = Stmt_return_alloc(NULL);
    if(stmt == NULL)
        yyerror(NULL, "[Stmt]: memory not enough");
    $$ = (struct BaseAST *)stmt;
}
    | RETURN Exp ';' {
    struct Stmt *stmt = Stmt_return_alloc($2);
    if(stmt == NULL)
        yyerror(NULL, "[Stmt]: memory not enough");
    $$ = (struct BaseAST *)stmt;
}

sub_block: Block{
    $$ = $1;
}

if_else_block: IF '(' Exp ')' Stmt ELSE Stmt {
    struct if_block *if_block = if_else_block_alloc($3, $5, $7);
    if(if_block == NULL)
        yyerror(NULL, "[if_else_block]: memory not enough");
    $$ = (struct BaseAST *)if_block;
}
    | IF '(' Exp ')' Stmt %prec THEN {
    struct if_block *if_block = if_block_alloc($3, $5);
    if(if_block == NULL)
        yyerror(NULL, "[if_block]: memory not enough");
    $$ = (struct BaseAST *)if_block;
}

while_block: WHILE '(' Exp ')' Stmt {
    struct while_block *while_block = while_block_alloc($3, $5);
    if(while_block == NULL)
        yyerror(NULL, "[while_block]: memory not enough");
    $$ = (struct BaseAST *)while_block;
}

Exp: LogicExp   { $$ = $1; };

PrimaryExp: Number{
    $$ = $1;
}
    | LVal {
    $$ = $1;
}
    | '(' Exp ')'{
    $$ = $2;
};

LVal: IDENT {
    struct Value_Leftvalue *Value_Leftvalue = Value_Leftvalue_alloc($1, NULL);
    if(Value_Leftvalue == NULL)
        yyerror(NULL, "[LVal]: Value_Leftvalue_alloc error");
    $$ = (struct BaseAST *)Value_Leftvalue;
}
    | IDENT n_dimension {
    struct Value_Leftvalue *Value_Leftvalue = Value_Leftvalue_alloc($1, $2);
    if(Value_Leftvalue == NULL)
        yyerror(NULL, "[LVal]: Value_Leftvalue_alloc error");
    $$ = (struct BaseAST *)Value_Leftvalue;
}

UnaryExp: PrimaryExp {
    $$ = $1;
}
    | IDENT '(' FuncRParams ')' {
    struct Value_call *value = Value_call_alloc($1, $3);
    if(value == NULL)
        yyerror(NULL, "[UnaryExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | IDENT '(' ')' {
    struct Value_call *value = Value_call_alloc($1, NULL);
    if(value == NULL)
        yyerror(NULL, "[UnaryExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | '+' UnaryExp {
    $$ = $2;
}
    | '-' UnaryExp {
    struct Value_Integer *lvalue = Value_Integer_alloc(0);
    if(lvalue == NULL)
        yyerror(NULL, "[UnaryExp]: memory not enough");
    struct Value_operation *value = Value_operation_alloc((struct BaseAST *)lvalue, $2, Value_op_sub);
    if(value == NULL)
        yyerror(NULL, "[UnaryExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | '~' UnaryExp {
    struct Value_Integer *lvalue = Value_Integer_alloc(-1);
    if(lvalue == NULL)
        yyerror(NULL, "[UnaryExp]: memory not enough");
    struct Value_operation *value = Value_operation_alloc((struct BaseAST *)lvalue, $2, Value_op_xor);
    if(value == NULL)
        yyerror(NULL, "[UnaryExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | '!' UnaryExp {
    struct Value_Integer *lvalue = Value_Integer_alloc(0);
    if(lvalue == NULL)
        yyerror(NULL, "[UnaryExp]: memory not enough");
    struct Value_operation *value = Value_operation_alloc((struct BaseAST *)lvalue, $2, Value_op_eq);
    if(value == NULL)
        yyerror(NULL, "[UnaryExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}

FuncRParams: Exp {
    dynamic_list_t *list = malloc(sizeof(dynamic_list_t));
    if(list == NULL)
        yyerror(NULL, "[FuncFParams]: memory not enough");
    dyn_list_init(list);
    dyn_list_push_double(list, $1);
    $$ = list;
}
    | FuncRParams ',' Exp {
    dyn_list_push_double($1, $3);
    $$ = $1;
}

MulExp: UnaryExp {
    $$ = $1;
}
    | MulExp '*' MulExp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_mul);
    if(value == NULL)
        yyerror(NULL, "[MulExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | MulExp '/' MulExp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_div);
    if(value == NULL)
        yyerror(NULL, "[MulExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | MulExp '%' MulExp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_mod);
    if(value == NULL)
        yyerror(NULL, "[MulExp]: memory not enough");
    $$ = (struct BaseAST *)value;
};

AddExp: MulExp {
    $$ = $1;
}
    | AddExp '+' AddExp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_add);
    if(value == NULL)
        yyerror(NULL, "[AddExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | AddExp '-' AddExp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_sub);
    if(value == NULL)
        yyerror(NULL, "[AddExp]: memory not enough");
    $$ = (struct BaseAST *)value;
};

RelExp: AddExp {
    $$ = $1;
}
    | RelExp '>' RelExp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_gt);
    if(value == NULL)
        yyerror(NULL, "[RelExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | RelExp GE RelExp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_ge);
    if(value == NULL)
        yyerror(NULL, "[RelExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | RelExp '<' RelExp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_lt);
    if(value == NULL)
        yyerror(NULL, "[RelExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | RelExp LE RelExp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_le);
    if(value == NULL)
        yyerror(NULL, "[RelExp]: memory not enough");
    $$ = (struct BaseAST *)value;
};

EqExp: RelExp {
    $$ = $1;
}
    | EqExp EQ EqExp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_eq);
    if(value == NULL)
        yyerror(NULL, "[EqExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | EqExp NE EqExp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_ne);
    if(value == NULL)
        yyerror(NULL, "[EqExp]: memory not enough");
    $$ = (struct BaseAST *)value;
};

LogicExp: EqExp {
    $$ = $1;
} 
    | LogicExp '&' LogicExp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_and);
    if(value == NULL)
        yyerror(NULL, "[LogicExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | LogicExp '|' LogicExp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_or);
    if(value == NULL)
        yyerror(NULL, "[LogicExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | LogicExp '^' LogicExp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_xor);
    if(value == NULL)
        yyerror(NULL, "[LogicExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | LogicExp AND LogicExp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_logic_and);
    if(value == NULL)
        yyerror(NULL, "[LogicExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | LogicExp OR LogicExp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_logic_or);
    if(value == NULL)
        yyerror(NULL, "[LogicExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}

Number: INT_CONST {
    struct Value_Integer *value = Value_Integer_alloc($1);
    if(value == NULL)
        yyerror(NULL, "[Number]: memory not enough");
    $$ = (struct BaseAST *)value;
};

%%

// 这里写一些用户自定义的代码
// 比如你希望在生成的 C/C++ 文件里定义一个函数, 做一些辅助工作
// 你同时希望在之前的规则描述里调用你定义的函数
// 那么, 你可以把 C/C++ 的函数定义写在这里, 声明写在文件开头

// 定义错误处理函数, 其中第二个参数是错误信息
// parser 如果发生错误 (例如输入的程序出现了语法错误), 就会调用这个函数
void yyerror(struct BaseAST **ast, const char *s) {
    (void)ast;
    printf("error: %s\n", s);
}
