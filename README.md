# calc8 — Parte 1: análisis léxico, sintáctico y árbol de sintaxis abstracta

Frente del compilador calc8 (miniproyecto de Compiladores, Facultad de Ciencias, UNAM).
González Gutiérrez Antonio Tonatiuh (321195476).

## Compilar y usar

```bash
make                                  # requiere flex, bison y gcc
./calc8 -t ejemplos/error_lexico.c8   # lista de tokens
./calc8 ejemplos/error_lexico.c8      # errores léxicos
./calc8 ejemplos/error_sintactico.c8  # errores sintácticos
```

## Archivos

| Archivo | Qué hace |
|---|---|
| `lexer.l` | análisis léxico (Flex): tokens, comentarios, errores léxicos con línea y columna |
| `parser.y` | análisis sintáctico (Bison): gramática, precedencia, recuperación de errores, construcción del árbol |
| `ast.h`, `ast.c` | nodos del árbol de sintaxis abstracta y sus constructores |
| `main.c`, `Makefile` | integración; aquí se compila con `-DSOLO_PARTE1` (sin semántico ni generación de código) |
| `ejemplos/` | caso de error léxico y caso de error sintáctico, con sus salidas |
| `entrega/parte1.tex`, `entrega/parte1.pdf` | documento de esta parte |

El `main.c` es el mismo del proyecto completo: sin `-DSOLO_PARTE1` incluye también el
análisis semántico, el código de tres direcciones y el 68HC11.
