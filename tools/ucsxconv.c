/**
 * ucsxconv - command-line converter for the UCS-X transformation formats.
 *
 * usage:
 *   ucsxconv [-m|-g|-e|-i] [-n MAXNUD] U+HEX
 *   ucsxconv [-m|-g|-e|-i] [-n MAXNUD] [-8|-16|-32] HEXUNIT [HEXUNIT ...]
 *
 * The first form encodes a scalar value and prints all three encoding forms
 * of the selected character space.  The second decodes a code given as
 * hexadecimal code units (bytes for -8, 16-bit units for -16, 32-bit units
 * for -32) and prints the scalar value and its three forms.
 */

#include "ucsx/ucsx.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(void) {
    fprintf(stderr,
            "usage: ucsxconv [-m|-g|-e|-i] [-n MAXNUD] U+HEX\n"
            "       ucsxconv [-m|-g|-e|-i] [-n MAXNUD] [-8|-16|-32] HEXUNIT...\n");
}

static void print_hex_units(const void* units, size_t count, ucsx_form_t form) {
    for (size_t i = 0; i < count; ++i) {
        if (i) putchar(' ');
        if (form == UCSX_FORM_8) {
            printf("%02X", ((const uint8_t*)units)[i]);
        } else if (form == UCSX_FORM_16) {
            printf("%04X", ((const uint16_t*)units)[i]);
        } else {
            printf("%08X", ((const uint32_t*)units)[i]);
        }
    }
}

static int print_all_forms(ucsx_space_t space, size_t max_nud, const ucsx_uint* value) {
    size_t digits = ucsx_uint_hex_digit_count(value);
    size_t ustr_cap = 2 + (digits < 4 ? 4 : digits) + 1;
    char local_u[128];
    char* ustr = local_u;
    if (ustr_cap > sizeof local_u) {
        ustr = (char*)malloc(ustr_cap);
        if (!ustr) {
            fprintf(stderr, "error: memory allocation failed\n");
            return 1;
        }
    }
    size_t ustr_len = 0;
    ucsx_status_t st = ucsx_uint_to_u_string(value, ustr, ustr_cap, &ustr_len);
    if (st != UCSX_OK) {
        fprintf(stderr, "error: %s\n", ucsx_status_string(st));
        if (ustr != local_u) free(ustr);
        return 1;
    }
    printf("USV = %s\n", ustr);
    if (ustr != local_u) free(ustr);

    for (int form = 0; form <= 2; ++form) {
        ucsx_codec_options_t opts = ucsx_codec_options_make(space, (ucsx_form_t)form);
        opts.max_nud = max_nud;
        const char* name = ucsx_encoding_name(space, (ucsx_form_t)form);
        size_t unit_count = 0;
        st = ucsx_encode_size(&opts, value, &unit_count);
        if (st != UCSX_OK) {
            printf("%-10s = (error: %s)\n", name, ucsx_status_string(st));
            continue;
        }
        size_t width = ucsx_unit_width((ucsx_form_t)form);
        union {
            uint8_t u8[512];
            uint16_t u16[256];
            uint32_t u32[128];
        } stack;
        void* stack_units = (form == 0) ? (void*)stack.u8
                            : (form == 1) ? (void*)stack.u16
                                          : (void*)stack.u32;
        size_t stack_cap = (form == 0) ? 512 : (form == 1) ? 256 : 128;
        void* units = stack_units;
        if (unit_count > stack_cap) {
            units = malloc(unit_count * width);
            if (!units) {
                printf("%-10s = (error: memory allocation failed)\n", name);
                continue;
            }
        }
        size_t written = 0;
        st = ucsx_encode(&opts, value, units, unit_count, &written);
        if (st == UCSX_OK) {
            printf("%-10s = ", name);
            print_hex_units(units, written, (ucsx_form_t)form);
            putchar('\n');
        } else {
            printf("%-10s = (error: %s)\n", name, ucsx_status_string(st));
        }
        if (units != stack_units) free(units);
    }
    return 0;
}

