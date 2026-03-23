// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024 AnmiTaliDev <anmitalidev@nuros.org>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "error.h"
#include "lexer.h"
#include "parser.h"
#include "symbol.h"
#include "codegen.h"
#include "output.h"
#include "isa/isa.h"
#include "version.h"

static void usage(const char *prog) {
    fprintf(stderr,
        "Usage: %s [options] <input.asm>\n"
        "\n"
        "Options:\n"
        "  -o <file>        Output file (default: out.bin)\n"
        "  -f <format>      Output format: bin, hex, srec (default: bin)\n"
        "  --isa <name>     ISA to assemble for (default: txa16-1)\n"
        "  -h, --help       Show this help\n"
        "  --version        Show version\n"
        "  --about          Show author and license information\n"
        "\n"
        "Available ISAs:\n",
        prog);
    for (int i = 0; ; i++) {
        const isa_desc_t *d = isa_get(i);
        if (!d) break;
        fprintf(stderr, "  %-16s %d-bit, revision %d\n",
                d->name, d->word_bits, d->revision);
    }
}

static void print_version(void) {
    printf("asm-txa %s\n", ASM_TXA_VERSION);
}

static void print_about(void) {
    printf(
        "asm-txa %s\n"
        "Assembler for the TXA ISA family\n"
        "\n"
        "Copyright (C) 2024 AnmiTaliDev <anmitalidev@nuros.org>\n"
        "\n"
        "This program is free software: you can redistribute it and/or modify\n"
        "it under the terms of the GNU General Public License as published by\n"
        "the Free Software Foundation, either version 3 of the License, or\n"
        "(at your option) any later version.\n"
        "\n"
        "This program is distributed in the hope that it will be useful,\n"
        "but WITHOUT ANY WARRANTY; without even the implied warranty of\n"
        "MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the\n"
        "GNU General Public License for more details.\n"
        "\n"
        "Repository: https://github.com/TXA-ISA/asm-txa\n",
        ASM_TXA_VERSION);
}

static char *read_file(const char *path, int *out_len) {
    struct stat st;
    if (stat(path, &st) == 0 && S_ISDIR(st.st_mode)) {
        fprintf(stderr, "%s: is a directory\n", path);
        return NULL;
    }
    FILE *f = fopen(path, "rb");
    if (!f) { perror(path); return NULL; }
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (len < 0) { fclose(f); return NULL; }
    char *buf = malloc((size_t)(len + 1));
    if (!buf) { fclose(f); return NULL; }
    size_t n = fread(buf, 1, (size_t)len, f);
    fclose(f);
    buf[n] = '\0';
    *out_len = (int)n;
    return buf;
}

int main(int argc, char **argv) {
    const char *input_path = NULL;
    const char *output_path = "out.bin";
    const char *isa_name = "txa16-1";
    output_format_t out_fmt = OUT_BIN;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            usage(argv[0]);
            return 0;
        } else if (strcmp(argv[i], "--version") == 0) {
            print_version();
            return 0;
        } else if (strcmp(argv[i], "--about") == 0) {
            print_about();
            return 0;
        } else if (strcmp(argv[i], "-o") == 0) {
            if (++i >= argc) { fprintf(stderr, "-o requires argument\n"); return 1; }
            output_path = argv[i];
        } else if (strcmp(argv[i], "-f") == 0) {
            if (++i >= argc) { fprintf(stderr, "-f requires argument\n"); return 1; }
            out_fmt = output_parse_format(argv[i]);
            if ((int)out_fmt < 0) {
                fprintf(stderr, "unknown output format '%s'\n", argv[i]);
                return 1;
            }
        } else if (strcmp(argv[i], "--isa") == 0) {
            if (++i >= argc) { fprintf(stderr, "--isa requires argument\n"); return 1; }
            isa_name = argv[i];
        } else if (argv[i][0] == '-') {
            fprintf(stderr, "unknown option '%s'\n", argv[i]);
            return 1;
        } else {
            if (input_path) {
                fprintf(stderr, "multiple input files not supported\n");
                return 1;
            }
            input_path = argv[i];
        }
    }

    if (!input_path) {
        usage(argv[0]);
        return 1;
    }

    const isa_desc_t *isa = isa_find(isa_name);
    if (!isa) {
        fprintf(stderr, "unknown ISA '%s'\n", isa_name);
        return 1;
    }

    int src_len;
    char *src = read_file(input_path, &src_len);
    if (!src) return 1;

    if (src_len == 0) {
        fprintf(stderr, "%s: empty file\n", input_path);
        free(src);
        return 1;
    }

    error_set_file(input_path);

    stmt_list_t *sl = parse_file(src, src_len, isa);
    free(src);

    if (error_count() > 0) {
        stmt_list_free(sl);
        return 1;
    }

    sym_table_t *syms = sym_table_new();
    code_buf_t code = codegen_run(sl, isa, syms);
    stmt_list_free(sl);
    sym_table_free(syms);

    if (error_count() > 0 || !code.data) {
        fprintf(stderr, "assembly failed\n");
        return 1;
    }

    if (output_write(&code, output_path, out_fmt) < 0) {
        code_buf_free(&code);
        return 1;
    }

    code_buf_free(&code);
    return 0;
}