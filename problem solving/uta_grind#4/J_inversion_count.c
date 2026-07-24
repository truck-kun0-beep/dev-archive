#include <stdio.h>
#include <stdlib.h>

long long mergeCount(int arr[], int left, int mid, int right) {
    int n1 = mid - left + 1;
    int n2 = right - mid;

    int *L = (int*) malloc(n1 * sizeof(int));
    int *R = (int*) malloc(n2 * sizeof(int));

    for (int i = 0; i < n1; i++) L[i] = arr[left + i];
    for (int j = 0; j < n2; j++) R[j] = arr[mid + 1 + j];

    int i = 0, j = 0, k = left;
    long long invCount = 0;

    while (i < n1 && j < n2) {
        if (L[i] <= R[j]) {
            arr[k] = L[i];
            i++;
        } else {
            // L[i] > R[j] means everything remaining in L
            // (from i to n1-1) is also > R[j], since L is sorted.
            // So all of those form inversions with R[j].
            arr[k] = R[j];
            j++;
            invCount += (n1 - i);
        }
        k++;
    }

    while (i < n1) {
        arr[k] = L[i];
        i++;
        k++;
    }
    while (j < n2) {
        arr[k] = R[j];
        j++;
        k++;
    }

    free(L);
    free(R);

    return invCount;
}

long long mergeSortCount(int arr[], int left, int right) {
    long long invCount = 0;
    if (left < right) {
        int mid = left + (right - left) / 2;

        invCount += mergeSortCount(arr, left, mid);
        invCount += mergeSortCount(arr, mid + 1, right);
        invCount += mergeCount(arr, left, mid, right);
    }
    return invCount;
}

int main() {
    int t;
    scanf("%d", &t);

    while (t--) {
        int n;
        scanf("%d", &n);

        int *arr = (int*) malloc(n * sizeof(int));
        for (int i = 0; i < n; i++) {
            scanf("%d", &arr[i]);
        }

        long long result = mergeSortCount(arr, 0, n - 1);
        printf("%lld\n", result);

        free(arr);
    }

    return 0;
}