static int parse_hex_unit(const char* text, unsigned bits, uint32_t* out) {
    char* end = NULL;
    unsigned long value = strtoul(text, &end, 16);
    if (!end || *end != '\0' || end == text) return 0;
    if (bits < 32 && value >= (1ul << bits)) return 0;
    *out = (uint32_t)value;
    return 1;
}

int main(int argc, char** argv) {
    ucsx_space_t space = UCSX_SPACE_M;
    size_t max_nud = 0;
    int forced_form = -1;
    const char* value_arg = NULL;
    const char* unit_args[256];
    size_t unit_count = 0;

    for (int i = 1; i < argc; ++i) {
        const char* a = argv[i];
        if (strcmp(a, "-m") == 0) space = UCSX_SPACE_M;
        else if (strcmp(a, "-g") == 0) space = UCSX_SPACE_G;
        else if (strcmp(a, "-e") == 0) space = UCSX_SPACE_E;
        else if (strcmp(a, "-i") == 0) space = UCSX_SPACE_INFINITY;
        else if (strcmp(a, "-8") == 0) forced_form = 0;
        else if (strcmp(a, "-16") == 0) forced_form = 1;
        else if (strcmp(a, "-32") == 0) forced_form = 2;
        else if (strcmp(a, "-n") == 0 && i + 1 < argc) max_nud = (size_t)strtoul(argv[++i], NULL, 10);
        else if (a[0] == '-' && a[1] != '\0') { usage(); return 2; }
        else if (value_arg == NULL && a[0] == 'U') value_arg = a;
        else if (unit_count < sizeof unit_args / sizeof unit_args[0]) unit_args[unit_count++] = a;
        else { usage(); return 2; }
    }

    if (value_arg) {
        ucsx_uint value;
        ucsx_uint_init(&value);
        ucsx_status_t st = ucsx_uint_from_u_string(value_arg, &value);
        if (st != UCSX_OK) {
            fprintf(stderr, "error: %s\n", ucsx_status_string(st));
            ucsx_uint_free(&value);
            return 1;
        }
        int rc = print_all_forms(space, max_nud, &value);
        ucsx_uint_free(&value);
        return rc;
    }

    if (unit_count == 0) { usage(); return 2; }

    /* Auto-detect the form from the first unit's hexadecimal width. */
    ucsx_form_t form;
    if (forced_form >= 0) {
        form = (ucsx_form_t)forced_form;
    } else {
        size_t digits = strlen(unit_args[0]);
        form = digits <= 2 ? UCSX_FORM_8 : digits <= 4 ? UCSX_FORM_16 : UCSX_FORM_32;
    }

    uint8_t u8[512];
    uint16_t u16[256];
    uint32_t u32[128];
    void* buf = u8;
    size_t cap = sizeof u8;
    unsigned bits = 8;
    if (form == UCSX_FORM_16) { buf = u16; cap = sizeof u16 / sizeof u16[0]; bits = 16; }
    if (form == UCSX_FORM_32) { buf = u32; cap = sizeof u32 / sizeof u32[0]; bits = 32; }
    if (unit_count > cap) { usage(); return 2; }

    for (size_t i = 0; i < unit_count; ++i) {
        uint32_t u = 0;
        if (!parse_hex_unit(unit_args[i], bits, &u)) {
            fprintf(stderr, "error: invalid code unit '%s'\n", unit_args[i]);
            return 1;
        }
        if (form == UCSX_FORM_8) u8[i] = (uint8_t)u;
        else if (form == UCSX_FORM_16) u16[i] = (uint16_t)u;
        else u32[i] = u;
    }

    ucsx_codec_options_t opts = ucsx_codec_options_make(space, form);
    opts.max_nud = max_nud;
    ucsx_uint value;
    ucsx_uint_init(&value);
    size_t read = 0;
    ucsx_status_t st = ucsx_decode(&opts, buf, unit_count, &value, &read);
    if (st != UCSX_OK) {
        fprintf(stderr, "error: %s\n", ucsx_status_string(st));
        ucsx_uint_free(&value);
        return 1;
    }
    if (read != unit_count) {
        fprintf(stderr, "error: trailing code units after the first code\n");
        ucsx_uint_free(&value);
        return 1;
    }
    int rc = print_all_forms(space, max_nud, &value);
    ucsx_uint_free(&value);
    return rc;
}
