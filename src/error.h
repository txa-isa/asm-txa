// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2024 AnmiTaliDev <anmitalidev@nuros.org>
#ifndef ERROR_H
#define ERROR_H

void error_set_file(const char *filename);
void error_report(int line, const char *fmt, ...);
void error_fatal(int line, const char *fmt, ...);
int error_count(void);
void error_reset(void);

#endif