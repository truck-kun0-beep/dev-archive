#include<stdio.h>

int main() {
    int a,b;
    char op;

    while(scanf("%d %c %d", &a, &op, &b)==3) {
        if(op == '?') {
            break;
        }

        int result;

        switch(op) {
            case '+':
                result = a+b;
                break;
            case '-':
                result = a-b;
                break;
            case '*':
                result = a*b;
                break;
            case '/':
                result = a/b;
                break;
            default:
                continue;
        }
        printf("%d\n", result);
    }
    return 0;
}