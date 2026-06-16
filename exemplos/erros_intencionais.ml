//Exemplo com erros intencionais para testar o compilador, este arquivo não deve compilar com sucesso.
//Cada problema tem um comentário explicando o erro esperado.

programa TesteErros{
    var int x := 10;
    var int q :=;

    //ERRO SEMÂNTICO: variável 'y' não declarada
    y := 5;

    //ERRO SEMÂNTICO: tipos incompatíveis (int := string)
    var int z := "texto invalido";

    //ERRO SEMÂNTICO: variável 'x' declarada duas vezes no mesmo escopo
    var int x;

    //ERRO LÉXICO: caractere inválido '@'
    var int v := @;
}
