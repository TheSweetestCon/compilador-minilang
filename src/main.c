#include "compilador.h"
#include <string.h>

/*
  main.c
  Compilador MiniLang para Java.
 
  Uso:
    ./compilador <arquivo.ml>
 
  Fluxo:
    1. Inicializa contexto do compilador
    2. Análise Léxica (integrada ao sintático via proximoToken)
    3. Análise Sintática bottom-up (chama o semântico internamente)
    4. Verificação Semântica (tabela de símbolos + pilha semântica)
    5. Geração de código Java
    6. Relatório final
  ---------------------------------------------------------------------------
  gramatica:

    <PROGRAMA>   ::= 'programa' <ID> <BLOCO>

    <BLOCO>      ::= '{' <DECLS> <CMDS> '}'

    <DECLS>      ::= <DECL> <DECLS>
    <DECLS>      ::= ε

    <DECL>       ::= 'var' <TIPO> <ID> ';'
    <DECL>       ::= 'var' <TIPO> <ID> ':=' <EXPR> ';'

    <TIPO>       ::= 'int'
    <TIPO>       ::= 'string'

    <CMDS>       ::= <CMD> <CMDS>
    <CMDS>       ::= ε

    <CMD>        ::= <CMD_ATRIBUICAO>
    <CMD>        ::= <CMD_LEIA>
    <CMD>        ::= <CMD_ESCREVA>
    <CMD>        ::= <CMD_SE>
    <CMD>        ::= <CMD_ENQUANTO>
    <CMD>        ::= <CMD_RETORNE>

    <CMD_ATRIBUICAO> ::= <VARIAVEL> ':=' <EXPR> ';'

    <VARIAVEL>   ::= <ID>

    <CMD_LEIA>   ::= 'leia' '(' <VARIAVEL> ')' ';'

    <CMD_ESCREVA> ::= 'escreva' '(' <EXPR> ')' ';'

    <CMD_SE>     ::= 'se' '(' <EXPR> ')' 'entao' <BLOCO>
    <CMD_SE>     ::= 'se' '(' <EXPR> ')' 'entao' <BLOCO> 'senao' <BLOCO>

    <CMD_ENQUANTO> ::= 'enquanto' '(' <EXPR> ')' 'faca' <BLOCO>

    <CMD_RETORNE> ::= 'retorne' <EXPR> ';'

    <EXPR>       ::= <EXPR> '||' <TERMO_E>
    <EXPR>       ::= <TERMO_E>

    <TERMO_E>    ::= <TERMO_E> '&&' <RELAC>
    <TERMO_E>    ::= <RELAC>

    <RELAC>      ::= <ARIT> <OPREL> <ARIT>
    <RELAC>      ::= <ARIT>

    <OPREL>      ::= '=='
    <OPREL>      ::= '!='
    <OPREL>      ::= '<'
    <OPREL>      ::= '>'
    <OPREL>      ::= '<='
    <OPREL>      ::= '>='

    <ARIT>       ::= <ARIT> '+' <TERMO>
    <ARIT>       ::= <ARIT> '-' <TERMO>
    <ARIT>       ::= <TERMO>

    <TERMO>      ::= <TERMO> '*' <FATOR>
    <TERMO>      ::= <TERMO> '/' <FATOR>
    <TERMO>      ::= <TERMO> '%' <FATOR>
    <TERMO>      ::= <FATOR>

    <FATOR>      ::= <VARIAVEL>
    <FATOR>      ::= <NUM_INT>
    <FATOR>      ::= <LIT_STR>
    <FATOR>      ::= 'verdadeiro'
    <FATOR>      ::= 'falso'
    <FATOR>      ::= '(' <EXPR> ')'
    <FATOR>      ::= '!' <FATOR>

    <ID>         ::= [a-zA-Z_][a-zA-Z0-9_]*

    <NUM_INT>    ::= [0-9]+

    <LIT_STR>    ::= '"' [^"\n]* '"'
 */

//Extrai o nome do programa do caminho do arquivo (sem extensão)
static void extraiNomeBase(const char *caminho, char *base, int maxLen) {
    const char *barra = strrchr(caminho, '/');
    const char *inicio = barra ? barra + 1 : caminho;

    strncpy(base, inicio, maxLen - 1);
    base[maxLen - 1] = '\0';

    // Remove extensão
    char *ponto = strrchr(base, '.');
    if (ponto) *ponto = '\0';

    base[0] = (char)toupper((unsigned char)base[0]);
}

int main(int argc, char *argv[]) {

    if (argc < 2) {
        fprintf(stderr,
                "Uso: %s <arquivo.ml>\n"
                "Exemplo: %s meu_programa.ml\n",
                argv[0], argv[0]);
        return 1;
    }

    //1. Inicia o contexto
    Compilador c;
    memset(&c, 0, sizeof(Compilador));

    printf("============================================\n");
    printf("  Compilador MiniLang  v1.0\n");
    printf("  Arquivo: %s\n", argv[1]);
    printf("============================================\n\n");

    //2. Inicia subsistemas
    inicializaLexico(&c, argv[1]);   //abre o arquivo fonte
    inicializaTabela(&c);            //zera a tabela de símbolos

    //Inicia a pilha semântica
    c.pilhaSem.topo    = NULL;
    c.pilhaSem.tamanho = 0;

    //buffer de código Java
    c.posJava     = 0;
    c.indentacao  = 0;
    c.numErros    = 0;
    c.numAvisos   = 0;

    //3. Análise Sintática (inclui léxico, semântico e geração)
    printf("[1/3] Analise Lexica e Sintatica...\n");
    int resultado = analiseSintatica(&c);

    printf("[2/3] Verificacao Semantica...\n");

#ifdef DEBUG_TABELA
    imprimeTabelaSimbolos(&c);
#endif

    //4. Geração do arquivo Java (só se não tiver erros)
    if (c.numErros == 0) {
        printf("[3/3] Gerando codigo Java...\n");

        char nomeBase[256];
        extraiNomeBase(argv[1], nomeBase, sizeof(nomeBase));
        salvaJava(&c, nomeBase);
    } else {
        printf("[3/3] Geracao de codigo OMITIDA devido a erros.\n");
    }


    //5. Resumo final
    printf("\n============================================\n");
    printf("  Resumo da Compilacao\n");
    printf("  Erros  : %d\n", c.numErros);
    printf("  Avisos : %d\n", c.numAvisos);
    if (c.numErros == 0)
        printf("  Status : SUCESSO\n");
    else
        printf("  Status : FALHOU\n");
    printf("============================================\n");

    //6. Libera os recursos
    if (c.fonte) fclose(c.fonte);

    //Libera nodos restantes na pilha semântica
    while (c.pilhaSem.topo) {
        NodoPilhaSemantica *tmp = c.pilhaSem.topo;
        c.pilhaSem.topo = tmp->proximo;
        free(tmp);
    }

    return resultado;
}
