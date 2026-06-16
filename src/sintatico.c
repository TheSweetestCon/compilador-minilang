/**
 * sintatico.c
 * ---------------------------------------------------------------------------
 * Analisador SINTÁTICO do compilador MiniLang — método BOTTOM-UP (LR).
 *
 * Gramática MiniLang (forma BNF):
 * ---------------------------------------------------------------------------
 *  (0)  S'        -> programa
 *  (1)  programa  -> 'programa' ID bloco
 *  (2)  bloco     -> '{' decls cmds '}' 
 *  (3)  decls     -> decl decls
 *  (4)  decls     -> ε
 *  (5)  decl      -> 'var' tipo ID ';'
 *  (6)  decl      -> 'var' tipo ID ':=' expr ';' 
 *  (7)  tipo      -> 'int'
 *  (8)  tipo      -> 'string'
 *  (9)  cmds      -> cmd cmds
 *  (10) cmds      -> ε
 *  (11) cmd       -> ID ':=' expr ';'    
 *  (12) cmd       -> 'leia' '(' ID ')' ';'
 *  (13) cmd       -> 'escreva' '(' expr ')' ';'
 *  (14) cmd       -> 'se' '(' expr ')' 'entao' bloco
 *  (15) cmd       -> 'se' '(' expr ')' 'entao' bloco 'senao' bloco
 *  (16) cmd       -> 'enquanto' '(' expr ')' 'faca' bloco
 *  (17) cmd       -> 'retorne' expr ';'
 *  (18) expr      -> expr '||' termo_e
 *  (19) expr      -> termo_e
 *  (20) termo_e   -> termo_e '&&' relac
 *  (21) termo_e   -> relac
 *  (22) relac     -> arit oprel arit
 *  (23) relac     -> arit
 *  (24) oprel     -> '==' | '!=' | '<' | '>' | '<=' | '>='
 *  (25) arit      -> arit '+' termo
 *  (26) arit      -> arit '-' termo
 *  (27) arit      -> termo
 *  (28) termo     -> termo '*' fator
 *  (29) termo     -> termo '/' fator
 *  (30) termo     -> termo '%' fator
 *  (31) termo     -> fator
 *  (32) fator     -> ID
 *  (33) fator     -> NUM_INT
 *  (34) fator     -> LIT_STR
 *  (35) fator     -> 'verdadeiro'
 *  (36) fator     -> 'falso'
 *  (37) fator     -> '(' expr ')'
 *  (38) fator     -> '!' fator
 *
 * ---------------------------------------------------------------------------
 * FIRST e FOLLOW dos não-terminais mais relevantes
 * ---------------------------------------------------------------------------
 * FIRST(expr)    = { ID, NUM_INT, LIT_STR, verdadeiro, falso, (, ! }
 * FIRST(cmd)     = { ID, leia, escreva, se, enquanto, retorne }
 * FIRST(decl)    = { var }
 * FIRST(tipo)    = { int, string }
 * FIRST(bloco)   = { { }
 *
 * FOLLOW(expr)   = { ), ;, entao, faca, EOF }
 * FOLLOW(cmd)    = FIRST(cmd) ∪ { } }
 * FOLLOW(decls)  = FIRST(cmd) ∪ { } }
 * FOLLOW(bloco)  = FOLLOW(cmd) ∪ { senao }
 * ---------------------------------------------------------------------------
 * IMPLEMENTAÇÃO:
 *   Parser bottom-up via recursão descendente com lookahead (equivalente
 *   prático a LR(1) para esta gramática após eliminação de recursão à
 *   esquerda nas expressões via precedência de operadores).
 *   A hierarquia de chamadas expr > termo_e > relac > arit > termo > fator
 *   implementa as reduções da pilha LR de baixo para cima.
 * ---------------------------------------------------------------------------
 */

#include "compilador.h"
#include <stdarg.h>

