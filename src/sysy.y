// 这里写一些选项, 可以控制 Flex/Bison 的某些行为
%code requires {
    #include <stdio.h>
    #include <string.h>
    #include <stdint.h>
    #include <stdlib.h>
}

%{

// 这里写一些全局的代码
// 因为最后要生成 C/C++ 文件, 实现主要逻辑的部分都是用 C/C++ 写的
// 难免会用到头文件, 所以通常头文件和一些全局声明/定义写在这里

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>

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
}

// lexer 返回的所有 token 种类的声明
// 注意 IDENT 和 INT_CONST 会返回 token 的值, 分别对应 str_val 和 int_val
%token  RETURN GE LE EQ NE AND OR
%token <str_val> INT
%token <str_val> IDENT
%token <int_val> INT_CONST

// 非终结符的类型定义
%type <ast_val> FuncType FuncDef Block Stmt Number
%type <ast_val> Exp PrimaryExp UnaryExp MulExp AddExp RelExp EqExp LogicExp

%%

// 这里写 Flex/Bison 的规则描述
// 对于 Bison, 这里写的是 parser 遇到某种语法规则后做的操作

// 开始符, CompUnit ::= FuncDef, 大括号后声明了解析完成后 parser 要做的事情
// 之前我们定义了 FuncDef 会返回一个 str_val, 也就是字符串指针
// 而 parser 一旦解析完 CompUnit, 就说明所有的 token 都被解析了, 即解析结束了
// 此时我们应该把 FuncDef 返回的结果收集起来, 作为 AST 传给调用 parser 的函数
// $1 指代规则里第一个符号的返回值, 也就是 FuncDef 的返回值
CompUnit: FuncDef {
    struct CompUnitAST *CompUnit = CompUnit_alloc($1);
    *ast = (struct BaseAST *)CompUnit;
};

// FuncDef ::= FuncType IDENT '(' ')' Block;
// 我们这里可以直接写 '(' 和 ')', 因为之前在 lexer 里已经处理了单个字符的情况
// 解析完成后, 把这些符号的结果收集起来, 然后拼成一个新的字符串, 作为结果返回
// $$ 表示非终结符的返回值, 我们可以通过给这个符号赋值的方法来返回结果
FuncDef: FuncType IDENT '(' ')' Block {
    struct FuncDef *funcdef = FuncDef_alloc($1, $2, $5);
    if(funcdef == NULL)
        yyerror(NULL, "[FuncDef]: memory not enough");
    $$ = (struct BaseAST *)funcdef;
};

// 同上, 不再解释
FuncType: INT {
    struct FuncType *functype = FuncType_alloc($1);
    if(functype == NULL)
        yyerror(NULL, "[FuncType]: memory not enough");
    $$ = (struct BaseAST *)functype;
};

Block: '{' Stmt '}' {
    struct Block *block = Block_alloc($2);
    if(block == NULL)
        yyerror(NULL, "[Block]: memory not enough");
    $$ = (struct BaseAST *)block;
};

Stmt: RETURN Exp ';' {
    struct Stmt *stmt = Stmt_alloc($2);
    if(stmt == NULL)
        yyerror(NULL, "[Stmt]: memory not enough");
    $$ = (struct BaseAST *)stmt;
};

Exp: '(' Exp ')' { $$ = $2; }; // 括号优先级最大
    | UnaryExp   { $$ = $1; }; // 第二是单目运算符
    | MulExp     { $$ = $1; }; // 第三是乘除法运算符
    | AddExp     { $$ = $1; }; // 第四是加减法运算符
    | RelExp     { $$ = $1; }; // 第五是大小比较运算符
    | EqExp      { $$ = $1; }; // 第六是等于比较运算符
    | LogicExp   { $$ = $1; }; // 第六是逻辑运算符
    | PrimaryExp { $$ = $1; }; // 第七是整数

PrimaryExp: Number{
    $$ = $1;
}
    | '(' Exp ')'{
    $$ = $2;
};

