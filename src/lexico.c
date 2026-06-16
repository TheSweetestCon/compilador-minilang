/**
 * lexico.c
 * ---------------------------------------------------------------------------
 * Analisador LÉXICO do compilador MiniLang.
 *
 * Responsável por:
 *   1. Ler caracteres do arquivo-fonte.
 *   2. Ignorar espaços, tabulações, newlines e comentários (//).
 *   3. Reconhecer e devolver o próximo Token ao analisador sintático.
 *
 * Autômato implementado como máquina de estados explícita (switch/case).
 * Cada chamada a proximoToken() consome exatamente um lexema da entrada.
 *
 * FIRST e FOLLOW (usados pelo sintático — documentados aqui como referência)
 * --------------------------------------------------------------------------
 * FIRST(programa)  = { programa }
 * FIRST(decl)      = { var }
 * FIRST(cmd)       = { ID, leia, escreva, se, enquanto, retorne }
 * FIRST(bloco)     = { { }
 * FIRST(expr)      = { ID, NUM_INT, LIT_STR, verdadeiro, falso, (, ! }
 * FIRST(fator)     = { ID, NUM_INT, LIT_STR, verdadeiro, falso, ( }
 *
 * FOLLOW(programa) = { $ }
 * FOLLOW(decls)    = { FIRST(cmd) ∪ { } }
 * FOLLOW(cmds)     = { } }
 * FOLLOW(expr)     = { ;, ), entao, faca }
 * ---------------------------------------------------------------------------
 */

#include "compilador.h"

//Tabela de palavras reservadas

typedef struct {
    const char *palavra;
    TipoToken   token;
} PalavraReservada;

static PalavraReservada reservadas[] = {
    { "programa",   TK_PROGRAMA   },
    { "int",        TK_INT        },
    { "string",     TK_STRING     },
    { "leia",       TK_LEIA       },
    { "escreva",    TK_ESCREVA    },
    { "se",         TK_SE         },
    { "entao",      TK_ENTAO      },
    { "senao",      TK_SENAO      },
    { "enquanto",   TK_ENQUANTO   },
    { "faca",       TK_FACA       },
    { "verdadeiro", TK_VERDADEIRO },
    { "falso",      TK_FALSO      },
    { "var",        TK_VAR        },
    { "funcao",     TK_FUNCAO     },
    { "retorne",    TK_RETORNE    },
    { NULL, 0 }
};

//Avança um caractere no arquivo e atualiza a linha
static int proximoChar(Compilador *c) {
    int ch = fgetc(c->fonte);
    if (ch == '\n') c->linhaAtual++;
    return ch;
}

// Devolve um caractere para o buffer (no máximo 1)
static void devolveChar(Compilador *c, int ch) {
    if (ch != EOF) ungetc(ch, c->fonte);
}

//Pesquisa se o lexema é palavra reservada e depois devolve o token ou TK_ID
static TipoToken verificaReservada(const char *lex) {
    for (int i = 0; reservadas[i].palavra != NULL; i++) {
        if (strcmp(lex, reservadas[i].palavra) == 0)
            return reservadas[i].token;
    }
    return TK_ID;
}

//Preenche e devolve um token com os campos básicos
static Token makeToken(TipoToken tipo, const char *lex, int linha) {
    Token t;
    t.tipo = tipo;
    t.linha = linha;
    t.tipoSem = TIPO_VOID;
    strncpy(t.lexema, lex, MAX_LEXEMA - 1);
    t.lexema[MAX_LEXEMA - 1] = '\0';
    return t;
}

void inicializaLexico(Compilador *c, const char *arquivo) {
    c->fonte = fopen(arquivo, "r");
    if (!c->fonte) {
        fprintf(stderr, "ERRO: nao foi possivel abrir '%s'\n", arquivo);
        exit(1);
    }
    strncpy(c->nomeArquivo, arquivo, 255);
    c->linhaAtual = 1;
}

