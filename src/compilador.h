/**
 * compilador.h
 * ---------------------------------------------------------------------------
 * Cabeçalho principal do compilador MiniLang -> Java.
 *
 * MiniLang é uma linguagem imperativa simples com:
 *   - Tipos: int, string
 *   - Comandos: var (decl), leia, escreva, se/senao, enquanto
 *   - Atribuição: :=  (estilo PL/SQL)
 *   - Blocos delimitados por { }  (como Java/C — sem inicio/fim)
 *   - Expressões aritméticas e relacionais
 *
 * Estrutura do compilador:
 *   Léxico  -> Tokens
 *   Sintático (bottom-up LR(1) via tabela)
 *   Semântico (pilha semântica + tabela de símbolos)
 *   Geração de código -> Java
 * ---------------------------------------------------------------------------
 */

#ifndef COMPILADOR_H
#define COMPILADOR_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_LEXEMA      256   //tamanho máximo de um lexema
#define MAX_SIMBOLOS    256   //entradas na tabela de símbolos
#define MAX_PILHA       512   //profundidade máxima da pilha sintática
#define MAX_CODIGO     8192   //buffer do código Java gerado

/* =========================================================================
 * TOKENS  (análise léxica)
 * =========================================================================
 * Convenção: palavras-reservadas têm valor < 100,
 *            operadores/pontuação de 100 a 199,
 *            terminais genéricos de 200 em diante.
 * ========================================================================= */

typedef enum {
    //Palavras reservadas
    TK_PROGRAMA  = 1,   //programa
    TK_INT       = 4,   // int
    TK_STRING    = 5,   //string
    TK_LEIA      = 6,   //leia
    TK_ESCREVA   = 7,   //escreva
    TK_SE        = 8,   //se
    TK_ENTAO     = 9,   //entao
    TK_SENAO     = 10,  //senao
    TK_ENQUANTO  = 11,  //enquanto
    TK_FACA      = 12,  //faca
    TK_VERDADEIRO= 13,  //verdadeiro
    TK_FALSO     = 14,  //falso
    TK_VAR       = 15,  //var (bloco de decl)
    TK_FUNCAO    = 16,  //funcao
    TK_RETORNE   = 17,  //retorne

    //Operadores aritméticos
    TK_MAIS      = 100, // +
    TK_MENOS     = 101, // -
    TK_MULT      = 102, // *
    TK_DIV       = 103, // /
    TK_MOD       = 104, // %

    //Operadores relacionais
    TK_IGUAL     = 110, // ==
    TK_DIFERENTE = 111, // !=
    TK_MENOR     = 112, // < 
    TK_MAIOR     = 113, // > 
    TK_MENORIGUAL= 114, // <=
    TK_MAIORIGUAL= 115, // >=

    //Operadores lógicos
    TK_E         = 120, // &&
    TK_OU        = 121, // ||
    TK_NAO       = 122, // ! 

    //Atribuição
    TK_ATRIB     = 130, // :=

    //Pontuação
    TK_ABRE_PAR  = 140, // (
    TK_FECHA_PAR = 141, // )
    TK_ABRE_CHAVE= 142, // { - abre bloco
    TK_FECHA_CHAVE=143, // } - fecha bloco
    TK_PONTO_VIRG= 144, // ;
    TK_VIRGULA   = 145, // ,
    TK_DOIS_PONT = 146, // :

    //Terminais genéricos
    TK_ID        = 200, //identificador
    TK_NUM_INT   = 201, //literal inteiro
    TK_LIT_STR   = 202, //literal string "..."

    //Controle
    TK_EOF       = 300, //fim de arquivo
    TK_ERRO      = 301  //token inválido
} TipoToken;

//TIPOS SEMÂNTICOS
typedef enum {
    TIPO_INT = 0,
    TIPO_STRING,
    TIPO_BOOL,
    TIPO_VOID,
    TIPO_INCOMPAT   //resultado de operação incompatível
} TipoSemantico;

//TOKEN
typedef struct {
    TipoToken    tipo;
    char         lexema[MAX_LEXEMA];
    int          linha;   //linha no fonte (para mensagem de erro)
    TipoSemantico tipoSem; //preenchido pelo semântico
} Token;

 //TABELA DE SÍMBOLOS
typedef enum {
    CAT_VAR  = 0,
    CAT_FUNC
} CategoriaSimb;

typedef struct {
    char          nome[MAX_LEXEMA];
    TipoSemantico tipo;
    CategoriaSimb categoria;
    int           declarado;    //1 = declarado; 0 = não declarado
    int           inicializado; //1 = já recebeu valor           
    int           escopo;       //0 = global, maior que 0 = nível de bloco
} EntradaTabela;

typedef struct {
    EntradaTabela entradas[MAX_SIMBOLOS];
    int           total;
    int           escopoAtual;
} TabelaSimbolos;

//NÓ DA PILHA SEMÂNTICA
typedef struct NodoPilhaSemantica {
    char  codigo[MAX_LEXEMA];   //lexema / código intermediário
    int   regraQueEmpilhou;     //número da produção usada     
    TipoSemantico tipo;         //tipo semântico associado     
    struct NodoPilhaSemantica *proximo;
} NodoPilhaSemantica;

typedef struct {
    NodoPilhaSemantica *topo;
    int                 tamanho;
} PilhaSemantica;

//CONTEXTO GLOBAL DO COMPILADOR
typedef struct {
    FILE          *fonte;           //arquivo .ml sendo compilado
    char           nomeArquivo[256];
    int            linhaAtual;

    Token          tokenAtual;      //lookahead

    TabelaSimbolos tabSimb;
    PilhaSemantica pilhaSem;

    char           codigoJava[MAX_CODIGO]; //buffer de saída
    int            posJava;                //posição de escrita

    int            numErros;
    int            numAvisos;

    int            indentacao;      //nível de indentação no Java
} Compilador;

//PROTÓTIPOS
//lexico.c
void  inicializaLexico(Compilador *c, const char *arquivo);
Token proximoToken(Compilador *c);
const char *nomeToken(TipoToken t);

//sintatico.c
int   analiseSintatica(Compilador *c);

//semantico.c
void         inicializaTabela(Compilador *c);
int          declaraVariavel(Compilador *c, const char *nome, TipoSemantico tipo);
int          buscaSimbolo(Compilador *c, const char *nome, EntradaTabela *out);
TipoSemantico verificaTipos(TipoSemantico t1, TipoSemantico t2, const char *op);
void         pushSemantico(Compilador *c, const char *cod, int regra, TipoSemantico tipo);
NodoPilhaSemantica *popSemantico(Compilador *c);
void         listarPilha(Compilador *c);
void         imprimeTabelaSimbolos(Compilador *c);

//gerador.c
void emiteJava(Compilador *c, const char *fmt, ...);
void salvaJava(Compilador *c, const char *nomeClasse);

//erros.c
void erroLexico(Compilador *c, const char *msg);
void erroSintatico(Compilador *c, const char *msg);
void erroSemantico(Compilador *c, const char *msg);
void aviso(Compilador *c, const char *msg);

#endif
