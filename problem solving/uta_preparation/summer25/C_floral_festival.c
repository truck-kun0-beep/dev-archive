#include <stdio.h>
#include <stdlib.h>

int cmp(const void *a, const void *b) {
    if (*(int *)a > *(int *)b) return 1;
    if (*(int *)a < *(int *)b) return -1;
    return 0;
}

int main() {
    int n, k, m;
    scanf("%d %d %d", &n, &k, &m);

    int arr[n];

    for (int i = 0; i < n; i++) {
        scanf("%d", &arr[i]);
    }

    qsort(arr, n, sizeof(int), cmp);

    long long sum = 0;

    // Print M smallest
    for (int i = 0; i < m; i++) {
        printf("%d ", arr[i]);
        sum += arr[i];
    }

    // Print K largest
    for (int i = n - k; i < n; i++) {
        printf("%d ", arr[i]);
        sum += arr[i];
    }

    printf("\n%lld\n", sum);

    return 0;
}