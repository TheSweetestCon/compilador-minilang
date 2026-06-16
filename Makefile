# Makefile — Compilador MiniLang
# Uso:
#   make          -> compila o compilador
#   make run      -> compila e testa com o exemplo
#   make debug    -> compila com flags de debug (imprime tokens e pilha)
#   make clean    -> remove binários

CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -Isrc
SRCS    = src/main.c src/lexico.c src/sintatico.c \
          src/semantico.c src/gerador.c src/erros.c
TARGET  = compilador

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) -o $@ $^
	@echo "Compilador pronto: ./$(TARGET)"

debug: CFLAGS += -g -DDEBUG_TOKENS -DDEBUG_PILHA -DDEBUG_TABELA
debug: $(TARGET)

run: $(TARGET)
	./$(TARGET) exemplos/exemplo.ml

clean:
	rm -f $(TARGET) *.java

.PHONY: all debug run clean
