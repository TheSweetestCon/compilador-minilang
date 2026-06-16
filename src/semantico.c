/**
 * semantico.c
 * ---------------------------------------------------------------------------
 * Analisador SEMÂNTICO do compilador MiniLang.
 *
 * Responsabilidades:
 *   1. Tabela de Símbolos  — declaração, busca e controle de escopos.
 *   2. Verificação de Tipos — compatibilidade em atribuições e operações.
 *   3. Pilha Semântica     — armazena código intermediário e tipos durante
 *                            as reduções do sintático (espelha a estrutura
 *                            Java PilhaSemantica / NodoPilhaSemantica do
 *                            enunciado).
 * ---------------------------------------------------------------------------
 */

#include "compilador.h"
#include <stdlib.h>

//1. Tabela de Símbolos
void inicializaTabela(Compilador *c) {
    c->tabSimb.total       = 0;
    c->tabSimb.escopoAtual = 0;
    memset(c->tabSimb.entradas, 0, sizeof(c->tabSimb.entradas));
}

//Insere uma variável na tabela de símbolos no escopo atual e retorna 1 em caso de sucesso, 0 se já foi declarada no mesmo escopo.
int declaraVariavel(Compilador *c, const char *nome, TipoSemantico tipo) {
    TabelaSimbolos *tab = &c->tabSimb;

    //Verifica se já foi declarada
    for (int i = 0; i < tab->total; i++) {
        if (tab->entradas[i].escopo == tab->escopoAtual &&
            strcmp(tab->entradas[i].nome, nome) == 0) {
            char msg[256];
            snprintf(msg, sizeof(msg),
                     "Variavel '%s' ja declarada neste escopo", nome);
            erroSemantico(c, msg);
            return 0;
        }
    }

    if (tab->total >= MAX_SIMBOLOS) {
        erroSemantico(c, "Tabela de simbolos cheia");
        return 0;
    }

    EntradaTabela *ent  = &tab->entradas[tab->total++];
    strncpy(ent->nome, nome, MAX_LEXEMA - 1);
    ent->tipo          = tipo;
    ent->categoria     = CAT_VAR;
    ent->declarado     = 1;
    ent->inicializado  = 0;
    ent->escopo        = tab->escopoAtual;

    return 1;
}

//Procura o símbolo pelo nome, do escopo atual até o global e preenche *out se encontrado e retorna 1, retorna 0 se não encontrado
int buscaSimbolo(Compilador *c, const char *nome, EntradaTabela *out) {
    TabelaSimbolos *tab = &c->tabSimb;

    //Busca do escopo mais interno para o mais externo (shadowing)
    for (int escopo = tab->escopoAtual; escopo >= 0; escopo--) {
        for (int i = 0; i < tab->total; i++) {
            if (tab->entradas[i].escopo == escopo &&
                strcmp(tab->entradas[i].nome, nome) == 0) {
                if (out) *out = tab->entradas[i];
                return 1;
            }
        }
    }
    return 0;
}

//Marca que uma variável recebeu um valor (usada na atribuição)
void marcaInicializado(Compilador *c, const char *nome) {
    TabelaSimbolos *tab = &c->tabSimb;
    for (int i = 0; i < tab->total; i++) {
        if (strcmp(tab->entradas[i].nome, nome) == 0) {
            tab->entradas[i].inicializado = 1;
            return;
        }
    }
}

//Exibe a tabela de símbolos no console (para debug)
void imprimeTabelaSimbolos(Compilador *c) {
    printf("\n===== TABELA DE SIMBOLOS =====\n");
    printf("%-20s %-10s %-10s %-6s %-5s\n",
           "Nome", "Tipo", "Categoria", "Escopo", "Init");
    printf("%-20s %-10s %-10s %-6s %-5s\n",
           "----", "----", "---------", "------", "----");
    for (int i = 0; i < c->tabSimb.total; i++) {
        EntradaTabela *e = &c->tabSimb.entradas[i];
        const char *tipoStr;
        switch (e->tipo) {
            case TIPO_INT:    tipoStr = "int";    break;
            case TIPO_STRING: tipoStr = "string"; break;
            case TIPO_BOOL:   tipoStr = "bool";   break;
            default:          tipoStr = "?";      break;
        }
        printf("%-20s %-10s %-10s %-6d %-5s\n",
               e->nome,
               tipoStr,
               e->categoria == CAT_VAR ? "var" : "func",
               e->escopo,
               e->inicializado ? "sim" : "nao");
    }
    printf("==============================\n\n");
}