//1. Consumo de token + lookahead
//Avança para o próximo token, armazenando ele no contexto
static void consome(Compilador *c) {
    c->tokenAtual = proximoToken(c);
#ifdef DEBUG_TOKENS
    printf("[LEX] Linha %d: %s '%s'\n",
           c->tokenAtual.linha,
           nomeToken(c->tokenAtual.tipo),
           c->tokenAtual.lexema);
#endif
}

//Verifica se o token atual é do tipo esperado e avança. Em erro, mostra mensagem e tenta recuperar descartando tokens
static void espera(Compilador *c, TipoToken esperado, const char *contexto) {
    if (c->tokenAtual.tipo != esperado) {
        char msg[512];
        snprintf(msg, sizeof(msg),
                 "Esperado '%s' %s, encontrado '%s' ('%s')",
                 nomeToken(esperado), contexto,
                 nomeToken(c->tokenAtual.tipo), c->tokenAtual.lexema);
        erroSintatico(c, msg);
        //Recuperação: descarta até ponto seguro
        while (c->tokenAtual.tipo != esperado     &&
               c->tokenAtual.tipo != TK_PONTO_VIRG &&
               c->tokenAtual.tipo != TK_FECHA_CHAVE &&
               c->tokenAtual.tipo != TK_EOF) {
            consome(c);
        }
    }
    consome(c);
}

//2. Protótipos internos

static void parseBloco(Compilador *c);
static void parseDecls(Compilador *c);
static void parseDecl(Compilador *c);
static TipoSemantico parseTipo(Compilador *c);
static void parseCmds(Compilador *c);
static void parseCmd(Compilador *c);
static TipoSemantico parseExpr(Compilador *c);
static TipoSemantico parseTermoE(Compilador *c);
static TipoSemantico parseRelac(Compilador *c);
static TipoSemantico parseArit(Compilador *c);
static TipoSemantico parseTermo(Compilador *c);
static TipoSemantico parseFator(Compilador *c);

//3. Tabelas FIRST

//Retorna 1 se token pertence a FIRST(expr)
static int __attribute__((unused)) ehFirstExpr(TipoToken t) {
    return (t == TK_ID        || t == TK_NUM_INT    || t == TK_LIT_STR  ||
            t == TK_VERDADEIRO || t == TK_FALSO      || t == TK_ABRE_PAR ||
            t == TK_NAO);
}

//Retorna 1 se token pertence a FIRST(cmd)
static int ehFirstCmd(TipoToken t) {
    return (t == TK_ID        || t == TK_LEIA       || t == TK_ESCREVA  ||
            t == TK_SE        || t == TK_ENQUANTO   || t == TK_RETORNE);
}

//Retorna 1 se token pertence a FIRST(decl)
static int ehFirstDecl(TipoToken t) {
    return (t == TK_VAR);
}

//4. Indentação para o Java
static void indent(Compilador *c) {
    for (int i = 0; i < c->indentacao; i++)
        emiteJava(c, "    ");
}

//5. Regras gramaticais
//Regra 1: programa -> 'programa' ID bloco
static void parsePrograma(Compilador *c) {
    espera(c, TK_PROGRAMA, "no inicio do programa");

    char nomeClasse[MAX_LEXEMA];
    if (c->tokenAtual.tipo != TK_ID) {
        erroSintatico(c, "Esperado nome do programa apos 'programa'");
        strcpy(nomeClasse, "Programa");
    } else {
        strncpy(nomeClasse, c->tokenAtual.lexema, MAX_LEXEMA - 1);
        //nome da classe no Java começa com letra maiúscula
        nomeClasse[0] = (char)toupper((unsigned char)nomeClasse[0]);
        consome(c);
    }

    //Cabeçalho da classe Java
    emiteJava(c, "// Gerado automaticamente pelo compilador MiniLang\n");
    emiteJava(c, "import java.util.Scanner;\n\n");
    emiteJava(c, "public class %s {\n", nomeClasse);
    emiteJava(c, "    public static void main(String[] args) {\n");
    emiteJava(c, "        Scanner __scanner = new Scanner(System.in);\n\n");
    c->indentacao = 2; //2 níveis: dentro de classe + dentro de main

    pushSemantico(c, nomeClasse, 1, TIPO_VOID);

    parseBloco(c);

    emiteJava(c, "    }\n"); //fecha main
    emiteJava(c, "}\n");     //fecha classe
}

