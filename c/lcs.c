#include <stdio.h>
#include <string.h>

#define MAX 100

// Function to print the actual LCS using direction table b[][]
void printLCS(char b[MAX][MAX], char X[], int i, int j)
{
    // If we reach first row or first column, stop
    if (i == 0 || j == 0)
        return;

    // Diagonal movement means characters are matched
    if (b[i][j] == '\\')
    {
        // Move diagonally (i-1, j-1)
        printLCS(b, X, i - 1, j - 1);
        // Print the matched character
        printf("%c", X[i - 1]);
    }
    // Up movement means take value from upper cell
    else if (b[i][j] == '^')
    {
        // Move upward
        printLCS(b, X, i - 1, j);
    }
    // Left movement means take value from left cell
    else
    {
        // Move left
        printLCS(b, X, i, j - 1);
    }
}

// Function to calculate LCS length and direction table
void LCS_LENGTH(char X[], char Y[])
{
    int m = strlen(X);
    int n = strlen(Y);

    // c[][] stores LCS length values
    int c[MAX][MAX];
    // b[][] stores directions for reconstructing LCS
    char b[MAX][MAX];

    // Initialize first column as 0
    for (int i = 0; i <= m; i++)
    {
        c[i][0] = 0;
    }
    // Initialize first row as 0
    for (int j = 0; j <= n; j++)
    {
        c[0][j] = 0;
    }

    // Fill the LCS table
    for (int i = 1; i <= m; i++)
    {
        for (int j = 1; j <= n; j++)
        {
            // Case 1: current characters are equal
            if (X[i - 1] == Y[j - 1])
            {
                c[i][j] = c[i - 1][j - 1] + 1;
                b[i][j] = '\\';
            }
            // Case 2: characters differ, take upper cell
            else if (c[i - 1][j] >= c[i][j - 1])
            {
                c[i][j] = c[i - 1][j];
                b[i][j] = '^';
            }
            // Otherwise take left cell
            else
            {
                c[i][j] = c[i][j - 1];
                b[i][j] = '<';
            }
        }
    }

    // The last cell contains the length of LCS
    printf("Length of LCS: %d\n", c[m][n]);

    // Print the actual LCS
    printf("LCS: ");
    printLCS(b, X, m, n);
    printf("\n");
}

int main()
{
    char X[MAX], Y[MAX];

    printf("Enter first string: ");
    scanf("%s", X);
    printf("Enter second string: ");
    scanf("%s", Y);

    LCS_LENGTH(X, Y);
    return 0;
}
