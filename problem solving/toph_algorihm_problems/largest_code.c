#include <stdio.h>

#define MAXN 10000

int is_prime[MAXN + 1];
int largest_le[MAXN + 1];

int main() {
    int i, j;
    int last;
    int Q;

    /* Step 1: Sieve of Eratosthenes */
    for (i = 2; i <= MAXN; i++) is_prime[i] = 1;
    for (i = 2; i * i <= MAXN; i++) {
        if (is_prime[i]) {
            for (j = i * i; j <= MAXN; j += i) {
                is_prime[j] = 0;
            }
        }
    }

    /* Step 2: largest_le[i] = largest prime <= i */
    last = -1;
    for (i = 0; i <= MAXN; i++) {
        if (i >= 2 && is_prime[i]) last = i;
        largest_le[i] = last;
    }

    /* Step 3: Answer queries */
    scanf("%d", &Q);
    while (Q--) {
        int l, r, ans;
        scanf("%d %d", &l, &r);
        ans = largest_le[r];
        if (ans >= l) {
            printf("%d\n", ans);
        } else {
            printf("-1\n");
        }
    }
    return 0;
}