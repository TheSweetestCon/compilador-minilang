/**
 * gerador.c
 * ---------------------------------------------------------------------------
 * Geração de código Java a partir das ações semânticas do compilador MiniLang.
 *
 * O código Java é construído incrementalmente num buffer de texto (c->codigoJava)
 * durante o parsing. Ao final, o buffer é gravado em um arquivo .java.
 *
 * Design:
 *   - emiteJava()  : printf-like para escrever no buffer interno.
 *   - salvaJava()  : grava o buffer em <nomeClasse>.java.
 * ---------------------------------------------------------------------------
 */

#include "compilador.h"
#include <stdarg.h>

//Acrescenta texto formatado no buffer do código Java gerado, tipo o printf, mas escreve em c->codigoJava
void emiteJava(Compilador *c, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);

    //Espaço restante no buffer
    int restante = MAX_CODIGO - c->posJava - 1;
    if (restante <= 0) {
        fprintf(stderr, "AVISO: buffer de codigo Java cheio — truncando saida\n");
        va_end(args);
        return;
    }

    int escritos = vsnprintf(c->codigoJava + c->posJava, (size_t)restante, fmt, args);
    if (escritos > 0 && escritos < restante)
        c->posJava += escritos;

    va_end(args);
}

//Grava o código Java gerado em um arquivo <nomeClasse>.java. Ex.: salvaJava(c, "MeuPrograma") -> cria MeuPrograma.java
void salvaJava(Compilador *c, const char *nomeClasse) {
    char nomeArq[300];
    snprintf(nomeArq, sizeof(nomeArq), "%s.java", nomeClasse);

    FILE *arq = fopen(nomeArq, "w");
    if (!arq) {
        fprintf(stderr, "ERRO: nao foi possivel criar '%s'\n", nomeArq);
        return;
    }

    fprintf(arq, "%s", c->codigoJava);
    fclose(arq);

    printf("\n[GERADOR] Codigo Java salvo em: %s\n", nomeArq);
}
