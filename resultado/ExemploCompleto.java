// Gerado automaticamente pelo compilador MiniLang
import java.util.Scanner;

public class ExemploCompleto {
    public static void main(String[] args) {
        Scanner __scanner = new Scanner(System.in);

        int numero = 0;
        int resultado = 0;
        int contador = 0;
        int limite = 0;
        String msg = "";
        resultado = 0;
        contador = 1;
        limite = 5;
        msg = "Resultado acumulado: ";
        System.out.println("Digite um numero:");
        numero = __scanner.nextInt();
        if ((numero > 0)) {
            resultado = (numero * 2);
            System.out.println("Numero positivo! Resultado dobrado:");
            System.out.println(resultado);
        } else {
            resultado = 0;
            System.out.println("Numero nao positivo.");
        }
        while ((contador <= limite)) {
            resultado = (resultado + contador);
            contador = (contador + 1);
        }
        System.out.println(msg);
        System.out.println(resultado);
    }
}