Token proximoToken(Compilador *c) {

    int  ch;
    char lex[MAX_LEXEMA];
    int  pos;

inicio_scan:
    //Ignora espaços em branco
    while ((ch = proximoChar(c)) != EOF && isspace(ch))
        ;

    if (ch == EOF)
        return makeToken(TK_EOF, "EOF", c->linhaAtual);

     //Comentários
    if (ch == '/') {
        int prox = proximoChar(c);

        //Comentário de linha: (//) até (\n) (*/)
        if (prox == '/') {
            while ((ch = proximoChar(c)) != EOF && ch != '\n')
                ;
            goto inicio_scan;
        }

        //Comentario de varias linhas (*/)
        if (prox == '*') {
            int prev = 0;
            while ((ch = proximoChar(c)) != EOF) {
                if (prev == '*' && ch == '/') break;
                prev = ch;
            }
            goto inicio_scan;
        }

        //Operador de divisao (/) mesmo
        devolveChar(c, prox);
        return makeToken(TK_DIV, "/", c->linhaAtual);
    }

    int linhaToken = c->linhaAtual; //guarda linha onde começa o token

    //Identificadores e palavras reservadas
    if (isalpha(ch) || ch == '_') {
        pos = 0;
        lex[pos++] = (char)ch;
        while ((ch = proximoChar(c)) != EOF && (isalnum(ch) || ch == '_'))
            if (pos < MAX_LEXEMA - 1) lex[pos++] = (char)ch;
        lex[pos] = '\0';
        devolveChar(c, ch);

        TipoToken tipo = verificaReservada(lex);
        return makeToken(tipo, lex, linhaToken);
    }

    //Literais inteiros
    if (isdigit(ch)) {
        pos = 0;
        lex[pos++] = (char)ch;
        while ((ch = proximoChar(c)) != EOF && isdigit(ch))
            if (pos < MAX_LEXEMA - 1) lex[pos++] = (char)ch;
        lex[pos] = '\0';
        devolveChar(c, ch);
        return makeToken(TK_NUM_INT, lex, linhaToken);
    }


    //Literais string entre aspas duplas
    if (ch == '"') {
        pos = 0;
        while ((ch = proximoChar(c)) != EOF && ch != '"' && ch != '\n') {
            if (ch == '\\') {
                //Sequências de escape básicas
                int esc = proximoChar(c);
                if      (esc == 'n')  lex[pos++] = '\n';
                else if (esc == 't')  lex[pos++] = '\t';
                else if (esc == '"')  lex[pos++] = '"';
                else if (esc == '\\') lex[pos++] = '\\';
                else {
                    lex[pos++] = '\\';
                    if (pos < MAX_LEXEMA - 1) lex[pos++] = (char)esc;
                }
            } else {
                if (pos < MAX_LEXEMA - 1) lex[pos++] = (char)ch;
            }
        }
        lex[pos] = '\0';
        if (ch != '"') {
            erroLexico(c, "String nao fechada (falta '\"' de fechamento)");
            return makeToken(TK_ERRO, lex, linhaToken);
        }
        return makeToken(TK_LIT_STR, lex, linhaToken);
    }

    //Operadores e pontuação
    switch (ch) {

        //Aritméticos simples
        case '+': return makeToken(TK_MAIS,  "+", linhaToken);
        case '-': return makeToken(TK_MENOS, "-", linhaToken);
        case '*': return makeToken(TK_MULT,  "*", linhaToken);
        case '%': return makeToken(TK_MOD,   "%", linhaToken);

        //Pontuação
        case '(': return makeToken(TK_ABRE_PAR,    "(", linhaToken);
        case ')': return makeToken(TK_FECHA_PAR,   ")", linhaToken);
        case '{': return makeToken(TK_ABRE_CHAVE,  "{", linhaToken);  //abre bloco
        case '}': return makeToken(TK_FECHA_CHAVE, "}", linhaToken);  //fecha bloco
        case ';': return makeToken(TK_PONTO_VIRG,  ";", linhaToken);
        case ',': return makeToken(TK_VIRGULA,     ",", linhaToken);

        //':' sozinho OU ':=' (atribuição que nem no PL/SQL) */
        case ':': {
            int prox = proximoChar(c);
            if (prox == '=')
                return makeToken(TK_ATRIB, ":=", linhaToken); //atribuição
            devolveChar(c, prox);
            return makeToken(TK_DOIS_PONT, ":", linhaToken);
        }

        //'<' ou '<='
        case '<': {
            int prox = proximoChar(c);
            if (prox == '=') return makeToken(TK_MENORIGUAL, "<=", linhaToken);
            devolveChar(c, prox);
            return makeToken(TK_MENOR, "<", linhaToken);
        }

        //'>' ou '>='
        case '>': {
            int prox = proximoChar(c);
            if (prox == '=') return makeToken(TK_MAIORIGUAL, ">=", linhaToken);
            devolveChar(c, prox);
            return makeToken(TK_MAIOR, ">", linhaToken);
        }

        //'==' (comparação, se for '=' sozinho é inválido)
        case '=': {
            int prox = proximoChar(c);
            if (prox == '=') return makeToken(TK_IGUAL, "==", linhaToken);
            devolveChar(c, prox);
            erroLexico(c, "Operador '=' isolado, use '==' para comparacao ou ':=' para atribuicao");
            return makeToken(TK_ERRO, "=", linhaToken);
        }

        //'!=' ou '!' (negação)
        case '!': {
            int prox = proximoChar(c);
            if (prox == '=') return makeToken(TK_DIFERENTE, "!=", linhaToken);
            devolveChar(c, prox);
            return makeToken(TK_NAO, "!", linhaToken);
        }

        //'&&' 
        case '&': {
            int prox = proximoChar(c);
            if (prox == '&') return makeToken(TK_E, "&&", linhaToken);
            devolveChar(c, prox);
            erroLexico(c, "Esperado '&&' para operador logico E");
            return makeToken(TK_ERRO, "&", linhaToken);
        }

        //'||'
        case '|': {
            int prox = proximoChar(c);
            if (prox == '|') return makeToken(TK_OU, "||", linhaToken);
            devolveChar(c, prox);
            erroLexico(c, "Esperado '||' para operador logico OU");
            return makeToken(TK_ERRO, "|", linhaToken);
        }

        default: {
            //Caractere desconhecido
            char msg[64];
            snprintf(msg, sizeof(msg),
                     "Caractere inesperado: '%c' (ASCII %d)", ch, ch);
            erroLexico(c, msg);
            lex[0] = (char)ch; lex[1] = '\0';
            return makeToken(TK_ERRO, lex, linhaToken);
        }
    }
}

 //retorna string descritiva do tipo de token (para debug)