UnaryExp: '+' PrimaryExp {
    $$ = $2;
}
    | '+' UnaryExp {
    $$ = $2;
}
    | '-' PrimaryExp {
    struct Value_Integer *lvalue = Value_Integer_alloc(0, NULL);
    if(lvalue == NULL)
        yyerror(NULL, "[UnaryExp]: memory not enough");
    struct Value_operation *value = Value_operation_alloc((struct BaseAST *)lvalue, $2, Value_op_sub, NULL);
    if(value == NULL)
        yyerror(NULL, "[UnaryExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | '-' UnaryExp {
    struct Value_Integer *lvalue = Value_Integer_alloc(0, NULL);
    if(lvalue == NULL)
        yyerror(NULL, "[UnaryExp]: memory not enough");
    struct Value_operation *value = Value_operation_alloc((struct BaseAST *)lvalue, $2, Value_op_sub, NULL);
    if(value == NULL)
        yyerror(NULL, "[UnaryExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | '~' PrimaryExp {
    struct Value_Integer *lvalue = Value_Integer_alloc(-1, NULL);
    if(lvalue == NULL)
        yyerror(NULL, "[UnaryExp]: memory not enough");
    struct Value_operation *value = Value_operation_alloc((struct BaseAST *)lvalue, $2, Value_op_xor, NULL);
    if(value == NULL)
        yyerror(NULL, "[UnaryExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | '~' UnaryExp {
    struct Value_Integer *lvalue = Value_Integer_alloc(-1, NULL);
    if(lvalue == NULL)
        yyerror(NULL, "[UnaryExp]: memory not enough");
    struct Value_operation *value = Value_operation_alloc((struct BaseAST *)lvalue, $2, Value_op_xor, NULL);
    if(value == NULL)
        yyerror(NULL, "[UnaryExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | '!' PrimaryExp {
    struct Value_Integer *lvalue = Value_Integer_alloc(0, NULL);
    if(lvalue == NULL)
        yyerror(NULL, "[UnaryExp]: memory not enough");
    struct Value_operation *value = Value_operation_alloc((struct BaseAST *)lvalue, $2, Value_op_eq, NULL);
    if(value == NULL)
        yyerror(NULL, "[UnaryExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | '!' UnaryExp {
    struct Value_Integer *lvalue = Value_Integer_alloc(0, NULL);
    if(lvalue == NULL)
        yyerror(NULL, "[UnaryExp]: memory not enough");
    struct Value_operation *value = Value_operation_alloc((struct BaseAST *)lvalue, $2, Value_op_eq, NULL);
    if(value == NULL)
        yyerror(NULL, "[UnaryExp]: memory not enough");
    $$ = (struct BaseAST *)value;
};

MulExp: Exp '*' Exp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_mul, NULL);
    if(value == NULL)
        yyerror(NULL, "[MulExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | Exp '/' Exp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_div, NULL);
    if(value == NULL)
        yyerror(NULL, "[MulExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | Exp '%' Exp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_mod, NULL);
    if(value == NULL)
        yyerror(NULL, "[MulExp]: memory not enough");
    $$ = (struct BaseAST *)value;
};

AddExp: Exp '+' Exp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_add, NULL);
    if(value == NULL)
        yyerror(NULL, "[AddExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | Exp '-' Exp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_sub, NULL);
    if(value == NULL)
        yyerror(NULL, "[AddExp]: memory not enough");
    $$ = (struct BaseAST *)value;
};

RelExp: Exp '>' Exp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_gt, NULL);
    if(value == NULL)
        yyerror(NULL, "[RelExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | Exp GE Exp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_ge, NULL);
    if(value == NULL)
        yyerror(NULL, "[RelExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | Exp '<' Exp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_lt, NULL);
    if(value == NULL)
        yyerror(NULL, "[RelExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | Exp LE Exp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_le, NULL);
    if(value == NULL)
        yyerror(NULL, "[RelExp]: memory not enough");
    $$ = (struct BaseAST *)value;
};

EqExp: Exp EQ Exp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_eq, NULL);
    if(value == NULL)
        yyerror(NULL, "[EqExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | Exp NE Exp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_ne, NULL);
    if(value == NULL)
        yyerror(NULL, "[EqExp]: memory not enough");
    $$ = (struct BaseAST *)value;
};

LogicExp: Exp '&' Exp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_and, NULL);
    if(value == NULL)
        yyerror(NULL, "[LogicExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | Exp '|' Exp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_or, NULL);
    if(value == NULL)
        yyerror(NULL, "[LogicExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | Exp '^' Exp {
    struct Value_operation *value = Value_operation_alloc($1, $3, Value_op_xor, NULL);
    if(value == NULL)
        yyerror(NULL, "[LogicExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | Exp AND Exp {
    struct Value_Integer *t1value = Value_Integer_alloc(0, NULL);
    if(t1value == NULL)
        yyerror(NULL, "[LogicExp]: memory not enough");
    struct Value_operation *lvalue = Value_operation_alloc($1, (struct BaseAST *)t1value, Value_op_ne, NULL);
    if(lvalue == NULL)
        yyerror(NULL, "[LogicExp]: memory not enough");
    struct Value_Integer *t2value = Value_Integer_alloc(0, NULL);
    if(t2value == NULL)
        yyerror(NULL, "[LogicExp]: memory not enough");
    struct Value_operation *rvalue = Value_operation_alloc($3, (struct BaseAST *)t2value, Value_op_ne, NULL);
    if(rvalue == NULL)
        yyerror(NULL, "[LogicExp]: memory not enough");
    struct Value_operation *value = Value_operation_alloc((struct BaseAST *)lvalue, (struct BaseAST *)rvalue, Value_op_and, NULL);
    if(value == NULL)
        yyerror(NULL, "[LogicExp]: memory not enough");
    $$ = (struct BaseAST *)value;
}
    | Exp OR Exp {
    struct Value_Integer *t1value = Value_Integer_alloc(0, NULL);
    if(t1value == NULL)
        yyerror(NULL, "[LogicExp]: memory not enough");
    struct Value_operation *lvalue = Value_operation_alloc($1, (struct BaseAST *)t1value, Value_op_ne, NULL);
    if(lvalue == NULL)
        yyerror(NULL, "[LogicExp]: memory not enough");
    struct Value_Integer *t2value = Value_Integer_alloc(0, NULL);
    if(t2value == NULL)
        yyerror(NULL, "[LogicExp]: memory not enough");
    struct Value_operation *rvalue = Value_operation_alloc($3, (struct BaseAST *)t2value, Value_op_ne, NULL);
    if(rvalue == NULL)
        yyerror(NULL, "[LogicExp]: memory not enough");
    struct Value_operation *value = Value_operation_alloc((struct BaseAST *)lvalue, (struct BaseAST *)rvalue, Value_op_or, NULL);
    if(value == NULL)
        yyerror(NULL, "[LogicExp]: memory not enough");
    $$ = (struct BaseAST *)value;
};

Number: INT_CONST {
    struct Value_Integer *value = Value_Integer_alloc($1, NULL);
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
