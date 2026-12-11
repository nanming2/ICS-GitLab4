/*
 * trans.c - Matrix transpose B = A^T
 *
 * Each transpose function must have a prototype of the form:
 * void trans(int M, int N, int A[N][M], int B[M][N]);
 *
 * A transpose function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_transpose(int M, int N, int A[N][M], int B[M][N]);

/*
 * transpose_submit - This is the solution transpose function that you
 *     will be graded on for Part B of the assignment. Do not change
 *     the description string "Transpose submission", as the driver
 *     searches for that string to identify the transpose function to
 *     be graded.
 */
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, k, l;
    int v0, v1, v2, v3, v4, v5, v6, v7;

    if (M == 32 && N == 32) {
        for (i = 0; i < 32; i += 8) {
            for (j = 0; j < 32; j += 8) {
                if (i != j) {
                    for (k = 0; k < 8; k++) {
                        v0 = A[i + k][j + 0];
                        v1 = A[i + k][j + 1];
                        v2 = A[i + k][j + 2];
                        v3 = A[i + k][j + 3];
                        v4 = A[i + k][j + 4];
                        v5 = A[i + k][j + 5];
                        v6 = A[i + k][j + 6];
                        v7 = A[i + k][j + 7];
                        B[j + 0][i + k] = v0;
                        B[j + 1][i + k] = v1;
                        B[j + 2][i + k] = v2;
                        B[j + 3][i + k] = v3;
                        B[j + 4][i + k] = v4;
                        B[j + 5][i + k] = v5;
                        B[j + 6][i + k] = v6;
                        B[j + 7][i + k] = v7;
                    }
                } else {
                    for (k = 0; k < 8; k++) {
                        v0 = A[i + k][j + 0];
                        v1 = A[i + k][j + 1];
                        v2 = A[i + k][j + 2];
                        v3 = A[i + k][j + 3];
                        v4 = A[i + k][j + 4];
                        v5 = A[i + k][j + 5];
                        v6 = A[i + k][j + 6];
                        v7 = A[i + k][j + 7];
                        B[i + k][j + 0] = v0;
                        B[i + k][j + 1] = v1;
                        B[i + k][j + 2] = v2;
                        B[i + k][j + 3] = v3;
                        B[i + k][j + 4] = v4;
                        B[i + k][j + 5] = v5;
                        B[i + k][j + 6] = v6;
                        B[i + k][j + 7] = v7;
                    }
                    for (k = 0; k < 8; k++) {
                        for (l = k + 1; l < 8; l++) {
                            v0 = B[i + k][j + l];
                            B[i + k][j + l] = B[i + l][j + k];
                            B[i + l][j + k] = v0;
                        }
                    }
                }
            }
        }
    } else if (M == 64 && N == 64) {
        for (i = 0; i < 64; i += 8) {
            for (j = 0; j < 64; j += 8) {
                for (k = i; k < i + 4; k++) {
                    v0 = A[k][j + 0];
                    v1 = A[k][j + 1];
                    v2 = A[k][j + 2];
                    v3 = A[k][j + 3];
                    v4 = A[k][j + 4];
                    v5 = A[k][j + 5];
                    v6 = A[k][j + 6];
                    v7 = A[k][j + 7];
                    B[j + 0][k] = v0;
                    B[j + 1][k] = v1;
                    B[j + 2][k] = v2;
                    B[j + 3][k] = v3;
                    B[j + 0][k + 4] = v4;
                    B[j + 1][k + 4] = v5;
                    B[j + 2][k + 4] = v6;
                    B[j + 3][k + 4] = v7;
                }
                for (k = j; k < j + 4; k++) {
                    v0 = A[i + 4][k];
                    v1 = A[i + 5][k];
                    v2 = A[i + 6][k];
                    v3 = A[i + 7][k];
                    v4 = B[k][i + 4];
                    v5 = B[k][i + 5];
                    v6 = B[k][i + 6];
                    v7 = B[k][i + 7];
                    B[k][i + 4] = v0;
                    B[k][i + 5] = v1;
                    B[k][i + 6] = v2;
                    B[k][i + 7] = v3;
                    B[k + 4][i + 0] = v4;
                    B[k + 4][i + 1] = v5;
                    B[k + 4][i + 2] = v6;
                    B[k + 4][i + 3] = v7;
                }
                for (k = i + 4; k < i + 8; k++) {
                    for (l = j + 4; l < j + 8; l++) {
                        B[l][k] = A[k][l];
                    }
                }
            }
        }
    } else {
        for (i = 0; i < N; i += 16) {
            for (j = 0; j < M; j += 16) {
                for (k = i; k < i + 16 && k < N; k++) {
                    for (l = j; l < j + 16 && l < M; l++) {
                        B[l][k] = A[k][l];
                    }
                }
            }
        }
    }
}

/*
 * You can define additional transpose functions below. We've defined
 * a simple one below to help you get started.
 */

/*
 * trans - A simple baseline transpose function, not optimized for the cache.
 */
char trans_desc[] = "Simple row-wise scan transpose";
void trans(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; j++) {
            tmp = A[i][j];
            B[j][i] = tmp;
        }
    }

}

/*
 * registerFunctions - This function registers your transpose
 *     functions with the driver.  At runtime, the driver will
 *     evaluate each of the registered functions and summarize their
 *     performance. This is a handy way to experiment with different
 *     transpose strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerTransFunction(transpose_submit, transpose_submit_desc);

    /* Register any additional transpose functions */
    registerTransFunction(trans, trans_desc);

}

/*
 * is_transpose - This helper function checks if B is the transpose of
 *     A. You can check the correctness of your transpose by calling
 *     it before returning from the transpose function.
 */
int is_transpose(int M, int N, int A[N][M], int B[M][N])
{
    int i, j;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; ++j) {
            if (A[i][j] != B[j][i]) {
                return 0;
            }
        }
    }
    return 1;
}

