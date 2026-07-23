#include<stdio.h>
#include<string.h>

#define MAX 100
#define MLEN 11

int main() {
    int n;
    scanf("%d", &n);

    char species[MAX][MLEN];
    char color[MAX][MLEN];
    int count=0;

    for (int i=0; i<n; i++) {
        char s[MAX], c[MLEN];
        scanf("%s %s", s, c);

        int duplicate=0;

        for(int j=0; j<count;j++) {
            if(strcmp(species[j],s)==0 && strcmp(color[j], c)==0) {
                duplicate =1;
                break;
            }
        }
        if (!duplicate) {
                strcpy(species[count], s);
                strcpy(color[count], c);
                count++;
        }
    }
    printf("%d\n", count);
    return 0;
}