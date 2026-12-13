#ifndef REPORT_H
#define REPORT_H

#include "ranking.h"

int save_report(const char *path, const char *query, const SearchResult *results, int count, const Document *docs);

#endif