//2. Verificação de Tipos
/*
  Tipos compatíveis:
    int  op int    -> int    (aritmética)
    int  op int    -> bool   (relacional)
    str  +  str    -> string (concatenação)
    bool op bool   -> bool   (lógico)
    outros         -> TIPO_INCOMPAT
*/

TipoSemantico verificaTipos(TipoSemantico t1, TipoSemantico t2, const char *op) {

    //Operações aritméticas
    if (strcmp(op, "+")  == 0 || strcmp(op, "-") == 0 ||
        strcmp(op, "*")  == 0 || strcmp(op, "/") == 0 ||
        strcmp(op, "%")  == 0) {

        if (t1 == TIPO_INT && t2 == TIPO_INT)
            return TIPO_INT;
        //Concatenação de strings com +
        if (t1 == TIPO_STRING && t2 == TIPO_STRING && strcmp(op, "+") == 0)
            return TIPO_STRING;
        if ((t1 == TIPO_STRING || t2 == TIPO_STRING) && strcmp(op, "+") == 0)
            return TIPO_STRING;
        return TIPO_INCOMPAT;
    }

    //Operações relacionais, sempre booleano */
    if (strcmp(op, "==") == 0 || strcmp(op, "!=") == 0 ||
        strcmp(op, "<")  == 0 || strcmp(op, ">")  == 0 ||
        strcmp(op, "<=") == 0 || strcmp(op, ">=") == 0) {
        if (t1 == t2) return TIPO_BOOL;
        if (t1 == TIPO_INT && t2 == TIPO_INT) return TIPO_BOOL;
        return TIPO_INCOMPAT;
    }

    //Operações lógicas
    if (strcmp(op, "&&") == 0 || strcmp(op, "||") == 0) {
        //Aceita bool e int
        if ((t1 == TIPO_BOOL || t1 == TIPO_INT) &&
            (t2 == TIPO_BOOL || t2 == TIPO_INT))
            return TIPO_BOOL;
        return TIPO_INCOMPAT;
    }

    //Atribuição
    if (strcmp(op, "atribuição") == 0) {
        if (t1 == t2)             return t1;
        if (t1 == TIPO_STRING)    return TIPO_STRING;
        return TIPO_INCOMPAT;
    }

    return TIPO_INCOMPAT;
}

//3. Pilha Semântica
//Empilha um nodo com o código intermediário, a regra usada e o tipo
void pushSemantico(Compilador *c, const char *cod, int regra, TipoSemantico tipo) {
    NodoPilhaSemantica *nodo = (NodoPilhaSemantica *)malloc(sizeof(NodoPilhaSemantica));
    if (!nodo) {
        fprintf(stderr, "FATAL: sem memoria para nodo da pilha semantica\n");
        exit(1);
    }
    strncpy(nodo->codigo, cod, MAX_LEXEMA - 1);
    nodo->codigo[MAX_LEXEMA - 1] = '\0';
    nodo->regraQueEmpilhou = regra;
    nodo->tipo             = tipo;
    nodo->proximo          = c->pilhaSem.topo;

    c->pilhaSem.topo = nodo;
    c->pilhaSem.tamanho++;

#ifdef DEBUG_PILHA
    printf("[PILHA] PUSH: '%s' (regra=%d, tipo=%d)\n", cod, regra, tipo);
#endif
}

//Desempilha e retorna o nodo do topo, mas quem chama que precisa liberar a memória com free()
NodoPilhaSemantica *popSemantico(Compilador *c) {
    if (!c->pilhaSem.topo) {
        aviso(c, "Tentativa de pop em pilha semantica vazia");
        return NULL;
    }
    NodoPilhaSemantica *nodo = c->pilhaSem.topo;
    c->pilhaSem.topo = nodo->proximo;
    c->pilhaSem.tamanho--;
    nodo->proximo = NULL;

#ifdef DEBUG_PILHA
    printf("[PILHA] POP: '%s' (regra=%d)\n", nodo->codigo, nodo->regraQueEmpilhou);
#endif
    return nodo;
}

//Imprime o conteúdo da pilha semântica (para debug)
void listarPilha(Compilador *c) {
    printf("\n[=======================]\n");
    NodoPilhaSemantica *atual = c->pilhaSem.topo;
    while (atual) {
        printf("[ %s (regra %d) ]\n", atual->codigo, atual->regraQueEmpilhou);
        atual = atual->proximo;
    }
    printf("[#######################]\n\n");
}
