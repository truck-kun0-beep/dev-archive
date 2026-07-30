#include <stdio.h>

int main() {
    long long n;
    scanf("%lld", &n);
    
    long long result = 2*n*n - 2*n + 1;
    
    printf("%lld\n", result);
    return 0;
}