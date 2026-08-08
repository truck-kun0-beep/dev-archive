#include <stdio.h>
#include <stdlib.h>

int cmp(const void *a, const void *b) {
    long long x = *(int *)a;
    long long y = *(int *)b;

    if (x < y) return -1;
    if (x > y) return 1;
    return 0;
}

int main() {

    int n;
    scanf("%d", &n);

    int total = n * n;
    int arr[10000];

    for (int i = 0; i < total; i++)
        scanf("%d", &arr[i]);

    qsort(arr, total, sizeof(int), cmp);

    int k;

    if (n % 2 == 0)
        k = n;
    else
        k = n - 1;

    long long mainSum = 0;
    long long secSum = 0;

    for (int i = 0; i < k; i++)
        secSum += arr[i];

    for (int i = total - k; i < total; i++)
        mainSum += arr[i];

    printf("%lld\n", mainSum - secSum);

    return 0;
}