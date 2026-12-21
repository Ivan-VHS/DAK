#ifndef DUCK_EVERYDAY_MONEY_CORE_H
#define DUCK_EVERYDAY_MONEY_CORE_H

#include <stddef.h>
#include <stdint.h>

/* Parse a non-negative decimal amount into minor currency units.
 * Returns 0 on success, -1 for invalid input/arguments, -2 on overflow.
 */
int duck_everyday_parse_money(const char *text, int64_t *minor_units);

/* Split an amount into count shares. Remainder units go to earlier entries.
 * Returns 0 on success, -1 for invalid arguments, -2 if the output is too small.
 */
int duck_everyday_split_minor_units(int64_t total, size_t count,
                                    int64_t *shares, size_t capacity);

#endif