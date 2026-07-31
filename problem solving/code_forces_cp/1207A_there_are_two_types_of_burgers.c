#include <stdio.h>

int min(int a, int b) {
    return (a < b) ? a : b;
}

int main() {
    int n;
    scanf("%d", &n);

    while (n--) {
        int b, p, f, h, c;
        scanf("%d %d %d", &b, &p, &f);
        scanf("%d %d", &h, &c);

        int mb = b / 2;
        int total = 0;

        if (h >= c) {
            int ham = min(mb, p);
            total += ham * h;
            mb -= ham; 
            int chk = min(mb, f); 
            total += chk * c;
        } else {
            int chk = min(mb, f);
            total += chk * c;
            mb -= chk;
            int ham = min(mb, p);
            total += ham * h;
        }

        printf("%d\n", total);
    }

    return 0;
}