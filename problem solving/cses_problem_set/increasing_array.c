#include <stdio.h>

#define MAX 200001

long long a[MAX];

int main() {
    int n;
    scanf("%d", &n);

    for(int i=0;i<n;i++) {
        scanf("%d", &a[i]);
    }
    long long moves =0;

    for(int i=1;i<n;i++) {
        if(a[i] < a[i-1]) {
            moves+= (a[i-1]-a[i]);
            a[i] = a[i-1];
        }
    }
    printf("%d\n", moves);
    return 0;
}