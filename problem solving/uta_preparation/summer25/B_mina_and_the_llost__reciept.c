#include<stdio.h>

int main() {
    int n;
    scanf("%d", &n);
    int arr[n];
    for(int i=0;i<n;i++) {
        scanf("%d", &arr[i]);
    }
    int t,count=0;
    scanf("%d", &t);
    for(int i=0;i<n;i++) {
        if(arr[i]==t) {
            printf("Yes");
            break;
        }
        count++;
    }
    if(count==n){
        printf("No");
    }
}