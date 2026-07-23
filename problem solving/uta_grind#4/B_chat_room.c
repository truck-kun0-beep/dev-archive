#include<stdio.h>
#include<string.h>

int main() {
    char s[101];
    scanf("%s", s);

    const char *target = "hello";
    int ti=0;
    int len=strlen(s);

    for (int i=0; i<len && target[ti] != '\0'; i++) {
        if(s[i]==target[ti]) {
            if (s[i] == target[ti]) {
            ti++;
            }
        }
    }

    if(target[ti]=='\0') {
        printf("YES\n");
    } else {
        printf("NO\n");
    }

    return 0;
}