/*
 * validator.h - independent final-solution validator.
 * It inspects the chromosome directly and never trusts a stored fitness.
 */
#ifndef NQ_VALIDATOR_H
#define NQ_VALIDATOR_H

#include <stddef.h>

typedef enum {
    VAL_OK = 0,
    VAL_BAD_SIZE,
    VAL_OUT_OF_RANGE,
    VAL_DUPLICATE,
    VAL_DIAGONAL_CONFLICT
} ValidationCode;

/* Checks range + duplicates only (a valid permutation). */
ValidationCode validate_permutation(const int *board, int n, char *msg, size_t msg_size);
/* Checks permutation AND absence of diagonal conflicts (a real solution). */
ValidationCode validate_solution(const int *board, int n, char *msg, size_t msg_size);

#endif
