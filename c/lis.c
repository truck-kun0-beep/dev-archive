#include <stdio.h>

void LIS(int arr[], int n)
{
    int length[n];
    int prev[n];
    int i, j;

    // Initialize length and previous index
    for (i = 0; i < n; i++)
    {
        length[i] = 1;
        prev[i] = -1;
    }

    // Compute LIS values and store previous indexes
    for (i = 1; i < n; i++)
    {
        for (j = 0; j < i; j++)
        {
            if (arr[i] > arr[j] && length[i] < length[j] + 1)
            {
                length[i] = length[j] + 1;
                prev[i] = j;
            }
        }
    }

    // Find maximum length and its index
    int max = length[0];
    int maxIndex = 0;
    for (i = 1; i < n; i++)
    {
        if (length[i] > max)
        {
            max = length[i];
            maxIndex = i;
        }
    }

    printf("Length of LIS = %d\n", max);

    // Backtracking to find LIS sequence
    int LISsequence[n];
    int k = 0;
    while (maxIndex != -1)
    {
        LISsequence[k] = arr[maxIndex];
        k++;
        maxIndex = prev[maxIndex];
    }

    // Print sequence in correct order (reverse of collected order)
    printf("Longest Increasing Subsequence = ");
    for (i = k - 1; i >= 0; i--)
    {
        printf("%d ", LISsequence[i]);
    }
    printf("\n");
}

int main()
{
    int n;
    printf("Enter number of elements: ");
    scanf("%d", &n);

    int arr[n];
    printf("Enter elements: ");
    for (int i = 0; i < n; i++)
    {
        scanf("%d", &arr[i]);
    }

    LIS(arr, n);
    return 0;
}
