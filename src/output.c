// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024 AnmiTaliDev <anmitalidev@nuros.org>
#include "output.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

output_format_t output_parse_format(const char *name) {
    if (strcmp(name, "bin") == 0)  return OUT_BIN;
    if (strcmp(name, "hex") == 0)  return OUT_HEX;
    if (strcmp(name, "srec") == 0) return OUT_SREC;
    return (output_format_t)-1;
}

static int write_bin(const code_buf_t *buf, FILE *f) {
    size_t written = fwrite(buf->data, 1, (size_t)buf->len, f);
    return (written == (size_t)buf->len) ? 0 : -1;
}

// Intel HEX record types
#define IHEX_DATA    0x00
#define IHEX_EOF     0x01

static uint8_t ihex_checksum(const uint8_t *data, int len) {
    uint32_t sum = 0;
    for (int i = 0; i < len; i++) sum += data[i];
    return (uint8_t)(((~sum) + 1) & 0xFF);
}

static void write_ihex_record(FILE *f, uint8_t type, uint16_t addr,
                               const uint8_t *data, int dlen) {
    uint8_t hdr[4];
    hdr[0] = (uint8_t)dlen;
    hdr[1] = (uint8_t)(addr >> 8);
    hdr[2] = (uint8_t)(addr & 0xFF);
    hdr[3] = type;

    uint8_t cs_buf[4 + 256];
    memcpy(cs_buf, hdr, 4);
    if (dlen > 0) memcpy(cs_buf + 4, data, (size_t)dlen);
    uint8_t cs = ihex_checksum(cs_buf, 4 + dlen);

    fprintf(f, ":");
    for (int i = 0; i < 4; i++) fprintf(f, "%02X", hdr[i]);
    for (int i = 0; i < dlen; i++) fprintf(f, "%02X", data[i]);
    fprintf(f, "%02X\n", cs);
}

static int write_hex(const code_buf_t *buf, FILE *f) {
    const int record_size = 16;
    int remaining = buf->len;
    int offset = 0;

    while (remaining > 0) {
        int chunk = remaining < record_size ? remaining : record_size;
        uint32_t addr = buf->base_addr + (uint32_t)offset;

        if (addr > 0xFFFF) {
            // Extended linear address record for > 64 KB
            uint8_t upper[2];
            upper[0] = (uint8_t)((addr >> 24) & 0xFF);
            upper[1] = (uint8_t)((addr >> 16) & 0xFF);
            write_ihex_record(f, 0x04, 0, upper, 2);
        }

        write_ihex_record(f, IHEX_DATA, (uint16_t)(addr & 0xFFFF),
                          buf->data + offset, chunk);
        offset += chunk;
        remaining -= chunk;
    }

    write_ihex_record(f, IHEX_EOF, 0, NULL, 0);
    return 0;
}

// Motorola S-record
static uint8_t srec_checksum(const uint8_t *data, int len) {
    uint32_t sum = 0;
    for (int i = 0; i < len; i++) sum += data[i];
    return (uint8_t)(~sum & 0xFF);
}

static void write_srec_record(FILE *f, const uint8_t *data, int dlen,
                               uint32_t addr) {
    // S1: 2-byte address
    int byte_count = 2 + dlen + 1;  // addr(2) + data + checksum(1)
    uint8_t cs_buf[256];
    cs_buf[0] = (uint8_t)byte_count;
    cs_buf[1] = (uint8_t)(addr >> 8);
    cs_buf[2] = (uint8_t)(addr & 0xFF);
    memcpy(cs_buf + 3, data, (size_t)dlen);
    uint8_t cs = srec_checksum(cs_buf, 3 + dlen);

    fprintf(f, "S1%02X%04X", byte_count, (unsigned)(addr & 0xFFFF));
    for (int i = 0; i < dlen; i++) fprintf(f, "%02X", data[i]);
    fprintf(f, "%02X\n", cs);
}

static int write_srec(const code_buf_t *buf, FILE *f) {
    // S0 header record
    const char *header = "asm-txa";
    int hlen = (int)strlen(header);
    uint8_t cs_buf[256];
    cs_buf[0] = (uint8_t)(2 + hlen + 1);
    cs_buf[1] = 0;
    cs_buf[2] = 0;
    memcpy(cs_buf + 3, header, (size_t)hlen);
    uint8_t cs = srec_checksum(cs_buf, 3 + hlen);
    fprintf(f, "S0%02X0000", 2 + hlen + 1);
    for (int i = 0; i < hlen; i++) fprintf(f, "%02X", (unsigned char)header[i]);
    fprintf(f, "%02X\n", cs);

    const int record_size = 16;
    int remaining = buf->len;
    int offset = 0;
    while (remaining > 0) {
        int chunk = remaining < record_size ? remaining : record_size;
        uint32_t addr = buf->base_addr + (uint32_t)offset;
        write_srec_record(f, buf->data + offset, chunk, addr);
        offset += chunk;
        remaining -= chunk;
    }

    // S9 end record (2-byte address entry point = base)
    uint16_t entry = (uint16_t)(buf->base_addr & 0xFFFF);
    uint8_t end_buf[3] = { 3, (uint8_t)(entry >> 8), (uint8_t)(entry & 0xFF) };
    uint8_t end_cs = srec_checksum(end_buf, 3);
    fprintf(f, "S9%02X%04X%02X\n", 3, entry, end_cs);

    return 0;
}

int output_write(const code_buf_t *buf, const char *path, output_format_t fmt) {
    const char *mode = (fmt == OUT_BIN) ? "wb" : "w";
    FILE *f = fopen(path, mode);
    if (!f) {
        perror(path);
        return -1;
    }

    int ret;
    switch (fmt) {
    case OUT_BIN:  ret = write_bin(buf, f); break;
    case OUT_HEX:  ret = write_hex(buf, f); break;
    case OUT_SREC: ret = write_srec(buf, f); break;
    default:       ret = -1; break;
    }

    fclose(f);
    return ret;
}