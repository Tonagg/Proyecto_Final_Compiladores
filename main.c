/* main.c - Driver del compilador Calc8
 *
 * Uso:  ./calc8 programa.c8          compila: muestra tabla de simbolos, TAC y 68HC11
 *       ./calc8 -t programa.c8       solo muestra los tokens (analisis lexico)
 *       ./calc8 -a programa.c8       lexico + sintactico y muestra el arbol de sintaxis abstracta
 *
 * Compilado con -DSOLO_PARTE1 solo incluye el frente del compilador (lexico
 * y sintactico): reporta los errores o dice que el programa es correcto.
 *
 * Si hay errores lexicos, sintacticos o semanticos, los reporta todos y NO
 * genera codigo. Si compila, escribe programa.tac y programa.asm.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "parser.tab.h"
#ifndef SOLO_PARTE1
#include "sem.h"
#include "tac.h"
void generar_hc11(FILE *f);
#endif

extern FILE *yyin;
extern char *yytext;
extern int   yylineno;
extern int   errores_lex;
extern int   errores_sin;
extern Nodo *prog_decls, *prog_sents;
int yyparse(void);
int yylex(void);

static const char *nombre_token(int t) {
    switch (t) {
        case SIGNED: return "SIGNED";   case UNSIGNED: return "UNSIGNED";
        case IF:     return "IF";       case GOTO:     return "GOTO";
        case AND:    return "AND";      case OR:       return "OR";
        case XOR:    return "XOR";      case REL:      return "OP_REL";
        case ID:     return "ID";       case DEC:      return "NUM_DEC";
        case HEX:    return "NUM_HEX";
        case '=':    return "ASIGNA";   case '+':      return "MAS";
        case '-':    return "MENOS";    case ';':      return "PUNTO_COMA";
        case ':':    return "DOS_PUNTOS"; case ',':    return "COMA";
        case '(':    return "PAR_ABRE"; case ')':      return "PAR_CIERRA";
        default:     return "?";
    }
}

#ifndef SOLO_PARTE1
static void escribir(const char *base, const char *ext, int tac) {
    char ruta[512];
    snprintf(ruta, sizeof ruta, "%s%s", base, ext);
    FILE *f = fopen(ruta, "w");
    if (!f) { perror(ruta); return; }
    if (tac) imprimir_tac(f); else generar_hc11(f);
    fclose(f);
    printf("(escrito en %s)\n", ruta);
}
#endif

int main(int argc, char **argv) {
    setvbuf(stdout, NULL, _IONBF, 0);   /* que la salida no se desordene con los errores */
    int solo_tokens = 0, ver_arbol = 0;
    const char *archivo = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-t") == 0) solo_tokens = 1;
        else if (strcmp(argv[i], "-a") == 0) ver_arbol = 1;
        else archivo = argv[i];
    }
    if (!archivo) {
        fprintf(stderr, "uso: %s [-t | -a] programa.c8\n", argv[0]);
        return 2;
    }
    yyin = fopen(archivo, "r");
    if (!yyin) { perror(archivo); return 2; }

    if (solo_tokens) {
        int t;
        printf("%-6s %-12s %s\n", "linea", "token", "lexema");
        while ((t = yylex()) != 0)
            printf("%-6d %-12s %s\n", yylineno, nombre_token(t), yytext);
        printf("\nErrores lexicos: %d\n", errores_lex);
        return errores_lex ? 1 : 0;
    }

    /* Fases 1 y 2: lexico + sintactico (Flex alimenta a Bison) */
    yyparse();
    if (errores_lex || errores_sin) {
        fprintf(stderr, "\nCompilacion detenida: %d error(es) lexico(s), %d error(es) sintactico(s). "
                        "No se genera codigo.\n", errores_lex, errores_sin);
        return 1;
    }
    printf("== Analisis lexico y sintactico: correcto ==\n\n");

    if (ver_arbol) {
        printf("== Arbol de sintaxis abstracta ==\n");
        imprimir_ast(stdout, prog_decls, prog_sents);
        return 0;
    }

#ifndef SOLO_PARTE1

    /* Fase 3: semantico */
    semantico(prog_decls, prog_sents);
    if (errores_sem) {
        fprintf(stderr, "\nCompilacion detenida: %d error(es) semantico(s). No se genera codigo.\n",
                errores_sem);
        return 1;
    }
    printf("== Analisis semantico: correcto ==\n");
    imprimir_tablas(stdout);

    /* Fase 4: codigo de tres direcciones */
    generar_tac(prog_decls, prog_sents);
    printf("\n== Codigo de tres direcciones ==\n");
    imprimir_tac(stdout);

    /* Fase 5 (extra): ensamblador 68HC11 */
    printf("\n== Ensamblador Motorola 68HC11 ==\n");
    generar_hc11(stdout);

    char base[480];
    snprintf(base, sizeof base, "%s", archivo);
    char *punto = strrchr(base, '.');
    if (punto && !strchr(punto, '/')) *punto = '\0';
    printf("\n");
    escribir(base, ".tac", 1);
    escribir(base, ".asm", 0);
#endif
    return 0;
}
