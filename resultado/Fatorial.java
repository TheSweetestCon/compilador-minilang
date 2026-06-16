// Gerado automaticamente pelo compilador MiniLang
import java.util.Scanner;

public class Fatorial {
    public static void main(String[] args) {
        Scanner __scanner = new Scanner(System.in);

        int n = 0;
        int fat = 1;
        int i = 1;
        System.out.println("Calcule o fatorial de:");
        n = __scanner.nextInt();
        if ((n < 0)) {
            System.out.println("Erro: nao existe fatorial de numero negativo");
        } else {
            while ((i <= n)) {
                fat = (fat * i);
                i = (i + 1);
            }
            System.out.println("Fatorial:");
            System.out.println(fat);
        }
    }
}