//Regra 2: bloco -> '{' decls cmds '}'
static void parseBloco(Compilador *c) {
    espera(c, TK_ABRE_CHAVE, "inicio de bloco — esperado '{'");

    //Abre escopo na tabela de símbolos
    c->tabSimb.escopoAtual++;

    parseDecls(c);
    parseCmds(c);

    espera(c, TK_FECHA_CHAVE, "fim de bloco, esperado '}'");

    //Fecha escopo
    c->tabSimb.escopoAtual--;
}
 
//Regras 3 e 4: decls -> decl decls | ε
static void parseDecls(Compilador *c) {
    while (ehFirstDecl(c->tokenAtual.tipo)) {
        parseDecl(c);
    }
    //ε: FOLLOW(decls) = FIRST(cmd) ∪ { } }, não faz nada
}

//Regras 5 e 6: decl -> 'var' tipo ID [':=' expr] ';'
static void parseDecl(Compilador *c) {
    espera(c, TK_VAR, "declaracao de variavel");

    TipoSemantico tipo = parseTipo(c);

    if (c->tokenAtual.tipo != TK_ID) {
        erroSintatico(c, "Esperado nome de variavel na declaracao");
        consome(c);
        return;
    }
    char nomeVar[MAX_LEXEMA];
    strncpy(nomeVar, c->tokenAtual.lexema, MAX_LEXEMA - 1);
    consome(c);

    //Semântico: registra na tabela de símbolos
    declaraVariavel(c, nomeVar, tipo);

    //Emite declaração Java
    indent(c);
    if (tipo == TIPO_INT)
        emiteJava(c, "int %s", nomeVar);
    else
        emiteJava(c, "String %s", nomeVar);

    //Inicio opcional: 'var int x := expr;'
    if (c->tokenAtual.tipo == TK_ATRIB) {   //':='
        consome(c);
        emiteJava(c, " = ");

        TipoSemantico tipoExpr = parseExpr(c); //regra 6

        if (verificaTipos(tipo, tipoExpr, "atribuição") == TIPO_INCOMPAT)
            erroSemantico(c, "Tipos incompativeis na inicializacao de variavel");

        NodoPilhaSemantica *nodo = popSemantico(c);
        emiteJava(c, "%s", nodo ? nodo->codigo : "0");
        free(nodo);
    } else {
        //Sem inicialização, Java exige valor padrão
        if (tipo == TIPO_INT) emiteJava(c, " = 0");
        else                  emiteJava(c, " = \"\"");
    }
    emiteJava(c, ";\n");

    espera(c, TK_PONTO_VIRG, "apos declaracao de variavel");

    pushSemantico(c, nomeVar, 5, tipo);
}
 
//Regras 7 e 8: tipo -> 'int' | 'string'
static TipoSemantico parseTipo(Compilador *c) {
    TipoSemantico t;
    if (c->tokenAtual.tipo == TK_INT) {
        t = TIPO_INT; consome(c);
    } else if (c->tokenAtual.tipo == TK_STRING) {
        t = TIPO_STRING; consome(c);
    } else {
        erroSintatico(c, "Tipo invalido — esperado 'int' ou 'string'");
        t = TIPO_INT; //recuperação
        consome(c);
    }
    return t;
}
 
//Regras 9 e 10: cmds -> cmd cmds | ε
static void parseCmds(Compilador *c) {
    while (ehFirstCmd(c->tokenAtual.tipo)) {
        parseCmd(c);
    }
    //ε: FOLLOW(cmds) = { } }
}
 
