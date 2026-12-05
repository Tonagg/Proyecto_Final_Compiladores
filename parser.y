/* parser.y - Analizador sintactico de Calc8 (Bison) */
%{
#include <stdio.h>
#include <stdlib.h>
#include "ast.h"

int yylex(void);
void yyerror(const char *s);

Nodo *prog_decls = NULL;   /* bloque de declaraciones */
Nodo *prog_sents = NULL;   /* bloque de sentencias */
int errores_sin = 0;
%}

%code requires { #include "ast.h" }

%define parse.error custom
%locations

%union {
    char *str;
    Nodo *nodo;
    int   rel;
    Tipo  tipo;
}

%token FIN_ARCHIVO 0 "fin de archivo"
%token SIGNED "signed" UNSIGNED "unsigned" IF "if" GOTO "goto"
%token AND "AND" OR "OR" XOR "XOR"
%token <rel>  REL "operador relacional"
%token <str>  ID  "identificador"
%token <nodo> DEC "literal decimal"
%token <nodo> HEX "literal hexadecimal"

%type <nodo> decls decl lista_dec una_dec sents sent expr
%type <tipo> tipo

/* De menor a mayor precedencia. Los relacionales no estan aqui: viven en
 * la regla del if, fuera de las expresiones. */
%left OR
%left XOR
%left AND
%left '+' '-'

%%

programa
    : decls sents               { prog_decls = $1; prog_sents = $2; }
    ;

/* ---------- Bloque de declaraciones globales (va primero) ---------- */
decls
    : %empty                    { $$ = NULL; }
    | decls decl                { $$ = lista_concat($1, $2); }
    ;

decl
    : tipo lista_dec ';'        { for (Nodo *p = $2; p; p = p->sig) p->tipo = $1; $$ = $2; }
    | tipo error ';'            { $$ = NULL; yyerrok; }
    ;

tipo
    : SIGNED                    { $$ = T_S; }
    | UNSIGNED                  { $$ = T_U; }
    ;

lista_dec
    : una_dec                   { $$ = $1; }
    | lista_dec ',' una_dec     { $$ = lista_concat($1, $3); }
    ;

una_dec
    : ID                        { $$ = nodo_nuevo(N_DECL, @1.first_line); $$->nombre = $1; }
    | ID '=' expr               { $$ = nodo_nuevo(N_DECL, @1.first_line); $$->nombre = $1; $$->izq = $3; }
    ;

/* ---------- Bloque de sentencias ---------- */
sents
    : %empty                    { $$ = NULL; }
    | sents sent                { $$ = lista_concat($1, $2); }
    ;

sent
    : ID '=' expr ';'           { $$ = nodo_nuevo(N_ASIG, @1.first_line); $$->nombre = $1; $$->izq = $3; }
    | ID ':'                    { $$ = nodo_nuevo(N_ETIQ, @1.first_line); $$->nombre = $1; }
    | GOTO ID ';'               { $$ = nodo_nuevo(N_GOTO, @1.first_line); $$->nombre = $2; }
    | IF expr REL expr GOTO ID ';'
                                { $$ = nodo_nuevo(N_IF, @1.first_line);
                                  $$->izq = $2; $$->rel = $3; $$->der = $4; $$->nombre = $6; }
    | error ';'                 { $$ = NULL; yyerrok; }
    ;

/* ---------- Expresiones ---------- */
expr
    : expr '+' expr             { $$ = nodo_bin(OP_SUMA,  $1, $3, @2.first_line); }
    | expr '-' expr             { $$ = nodo_bin(OP_RESTA, $1, $3, @2.first_line); }
    | expr AND expr             { $$ = nodo_bin(OP_AND,   $1, $3, @2.first_line); }
    | expr XOR expr             { $$ = nodo_bin(OP_XOR,   $1, $3, @2.first_line); }
    | expr OR  expr             { $$ = nodo_bin(OP_OR,    $1, $3, @2.first_line); }
    | '(' expr ')'              { $$ = $2; }
    | ID                        { $$ = nodo_var($1, @1.first_line); }
    | DEC                       { $$ = $1; }
    | HEX                       { $$ = $1; }
    | '-' DEC                   { /* literal negativo: el signo lo arma la gramatica, no el lexico */
                                  char buf[64];
                                  snprintf(buf, sizeof buf, "-%s", $2->lexema);
                                  $$ = nodo_num(-$2->valor, buf, 0, @1.first_line); }
    ;

%%

/* Mensajes de error sintactico en espanol, con lo que se esperaba */
static int yyreport_syntax_error(const yypcontext_t *ctx) {
    errores_sin++;
    const YYLTYPE *loc = yypcontext_location(ctx);
    yysymbol_kind_t visto = yypcontext_token(ctx);
    fprintf(stderr, "Error sintactico (linea %d): ", loc->first_line);
    if (visto == YYSYMBOL_YYEOF)
        fprintf(stderr, "fin de archivo inesperado");
    else
        fprintf(stderr, "no se esperaba %s", yysymbol_name(visto));
    yysymbol_kind_t esperados[6];
    int n = yypcontext_expected_tokens(ctx, esperados, 6);
    if (n > 0) {
        fprintf(stderr, "; se esperaba ");
        for (int i = 0; i < n; i++)
            fprintf(stderr, "%s%s", i == 0 ? "" : (i == n - 1 ? " o " : ", "),
                    yysymbol_name(esperados[i]));
    }
    fprintf(stderr, "\n");
    return 0;
}

void yyerror(const char *s) {
    fprintf(stderr, "Error sintactico: %s\n", s);
    errores_sin++;
}
