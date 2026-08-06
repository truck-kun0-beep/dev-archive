#include <stdio.h>

int main() {
    int n;
    scanf("%d", &n);

    int arr[n];

    for (int i = 0; i < n; i++) {
        scanf("%d", &arr[i]);
    }

    int p, q, r;
    scanf("%d %d %d", &p, &q, &r);

    int pe = 0, qe = 0, re = 0;

    for (int i = 0; i < n; i++) {
        if (arr[i] == p) pe = 1;
        if (arr[i] == q) qe = 1;
        if (arr[i] == r) re = 1;
    }

    if (pe && qe && re) {
        printf("%d\n", p * q * r);
    } else {
        int sum = 0;
        if (pe) sum += p;
        if (qe) sum += q;
        if (re) sum += r;
        printf("%d\n", sum);
    }

    return 0;
}