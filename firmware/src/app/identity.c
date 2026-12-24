/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "app/identity.h"

/* Edit these values for your own trainer. Use capital letters, digits, spaces, '/', '.', ',', '?' and '-' only. */
const identity_t MEM_CODE identity = {
    {'C', 'W', 'T', 'R', 'N', 'I', 'D', '1'},
    0U,          /* language: 0 Portuguese, 1 English */
    "PU2TQF",    /* callsign, up to 10 characters */
    "NANDO",     /* name on the air, up to 8 */
    "SP",        /* state or short place, up to 4 */
    "SP BRAZIL", /* QTH, up to 16 */
    "11",        /* CQ zone, up to 2 */
    "20W",       /* radio, up to 8 */
    "DIPOLE",    /* antenna, up to 10 */
};
_Static_assert(sizeof(identity_t) == 74U, "site/assets/firmware.js reads this layout");
