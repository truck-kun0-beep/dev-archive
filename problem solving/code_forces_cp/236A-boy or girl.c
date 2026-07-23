#include <stdio.h>
#include <string.h>

int main() {
    char name[100];
    scanf("%s", name);

    int seen[26] = {0};
    for (int i = 0; i < strlen(name); i++) {
        seen[name[i] - 'a'] = 1;
    }

    int count = 0;
    for (int i = 0; i < 26; i++) {
        if (seen[i]) count++;
    }

    if (count % 2 == 0) {
        printf("CHAT WITH HER!\n");
    } else {
        printf("IGNORE HIM!\n");
    }
    return 0;
}
