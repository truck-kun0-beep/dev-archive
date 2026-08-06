#include <stdio.h>
#include <stdlib.h>

int cmp_desc(const void *a, const void *b) {
    long long x = *(long long*)a;
    long long y = *(long long*)b;
    if (x > y) return -1;
    if (x < y) return 1;
    return 0;
}

int main() {
    int n;
    scanf("%d", &n);
    long long *arr = malloc(n * sizeof(long long));
    for (int i = 0; i < n; i++) scanf("%lld", &arr[i]);

    qsort(arr, n, sizeof(long long), cmp_desc);

    long long total = 0;
    for (int i = 0; i < n; i++) {
        long long price = arr[i] - i;
        if (price < 0) price = 0;
        total += price;
    }

    printf("%lld\n", total);
    free(arr);
    return 0;
}