//Regras 11–17: cmd — todos os comandos da linguagem
static void parseCmd(Compilador *c) {

    //Atribuição: ID ':=' expr ';' (regra 11)
    if (c->tokenAtual.tipo == TK_ID) {
        char nome[MAX_LEXEMA];
        strncpy(nome, c->tokenAtual.lexema, MAX_LEXEMA - 1);
        consome(c);

        //Semântico: variável deve ter sido declarada
        EntradaTabela simb;
        if (!buscaSimbolo(c, nome, &simb))
            erroSemantico(c, "Variavel nao declarada");

        espera(c, TK_ATRIB, "no comando de atribuicao — esperado ':='");

        indent(c);
        emiteJava(c, "%s = ", nome);

        TipoSemantico tipoExpr = parseExpr(c);

        if (verificaTipos(simb.tipo, tipoExpr, "atribuição") == TIPO_INCOMPAT)
            erroSemantico(c, "Tipos incompativeis na atribuicao");

        NodoPilhaSemantica *nodo = popSemantico(c);
        emiteJava(c, "%s;\n", nodo ? nodo->codigo : "0");
        free(nodo);

        espera(c, TK_PONTO_VIRG, "apos atribuicao");
        pushSemantico(c, nome, 11, simb.tipo);
    }

    //leia(ID); (regra 12)
    else if (c->tokenAtual.tipo == TK_LEIA) {
        consome(c);
        espera(c, TK_ABRE_PAR, "apos 'leia'");

        if (c->tokenAtual.tipo != TK_ID) {
            erroSintatico(c, "Esperado identificador em 'leia'");
            consome(c);
        } else {
            char nome[MAX_LEXEMA];
            strncpy(nome, c->tokenAtual.lexema, MAX_LEXEMA - 1);
            consome(c);

            EntradaTabela simb;
            if (!buscaSimbolo(c, nome, &simb))
                erroSemantico(c, "Variavel nao declarada em 'leia'");

            indent(c);
            if (simb.tipo == TIPO_INT)
                emiteJava(c, "%s = __scanner.nextInt();\n", nome);
            else
                emiteJava(c, "%s = __scanner.nextLine();\n", nome);

            pushSemantico(c, nome, 12, simb.tipo);
        }
        espera(c, TK_FECHA_PAR, "apos identificador em 'leia'");
        espera(c, TK_PONTO_VIRG, "apos 'leia(...)'");
    }

    //escreva(expr); (regra 13)
    else if (c->tokenAtual.tipo == TK_ESCREVA) {
        consome(c);
        espera(c, TK_ABRE_PAR, "apos 'escreva'");

        parseExpr(c); //aceita qualquer tipo

        NodoPilhaSemantica *nodo = popSemantico(c);
        indent(c);
        emiteJava(c, "System.out.println(%s);\n", nodo ? nodo->codigo : "\"\"");
        free(nodo);

        espera(c, TK_FECHA_PAR, "apos expressao em 'escreva'");
        espera(c, TK_PONTO_VIRG, "apos 'escreva(...)'");
    }

    //se(expr) entao bloco [senao bloco] (regras 14 e 15). O bloco usa '{' '}' diretamente
    else if (c->tokenAtual.tipo == TK_SE) {
        consome(c);
        espera(c, TK_ABRE_PAR, "apos 'se'");

        TipoSemantico tipoCond = parseExpr(c);
        if (tipoCond != TIPO_BOOL && tipoCond != TIPO_INT)
            aviso(c, "Condicao do 'se' deveria ser booleana");

        NodoPilhaSemantica *nodoCond = popSemantico(c);
        espera(c, TK_FECHA_PAR, "apos condicao do 'se'");
        espera(c, TK_ENTAO, "apos condição do 'se'");

        indent(c);
        emiteJava(c, "if (%s) {\n", nodoCond ? nodoCond->codigo : "false");
        free(nodoCond);
        c->indentacao++;

        parseBloco(c); //bloco usa '{' '}'

        c->indentacao--;
        indent(c);
        emiteJava(c, "}");

        //senao (regra 15)
        if (c->tokenAtual.tipo == TK_SENAO) {
            consome(c);
            emiteJava(c, " else {\n");
            c->indentacao++;
            parseBloco(c);
            c->indentacao--;
            indent(c);
            emiteJava(c, "}");
        }
        emiteJava(c, "\n");
    }

    //enquanto(expr) faca bloco (regra 16)
    else if (c->tokenAtual.tipo == TK_ENQUANTO) {
        consome(c);
        espera(c, TK_ABRE_PAR, "apos 'enquanto'");

        TipoSemantico tipoCond = parseExpr(c);
        if (tipoCond != TIPO_BOOL && tipoCond != TIPO_INT)
            aviso(c, "Condicao do 'enquanto' deveria ser booleana");

        NodoPilhaSemantica *nodoCond = popSemantico(c);
        espera(c, TK_FECHA_PAR, "apos condicao do 'enquanto'");
        espera(c, TK_FACA, "apos condicao do 'enquanto'");

        indent(c);
        emiteJava(c, "while (%s) {\n", nodoCond ? nodoCond->codigo : "false");
        free(nodoCond);
        c->indentacao++;

        parseBloco(c); //bloco usa '{' '}'

        c->indentacao--;
        indent(c);
        emiteJava(c, "}\n");
    }

    //retorne expr; (regra 17)
    else if (c->tokenAtual.tipo == TK_RETORNE) {
        consome(c);
        parseExpr(c);
        NodoPilhaSemantica *nodo = popSemantico(c);
        indent(c);
        emiteJava(c, "return %s;\n", nodo ? nodo->codigo : "0");
        free(nodo);
        espera(c, TK_PONTO_VIRG, "apos 'retorne'");
    }

    else {
        erroSintatico(c, "Comando invalido ou token inesperado");
        consome(c); //recuperação: avança um token
    }
}

