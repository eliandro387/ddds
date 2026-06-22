#include<locale.h>
#include<math.h>
#include<locale.h>


//Calculadora de operações matemáticas básicas
int main(){;
    setlocale(LC_ALL, "Portuguese");
int resultado;
int operacao;
int num1, num2;
printf("Digite o primeiro número: ");
scanf("%d", &num1);
printf("Digite o segundo número: ");
scanf("%d", &num2);
printf("Escolha a operação:\n");
printf("1 - Adição\n");
printf("2 - Subtração\n");
printf("3 - Multiplicação\n");
printf("4 - Divisão\n");
scanf("%d", &operacao);

switch(operacao){
    case 1:
        resultado = num1 + num2;
        printf("Resultado: %d\n", resultado);
        break;
    case 2 :
        resultado = num1 - num2;
        printf("Resultado: %d\n", resultado);
        break;
    case 3 :
        resultado = num1 * num2;
        printf("Resultado: %d\n", resultado);
        break;
    case 4 :
        if(num2 != 0){
            resultado = num1 / num2;
            printf("Resultado: %d\n", resultado);
        } else {
            printf("Erro: Divisão por zero!\n");
        }
        break;
    default:
        printf("Operação inválida!\n");
        break;
}

    return 0;
}