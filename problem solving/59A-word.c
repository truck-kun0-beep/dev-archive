#include <stdio.h>
#include <string.h>
#include <ctype.h>

int main() {
    char s[100];
    scanf("%s", s);

    int upper = 0, lower = 0;
    for (int i = 0; i < strlen(s); i++) {
        if (isupper(s[i])) upper++;
        else lower++;
    }

    for (int i = 0; i < strlen(s); i++) {
        if (upper > lower)
            printf("%c", toupper(s[i]));
        else
            printf("%c", tolower(s[i]));
    }
    printf("\n");

    return 0;
}