#include<stdio.h>
#include<string.h>

int isLucky(int x) {
    if(x==0) return 0;
    char buf[20];
    sprintf(buf, "%d", x);
    for(int i=0; buf[i]; i++) {
        if (buf[i] != '4' && buf[i] != '7') return 0;
    }
    return 1;
}

int main() {
    char n[25];
    scanf("%s", n);

    int count = 0;
    for(int i=0; n[i]; i++) {
        if (n[i] == '4' || n[i] == '7') count++;
    }
    if (isLucky(count))
        printf("YES\n");
    else
        printf("NO\n");
    
    return 0;
}