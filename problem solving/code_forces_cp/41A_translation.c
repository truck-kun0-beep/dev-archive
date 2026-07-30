#include<stdio.h>
#include<string.h>

int main() {
    char s[105], t[105];
    scanf("%s", s);
    scanf("%s", t);

    int lenS= strlen(s);
    int lenT= strlen(t);

    if(lenS != lenT) {
        printf("NO\n");
        return 0;
    }

    int isReversed = 1;
    for(int i=0; i < lenS; i++) {
        if( s[i] != t[lenS-1-i]) {
            isReversed = 0;
            break;
        }
    }
    if(isReversed) {
        printf("YES\n");
    }
    else printf("NO\n");

    return 0;
}