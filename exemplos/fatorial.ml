// Exemplo: Cálculo de fatorial
// Demonstra laço e acumulador

programa Fatorial

{
    var int n;
    var int fat := 1;
    var int i   := 1;

    escreva("Calcule o fatorial de:");
    leia(n);

    se (n < 0) entao
    {
        escreva("Erro: nao existe fatorial de numero negativo");
    }
    senao
    {
        enquanto (i <= n) faca
        {
            fat := fat * i;
            i   := i + 1;
        }
        escreva("Fatorial:");
        escreva(fat);
    }
}