const char *nomeToken(TipoToken t) {
    switch (t) {
        case TK_PROGRAMA:   return "PROGRAMA";
        case TK_INT:        return "INT";
        case TK_STRING:     return "STRING";
        case TK_LEIA:       return "LEIA";
        case TK_ESCREVA:    return "ESCREVA";
        case TK_SE:         return "SE";
        case TK_ENTAO:      return "ENTAO";
        case TK_SENAO:      return "SENAO";
        case TK_ENQUANTO:   return "ENQUANTO";
        case TK_FACA:       return "FACA";
        case TK_VERDADEIRO: return "VERDADEIRO";
        case TK_FALSO:      return "FALSO";
        case TK_VAR:        return "VAR";
        case TK_FUNCAO:     return "FUNCAO";
        case TK_RETORNE:    return "RETORNE";
        case TK_MAIS:       return "MAIS(+)";
        case TK_MENOS:      return "MENOS(-)";
        case TK_MULT:       return "MULT(*)";
        case TK_DIV:        return "DIV(/)";
        case TK_MOD:        return "MOD(%)";
        case TK_IGUAL:      return "IGUAL(==)";
        case TK_DIFERENTE:  return "DIFERENTE(!=)";
        case TK_MENOR:      return "MENOR(<)";
        case TK_MAIOR:      return "MAIOR(>)";
        case TK_MENORIGUAL: return "MENOR_IGUAL(<=)";
        case TK_MAIORIGUAL: return "MAIOR_IGUAL(>=)";
        case TK_E:          return "E_LOGICO(&&)";
        case TK_OU:         return "OU_LOGICO(||)";
        case TK_NAO:        return "NAO(!)";
        case TK_ATRIB:      return "ATRIBUICAO(:=)";
        case TK_ABRE_PAR:   return "ABRE_PAR(()";
        case TK_FECHA_PAR:  return "FECHA_PAR())";
        case TK_ABRE_CHAVE: return "ABRE_BLOCO({)";
        case TK_FECHA_CHAVE:return "FECHA_BLOCO(})";
        case TK_PONTO_VIRG: return "PONTO_VIRGULA(;)";
        case TK_VIRGULA:    return "VIRGULA(,)";
        case TK_DOIS_PONT:  return "DOIS_PONTOS(:)";
        case TK_ID:         return "IDENTIFICADOR";
        case TK_NUM_INT:    return "NUMERO_INTEIRO";
        case TK_LIT_STR:    return "LITERAL_STRING";
        case TK_EOF:        return "EOF";
        case TK_ERRO:       return "ERRO";
        default:            return "DESCONHECIDO";
    }
}
