// Exemplo completo da linguagem MiniLang
// Demonstra todos os recursos disponíveis:
//   - Declarações de variáveis (int e string)
//   - Leitura e escrita
//   - Atribuição com ':='  (estilo PL/SQL)
//   - Blocos com '{'  e  '}'  (como Java/C)
//   - Condicionais (se/entao/senao)
//   - Laço (enquanto/faca)
//   - Operadores aritméticos, relacionais e lógicos

programa ExemploCompleto

{
    var int numero;
    var int resultado;
    var int contador;
    var int limite;
    var string msg;

    resultado := 0;
    contador  := 1;
    limite    := 5;
    msg       := "Resultado acumulado: ";

    escreva("Digite um numero:");
    leia(numero);

    se (numero > 0) entao
    {
        resultado := numero * 2;
        escreva("Numero positivo! Resultado dobrado:");
        escreva(resultado);
    }
    senao
    {
        resultado := 0;
        escreva("Numero nao positivo.");
    }

    enquanto (contador <= limite) faca
    {
        resultado := resultado + contador;
        contador  := contador + 1;
    }

    escreva(msg);
    escreva(resultado);
}
