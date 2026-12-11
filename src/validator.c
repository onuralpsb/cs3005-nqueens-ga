#include "validator.h"

#include <stdio.h>
#include <string.h>

#include "types.h"

#define SET_MSG(msg, size, ...) \
    do { if ((msg) != NULL && (size) > 0) snprintf((msg), (size), __VA_ARGS__); } while (0)

ValidationCode validate_permutation(const int *board, int n, char *msg, size_t msg_size)
{
    unsigned char seen[NQ_MAX_N];
    int i;
    if (board == NULL || n < 1 || n > NQ_MAX_N) {
        SET_MSG(msg, msg_size, "invalid board size %d (supported 1..%d)", n, NQ_MAX_N);
        return VAL_BAD_SIZE;
    }
    memset(seen, 0, sizeof seen);
    for (i = 0; i < n; i++) {
        if (board[i] < 0 || board[i] >= n) {
            SET_MSG(msg, msg_size, "column %d has out-of-range row %d", i, board[i]);
            return VAL_OUT_OF_RANGE;
        }
        if (seen[board[i]]) {
            SET_MSG(msg, msg_size, "row %d is used more than once (column %d)", board[i], i);
            return VAL_DUPLICATE;
        }
        seen[board[i]] = 1;
    }
    SET_MSG(msg, msg_size, "valid permutation of 0..%d", n - 1);
    return VAL_OK;
}

/*
 * The diagonal test deliberately uses a different method than
 * count_conflicts(): occupancy tables for the two diagonal families
 * (row+col and row-col) instead of pairwise |dr| == |dc| comparison.
 */
ValidationCode validate_solution(const int *board, int n, char *msg, size_t msg_size)
{
    unsigned char diag_sum[2 * NQ_MAX_N];
    unsigned char diag_diff[2 * NQ_MAX_N];
    ValidationCode code;
    int col, s, d;

    code = validate_permutation(board, n, msg, msg_size);
    if (code != VAL_OK) return code;

    memset(diag_sum, 0, sizeof diag_sum);
    memset(diag_diff, 0, sizeof diag_diff);
    for (col = 0; col < n; col++) {
        s = board[col] + col;
        d = board[col] - col + (n - 1);
        if (diag_sum[s] || diag_diff[d]) {
            SET_MSG(msg, msg_size, "diagonal conflict involving column %d (row %d)", col, board[col]);
            return VAL_DIAGONAL_CONFLICT;
        }
        diag_sum[s] = 1;
        diag_diff[d] = 1;
    }
    SET_MSG(msg, msg_size, "valid %d-queens solution", n);
    return VAL_OK;
}
