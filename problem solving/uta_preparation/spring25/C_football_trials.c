#include <stdio.h>
#include<stdlib.h>

int cmp_int(const void *a, const void *b) {
    return *(int*)a - *(int*)b;
}

int main() {
    int n;
    scanf("%d", &n);

    int arr[n],pof[n];
    int idx=0;
    int result[1000];

    for (int i = 0; i < n; i++) {
        scanf("%d", &arr[i]);
    }
    for (int i = 0; i < n; i++) {
        scanf("%d", &pof[i]);
    }

    for (int i = 0; i < n; i++) {
        if(pof[i]==0) {
            result[idx]=arr[i];
            idx++;
        }
    }

    qsort(result, idx, sizeof(int), cmp_int);

    for(int i=0;i<n;i++) {
        printf("%d",result[i]);
        if(i + 1 < idx) printf(" ");
    }
    return 0;
}
    
