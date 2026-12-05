/* ast.h - Arbol de sintaxis abstracta del lenguaje Calc8 */
#ifndef AST_H
#define AST_H

#include <stdio.h>

/* Tipos del lenguaje. T_ANY es un literal entre 0 y 127, que cabe en
 * signed y en unsigned: adopta el tipo del otro operando o del destino. */
typedef enum { T_ERR = 0, T_S, T_U, T_ANY } Tipo;

typedef enum { N_DECL, N_ASIG, N_ETIQ, N_GOTO, N_IF, N_NUM, N_VAR, N_BIN } Clase;
typedef enum { OP_SUMA, OP_RESTA, OP_AND, OP_OR, OP_XOR } Op;
typedef enum { R_EQ, R_NE, R_LT, R_LE, R_GT, R_GE } Rel;

typedef struct Nodo {
    Clase clase;
    int linea;
    char *nombre;          /* variable, destino o etiqueta */
    Tipo tipo;             /* decl: tipo declarado; expr: tipo inferido; if: tipo de comparacion */
    Op op;                 /* N_BIN */
    Rel rel;               /* N_IF */
    struct Nodo *izq;      /* N_BIN, N_IF: operando izquierdo; N_ASIG, N_DECL: expresion */
    struct Nodo *der;      /* N_BIN, N_IF: operando derecho */
    long valor;            /* N_NUM o expresion constante */
    char *lexema;          /* texto original del literal */
    int es_const;          /* 1 si la expresion es constante (literal o plegada) */
    int es_hex;            /* N_NUM: el literal se escribio en hexadecimal */
    struct Nodo *sig;      /* siguiente en una lista */
} Nodo;

Nodo *nodo_nuevo(Clase c, int linea);
Nodo *nodo_num(long valor, const char *lexema, int es_hex, int linea);
Nodo *nodo_var(char *nombre, int linea);
Nodo *nodo_bin(Op op, Nodo *izq, Nodo *der, int linea);
Nodo *lista_concat(Nodo *a, Nodo *b);

const char *tipo_str(Tipo t);      /* "signed", "unsigned", ... */
const char *tipo_corto(Tipo t);    /* "s", "u" */
const char *op_str(Op op);
const char *rel_str(Rel r);

/* Imprime el arbol completo (declaraciones y sentencias) con sangria */
void imprimir_ast(FILE *f, Nodo *decls, Nodo *sents);

#endif
