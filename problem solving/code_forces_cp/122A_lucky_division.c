#include <stdio.h>

int isLucky(int x) {
    if (x == 0) return 0;
    while (x > 0) {
        int digit = x % 10;
        if (digit != 4 && digit != 7) {
            return 0;
        }
        x /= 10;
    }
    return 1;
}

int main() {
    int n;
    scanf("%d", &n);
    
    int found = 0;
    for (int d = 1; d <= n; d++) {
        if (isLucky(d) && n % d == 0) {
            found = 1;
            break;
        }
    }
    
    printf("%s\n", found ? "YES" : "NO");
    
    return 0;
}