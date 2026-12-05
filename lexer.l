/* lexer.l - Analizador lexico de Calc8 (Flex) */
%option noyywrap nounput noinput yylineno

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "parser.tab.h"

int errores_lex = 0;
int columna = 1;
static int linea_comentario = 0;

#define YY_USER_ACTION { yylloc.first_line = yylineno; yylloc.first_column = columna; columna += yyleng; }

static void error_lex(const char *msj) {
    fprintf(stderr, "Error lexico (linea %d, columna %d): %s '%s'\n",
            yylineno, columna - (int)yyleng, msj, yytext);
    errores_lex++;
}

/* Convierte el lexema a numero sin desbordar: si es demasiado largo, se
 * guarda un valor fuera de rango para que el semantico lo reporte. */
static long a_numero(const char *txt, int base) {
    if (strlen(txt) > 9) return 999999;
    return strtol(txt, NULL, base);
}
%}

%x COMENTARIO

DIGITO    [0-9]
HEXDIG    [0-9a-fA-F]
ID        [a-zA-Z_][a-zA-Z0-9_]*

%%

"/*"                    { linea_comentario = yylineno; BEGIN(COMENTARIO); }
<COMENTARIO>"*/"        { BEGIN(INITIAL); }
<COMENTARIO>\n          { columna = 1; }
<COMENTARIO>.           { }
<COMENTARIO><<EOF>>     { fprintf(stderr, "Error lexico (linea %d): comentario de bloque sin cerrar\n",
                                  linea_comentario);
                          errores_lex++; BEGIN(INITIAL); return 0; }
"//"[^\n]*              { }

[ \t\r]+                { }
\n                      { columna = 1; }

 /* Palabras reservadas: van antes que ID (mismo largo -> gana la primera regla) */
"signed"                { return SIGNED; }
"unsigned"              { return UNSIGNED; }
"if"                    { return IF; }
"goto"                  { return GOTO; }
"AND"                   { return AND; }
"OR"                    { return OR; }
"XOR"                   { return XOR; }

"=="                    { yylval.rel = R_EQ; return REL; }
"!="                    { yylval.rel = R_NE; return REL; }
"<="                    { yylval.rel = R_LE; return REL; }
">="                    { yylval.rel = R_GE; return REL; }
"<"                     { yylval.rel = R_LT; return REL; }
">"                     { yylval.rel = R_GT; return REL; }

"="                     { return '='; }
"+"                     { return '+'; }
"-"                     { return '-'; }
";"                     { return ';'; }
":"                     { return ':'; }
","                     { return ','; }
"("                     { return '('; }
")"                     { return ')'; }

 /* Hexadecimal valido ANTES que la regla de error (empate de largo -> gana la valida) */
0[xX]{HEXDIG}+          { yylval.nodo = nodo_num(a_numero(yytext + 2, 16), yytext, 1, yylineno);
                          return HEX; }
 /* Hexadecimal mal formado: por longest match se come 0x1G o 0x completos */
0[xX][0-9a-zA-Z_]*      { error_lex("literal hexadecimal mal formado");
                          /* se entrega un literal de reemplazo para no provocar errores en cascada */
                          yylval.nodo = nodo_num(0, yytext, 1, yylineno); return HEX; }

{DIGITO}+               { yylval.nodo = nodo_num(a_numero(yytext, 10), yytext, 0, yylineno);
                          return DEC; }
 /* Numero pegado a letras, p. ej. 12abc */
{DIGITO}+[a-zA-Z_][a-zA-Z0-9_]*  { error_lex("literal numerico mal formado");
                          yylval.nodo = nodo_num(0, yytext, 0, yylineno); return DEC; }

{ID}                    { yylval.str = strdup(yytext); return ID; }

 /* Cualquier otro caracter: se reporta y se sigue leyendo */
.                       { error_lex("caracter no valido"); }

%%
