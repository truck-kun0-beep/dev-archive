#include<stdio.h>
#include<stdlib.h>

int main() {
    int matrix[5][5];
    int row=-1, col=-1;

    for(int i=0;i<5;i++) {
        for(int j=0;j<5;j++) {
            scanf("%d", &matrix[i][j]);
            if(matrix[i][j]==1) {
                row=i;
                col=j;
            }
        }
    }

    int distance = abs(row-2)+ abs(col-2);

    printf("%d\n", distance);

    return 0;
}