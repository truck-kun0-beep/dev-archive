#include<stdio.h>

int main() {
    int t;
    scanf("%d", &t);

    for(int i=1; i<=t; i++) {
        int a,b,c;
        scanf("%d %d %d", &a, &b,&c);

        int max=a, min=a;

        if(b>max) max=b;
        if(c>max) max=c;

        if(b<min) min=b;
        if(c<min) min=c;

        int mid=(a+b+c) - max - min;
        printf("Case %d: %d\n", i, mid);
    }
    return 0;
}