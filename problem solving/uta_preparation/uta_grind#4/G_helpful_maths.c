#include<stdio.h>
#include<string.h>

int main() {
    char s[105];
    scanf("%s", s);

    int c1=0,c2=0,c3=0;;
    int len = strlen(s);

    for(int i=0;i<len;i++) {
        if(s[i]=='1') c1++;
        else if (s[i]=='2') c2++;
        else if(s[i]=='3') c3++;
    }

    int first =1;
    for ( int i=0;i<c1; i++) {
        if(!first) printf("+");
        printf("1");
        first = 0;
    }
    for (int i = 0; i < c2; i++) {
        if (!first) printf("+");
        printf("2");
        first = 0;
    }
    for (int i = 0; i < c3; i++) {
        if (!first) printf("+");
        printf("3");
        first = 0;
    }
    printf("\n");

    return 0;
}