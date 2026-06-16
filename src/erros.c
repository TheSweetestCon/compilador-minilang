/**
 * erros.c
 * ---------------------------------------------------------------------------
 * Módulo de tratamento de erros do compilador MiniLang.
 *
 * Três categorias de erros (espelhando as classes Java do enunciado):
 *   - Léxico    : caractere/sequência inválida no fonte.
 *   - Sintático : estrutura gramatical incorreta.
 *   - Semântico : uso incorreto de tipos, variáveis não declaradas, etc.
 *
 * Além disso, avisos (warnings) não interrompem a compilação.
 * ---------------------------------------------------------------------------
 */

#include "compilador.h"
#include <stdarg.h>

#define COR_ERRO    "\033[1;31m"  //vermelho negrito
#define COR_AVISO   "\033[1;33m"  //amarelo negrito
#define COR_RESET   "\033[0m"

void erroLexico(Compilador *c, const char *msg) {
    fprintf(stderr,
            "%sERRO LEXICO%s [linha %d] em '%s': %s\n",
            COR_ERRO, COR_RESET,
            c->linhaAtual, c->nomeArquivo, msg);
    c->numErros++;
    //Erros léxicos não abortam na hora, o léxico continua para mostrar todos os erros de uma vez
}

void erroSintatico(Compilador *c, const char *msg) {
    fprintf(stderr,
            "%sERRO SINTATICO%s [linha %d] em '%s': %s\n",
            COR_ERRO, COR_RESET,
            c->tokenAtual.linha, c->nomeArquivo, msg);
    c->numErros++;
}

void erroSemantico(Compilador *c, const char *msg) {
    fprintf(stderr,
            "%sERRO SEMANTICO%s [linha %d] em '%s': %s\n",
            COR_ERRO, COR_RESET,
            c->tokenAtual.linha, c->nomeArquivo, msg);
    c->numErros++;
}

void aviso(Compilador *c, const char *msg) {
    fprintf(stderr,
            "%sAVISO%s [linha %d] em '%s': %s\n",
            COR_AVISO, COR_RESET,
            c->tokenAtual.linha, c->nomeArquivo, msg);
    c->numAvisos++;
}