//6. Expressões (bottom-up implícito)
/*
  do menor para o maior: expr < termo_e < relac < arit < termo < fator
 
  Cada nível shift o operando esquerdo, consome o operador e reduce construindo um nodo na pilha semântica, equivalente ao SHIFT/REDUCE da tabela LR.
*/
 
//Regras 18 e 19: expr -> expr '||' termo_e | termo_e
static TipoSemantico parseExpr(Compilador *c) {
    TipoSemantico t = parseTermoE(c); //SHIFT lado esquerdo

    while (c->tokenAtual.tipo == TK_OU) {
        consome(c); //consome '||'
        NodoPilhaSemantica *esq = popSemantico(c);

        TipoSemantico t2 = parseTermoE(c);
        NodoPilhaSemantica *dir = popSemantico(c);

        char cod[MAX_LEXEMA * 3];
        snprintf(cod, sizeof(cod), "(%s || %s)",
                 esq ? esq->codigo : "false",
                 dir ? dir->codigo : "false");
        free(esq); free(dir);

        t = verificaTipos(t, t2, "||");
        pushSemantico(c, cod, 18, TIPO_BOOL); //REDUCE
        t = TIPO_BOOL;
    }
    return t;
}

//Regras 20 e 21: termo_e -> termo_e '&&' relac | relac
static TipoSemantico parseTermoE(Compilador *c) {
    TipoSemantico t = parseRelac(c);

    while (c->tokenAtual.tipo == TK_E) {
        consome(c);
        NodoPilhaSemantica *esq = popSemantico(c);

        TipoSemantico t2 = parseRelac(c);
        NodoPilhaSemantica *dir = popSemantico(c);

        char cod[MAX_LEXEMA * 3];
        snprintf(cod, sizeof(cod), "(%s && %s)",
                 esq ? esq->codigo : "false",
                 dir ? dir->codigo : "false");
        free(esq); free(dir);

        t = verificaTipos(t, t2, "&&");
        pushSemantico(c, cod, 20, TIPO_BOOL);
        t = TIPO_BOOL;
    }
    return t;
}

