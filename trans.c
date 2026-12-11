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

enum { BLOCK_INTS = 8, HALF_BLOCK = BLOCK_INTS / 2, CACHE_SETS = 32 };

/* Stage the top-right quadrant in B, then move it while filling the left. */
static void transpose_split_tile(int M, int N, int A[N][M], int B[M][N],
                                 int row, int col)
{
    int values[BLOCK_INTS];
    int saved[HALF_BLOCK];

    for (int i = 0; i < HALF_BLOCK; i++) {
        for (int j = 0; j < BLOCK_INTS; j++)
            values[j] = A[row + i][col + j];
        for (int j = 0; j < HALF_BLOCK; j++) {
            B[col + j][row + i] = values[j];
            B[col + j][row + i + HALF_BLOCK] = values[j + HALF_BLOCK];
        }
    }

    for (int j = 0; j < HALF_BLOCK; j++) {
        for (int i = 0; i < HALF_BLOCK; i++)
            saved[i] = B[col + j][row + i + HALF_BLOCK];
        for (int i = 0; i < HALF_BLOCK; i++)
            values[i] = A[row + i + HALF_BLOCK][col + j];
        for (int i = 0; i < HALF_BLOCK; i++)
            B[col + j][row + i + HALF_BLOCK] = values[i];
        for (int i = 0; i < HALF_BLOCK; i++)
            B[col + j + HALF_BLOCK][row + i] = saved[i];
    }

    for (int i = HALF_BLOCK; i < BLOCK_INTS; i++) {
        for (int j = HALF_BLOCK; j < BLOCK_INTS; j++)
            values[j] = A[row + i][col + j];
        for (int j = HALF_BLOCK; j < BLOCK_INTS; j++)
            B[col + j][row + i] = values[j];
    }
}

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
    int split = N % (CACHE_SETS * BLOCK_INTS / HALF_BLOCK) == 0;
    int tile_rows = (M % BLOCK_INTS || N % BLOCK_INTS)
        ? 2 * BLOCK_INTS : BLOCK_INTS;

    for (int row = 0; row < N; row += tile_rows) {
        int row_end = row + tile_rows < N ? row + tile_rows : N;
        for (int col = 0; col < M; col += BLOCK_INTS) {
            int width = M - col < BLOCK_INTS ? M - col : BLOCK_INTS;
            if (split && width == BLOCK_INTS && row_end - row == BLOCK_INTS) {
                transpose_split_tile(M, N, A, B, row, col);
                continue;
            }

            for (int i = row; i < row_end; i++) {
                int values[BLOCK_INTS];
                for (int j = 0; j < width; j++)
                    values[j] = A[i][col + j];
                for (int j = 0; j < width; j++)
                    B[col + j][i] = values[j];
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

