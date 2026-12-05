/* ast.c - Construccion de nodos del arbol de sintaxis abstracta */
#include <stdlib.h>
#include <string.h>
#include "ast.h"

Nodo *nodo_nuevo(Clase c, int linea) {
    Nodo *n = calloc(1, sizeof(Nodo));
    n->clase = c;
    n->linea = linea;
    return n;
}

Nodo *nodo_num(long valor, const char *lexema, int es_hex, int linea) {
    Nodo *n = nodo_nuevo(N_NUM, linea);
    n->valor = valor;
    n->lexema = strdup(lexema);
    n->es_hex = es_hex;
    n->es_const = 1;
    return n;
}

Nodo *nodo_var(char *nombre, int linea) {
    Nodo *n = nodo_nuevo(N_VAR, linea);
    n->nombre = nombre;
    return n;
}

Nodo *nodo_bin(Op op, Nodo *izq, Nodo *der, int linea) {
    Nodo *n = nodo_nuevo(N_BIN, linea);
    n->op = op;
    n->izq = izq;
    n->der = der;
    return n;
}

Nodo *lista_concat(Nodo *a, Nodo *b) {
    if (!a) return b;
    Nodo *p = a;
    while (p->sig) p = p->sig;
    p->sig = b;
    return a;
}

const char *tipo_str(Tipo t) {
    switch (t) {
        case T_S:   return "signed";
        case T_U:   return "unsigned";
        case T_ANY: return "literal 0..127";
        default:    return "error";
    }
}

const char *tipo_corto(Tipo t) {
    switch (t) {
        case T_S: return "s";
        case T_U: return "u";
        default:  return "?";
    }
}

const char *op_str(Op op) {
    switch (op) {
        case OP_SUMA:  return "+";
        case OP_RESTA: return "-";
        case OP_AND:   return "AND";
        case OP_OR:    return "OR";
        default:       return "XOR";
    }
}

const char *rel_str(Rel r) {
    switch (r) {
        case R_EQ: return "==";
        case R_NE: return "!=";
        case R_LT: return "<";
        case R_LE: return "<=";
        case R_GT: return ">";
        default:   return ">=";
    }
}

/* ---------- Impresion del arbol ----------
 * Cada nodo se imprime en su renglon; "prefijo" lleva las lineas verticales
 * de los niveles de arriba, y "ultimo" dice si es el ultimo hijo de su padre. */
static void imprimir_nodo(FILE *f, Nodo *n, const char *prefijo, int ultimo) {
    fprintf(f, "%s%s", prefijo, ultimo ? "`-- " : "+-- ");
    switch (n->clase) {
    case N_DECL: fprintf(f, "DECL %s %s   [linea %d]\n", tipo_str(n->tipo), n->nombre, n->linea); break;
    case N_ASIG: fprintf(f, "ASIG %s   [linea %d]\n", n->nombre, n->linea); break;
    case N_ETIQ: fprintf(f, "ETIQ %s   [linea %d]\n", n->nombre, n->linea); break;
    case N_GOTO: fprintf(f, "GOTO %s   [linea %d]\n", n->nombre, n->linea); break;
    case N_IF:   fprintf(f, "IF %s  -> goto %s   [linea %d]\n", rel_str(n->rel), n->nombre, n->linea); break;
    case N_BIN:  fprintf(f, "%s\n", op_str(n->op)); break;
    case N_VAR:  fprintf(f, "VAR %s\n", n->nombre); break;
    case N_NUM:  fprintf(f, "NUM %s\n", n->lexema); break;
    }
    char nuevo[512];
    snprintf(nuevo, sizeof nuevo, "%s%s", prefijo, ultimo ? "    " : "|   ");
    if (n->izq && n->der) {
        imprimir_nodo(f, n->izq, nuevo, 0);
        imprimir_nodo(f, n->der, nuevo, 1);
    } else if (n->izq) {
        imprimir_nodo(f, n->izq, nuevo, 1);
    }
}

static void imprimir_lista(FILE *f, const char *titulo, Nodo *lista, int ultimo) {
    fprintf(f, "%s%s\n", ultimo ? "`-- " : "+-- ", titulo);
    const char *prefijo = ultimo ? "    " : "|   ";
    for (Nodo *n = lista; n; n = n->sig)
        imprimir_nodo(f, n, prefijo, n->sig == NULL);
}

void imprimir_ast(FILE *f, Nodo *decls, Nodo *sents) {
    fprintf(f, "PROGRAMA\n");
    imprimir_lista(f, "DECLARACIONES", decls, 0);
    imprimir_lista(f, "SENTENCIAS", sents, 1);
}
