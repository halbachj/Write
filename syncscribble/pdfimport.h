#pragma once

#include <string>
#include <vector>

class Page;

// Converts every PDF page with MuPDF's SVG device. The caller owns returned pages.
bool importPdfPages(const char* filename, std::vector<Page*>* pages, std::string* error);