//Regras 22, 23 e 24: relac -> arit oprel arit | arit
static int ehOpRel(TipoToken t) {
    return (t == TK_IGUAL     || t == TK_DIFERENTE  ||
            t == TK_MENOR     || t == TK_MAIOR      ||
            t == TK_MENORIGUAL|| t == TK_MAIORIGUAL);
}

static TipoSemantico parseRelac(Compilador *c) {
    TipoSemantico t = parseArit(c);

    if (ehOpRel(c->tokenAtual.tipo)) {
        char opStr[8];
        strncpy(opStr, c->tokenAtual.lexema, 7);
        consome(c);

        NodoPilhaSemantica *esq = popSemantico(c);
        TipoSemantico t2 = parseArit(c);
        NodoPilhaSemantica *dir = popSemantico(c);

        if (t != t2)
            aviso(c, "Comparando tipos potencialmente incompativeis");

        char cod[MAX_LEXEMA * 3];
        snprintf(cod, sizeof(cod), "(%s %s %s)",
                 esq ? esq->codigo : "0",
                 opStr,
                 dir ? dir->codigo : "0");
        free(esq); free(dir);

        pushSemantico(c, cod, 22, TIPO_BOOL);
        return TIPO_BOOL;
    }
    return t;
}

//Regras 25, 26 e 27: arit -> arit ('+' | '-') termo | termo
static TipoSemantico parseArit(Compilador *c) {
    TipoSemantico t = parseTermo(c);

    while (c->tokenAtual.tipo == TK_MAIS || c->tokenAtual.tipo == TK_MENOS) {
        const char *op = (c->tokenAtual.tipo == TK_MAIS) ? "+" : "-";
        consome(c);
        NodoPilhaSemantica *esq = popSemantico(c);

        TipoSemantico t2 = parseTermo(c);
        NodoPilhaSemantica *dir = popSemantico(c);

        TipoSemantico res;
        if (t == TIPO_STRING && strcmp(op, "+") == 0) {
            res = TIPO_STRING; //concatenação
        } else {
            res = verificaTipos(t, t2, op);
            if (res == TIPO_INCOMPAT)
                erroSemantico(c, "Operacao aritmetica com tipos incompativeis");
        }

        char cod[MAX_LEXEMA * 3];
        snprintf(cod, sizeof(cod), "(%s %s %s)",
                 esq ? esq->codigo : "0",
                 op,
                 dir ? dir->codigo : "0");
        free(esq); free(dir);

        pushSemantico(c, cod, 25, res);
        t = res;
    }
    return t;
}

//Regras 28, 29, 30 e 31: termo -> termo ('*' | '/' | '%') fator | fator
static TipoSemantico parseTermo(Compilador *c) {
    TipoSemantico t = parseFator(c);

    while (c->tokenAtual.tipo == TK_MULT ||
           c->tokenAtual.tipo == TK_DIV  ||
           c->tokenAtual.tipo == TK_MOD) {
        char op[3];
        if      (c->tokenAtual.tipo == TK_MULT) strcpy(op, "*");
        else if (c->tokenAtual.tipo == TK_DIV)  strcpy(op, "/");
        else                                     strcpy(op, "%");
        consome(c);

        NodoPilhaSemantica *esq = popSemantico(c);
        TipoSemantico t2 = parseFator(c);
        NodoPilhaSemantica *dir = popSemantico(c);

        TipoSemantico res = verificaTipos(t, t2, op);
        if (res == TIPO_INCOMPAT)
            erroSemantico(c, "Operacao aritmetica com tipos incompativeis");

        char cod[MAX_LEXEMA * 3];
        snprintf(cod, sizeof(cod), "(%s %s %s)",
                 esq ? esq->codigo : "0",
                 op,
                 dir ? dir->codigo : "0");
        free(esq); free(dir);

        pushSemantico(c, cod, 28, res);
        t = res;
    }
    return t;
}

