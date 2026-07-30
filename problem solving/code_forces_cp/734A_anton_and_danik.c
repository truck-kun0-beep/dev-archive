#include<stdio.h>

int main() {
    int n;
    scanf("%d", &n);

    char s[1000000];
    scanf("%s", s);

    int Awins=0, Dwins = 0;
    for(int i=0; i<n; i++) {
        if(s[i]== 'A') {
            Awins++;
        }
        else if (s[i] == 'D') {
            Dwins++;
        }
    }

    if (Awins>Dwins) {
        printf("Anton\n");
    }
    else if(Dwins>Awins) {
        printf("Danik\n");
    }
    else printf("Friendship\n");

    return 0;
}