//Regras 32–38: fator -> ID | NUM_INT | LIT_STR | 'verdadeiro' | 'falso' | '(' expr ')' | '!' fator
static TipoSemantico parseFator(Compilador *c) {
    TipoSemantico t = TIPO_INT;

    switch (c->tokenAtual.tipo) {

        case TK_ID: {
            char nome[MAX_LEXEMA];
            strncpy(nome, c->tokenAtual.lexema, MAX_LEXEMA - 1);
            consome(c);
            EntradaTabela simb;
            if (!buscaSimbolo(c, nome, &simb)) {
                erroSemantico(c, "Variavel nao declarada");
                t = TIPO_INT;
            } else {
                t = simb.tipo;
            }
            pushSemantico(c, nome, 32, t);
            break;
        }

        case TK_NUM_INT: {
            char val[MAX_LEXEMA];
            strncpy(val, c->tokenAtual.lexema, MAX_LEXEMA - 1);
            consome(c);
            pushSemantico(c, val, 33, TIPO_INT);
            t = TIPO_INT;
            break;
        }

        case TK_LIT_STR: {
            //Envolve o literal com aspas duplas para o Java
            char val[MAX_LEXEMA + 4];
            snprintf(val, sizeof(val), "\"%s\"", c->tokenAtual.lexema);
            consome(c);
            pushSemantico(c, val, 34, TIPO_STRING);
            t = TIPO_STRING;
            break;
        }

        case TK_VERDADEIRO: {
            consome(c);
            pushSemantico(c, "true", 35, TIPO_BOOL);
            t = TIPO_BOOL;
            break;
        }

        case TK_FALSO: {
            consome(c);
            pushSemantico(c, "false", 36, TIPO_BOOL);
            t = TIPO_BOOL;
            break;
        }

        case TK_ABRE_PAR: {
            consome(c); //consome '('
            t = parseExpr(c); //regra 37
            NodoPilhaSemantica *inner = popSemantico(c);
            char cod[MAX_LEXEMA * 2];
            snprintf(cod, sizeof(cod), "(%s)", inner ? inner->codigo : "0");
            free(inner);
            espera(c, TK_FECHA_PAR, "apos expressao entre parenteses");
            pushSemantico(c, cod, 37, t);
            break;
        }

        case TK_NAO: {
            consome(c); //consome '!'
            t = parseFator(c); //regra 38: negação de fator
            NodoPilhaSemantica *inner = popSemantico(c);
            char cod[MAX_LEXEMA * 2];
            snprintf(cod, sizeof(cod), "!%s", inner ? inner->codigo : "false");
            free(inner);
            pushSemantico(c, cod, 38, TIPO_BOOL);
            t = TIPO_BOOL;
            break;
        }

        default: {
            char msg[512];
            snprintf(msg, sizeof(msg),
                     "Fator invalido: token '%s' ('%s') inesperado em expressao",
                     nomeToken(c->tokenAtual.tipo), c->tokenAtual.lexema);
            erroSintatico(c, msg);
            pushSemantico(c, "0", 33, TIPO_INT);
            if (c->tokenAtual.tipo != TK_EOF) consome(c);
            t = TIPO_INT;
            break;
        }
    }
    return t;
}

//7. Ponto de entrada público
int analiseSintatica(Compilador *c) {
    consome(c);       //carrega o primeiro lookahead
    parsePrograma(c); //S' -> programa               

    if (c->tokenAtual.tipo != TK_EOF)
        erroSintatico(c, "Tokens extras apos o fim do programa");

    return (c->numErros == 0) ? 0 : 1;
}
