#include "basics.h"
#include "page.h"
#include "pdfimport.h"
#include "usvg/svgparser.h"

#if PLATFORM_LINUX || PLATFORM_ANDROID
#include <mupdf/fitz.h>
#include <mupdf/fitz/output-svg.h>

bool importPdfPages(const char* filename, std::vector<Page*>* pages, std::string* error)
{
  fz_context* ctx = fz_new_context(NULL, NULL, FZ_STORE_DEFAULT);
  if(!ctx) {
    *error = "Could not create the PDF import context.";
    return false;
  }

  fz_document* document = NULL;
  bool ok = false;
  fz_try(ctx) {
    fz_register_document_handlers(ctx);
    document = fz_open_document(ctx, filename);
    int count = fz_count_pages(ctx, document);
    if(count < 1)
      fz_throw(ctx, FZ_ERROR_GENERIC, "PDF contains no pages");

    for(int ii = 0; ii < count; ++ii) {
      fz_page* pdfPage = NULL;
      fz_buffer* buffer = NULL;
      fz_output* output = NULL;
      fz_device* device = NULL;
      fz_try(ctx) {
        pdfPage = fz_load_page(ctx, document, ii);
        fz_rect bounds = fz_bound_page(ctx, pdfPage);
        buffer = fz_new_buffer(ctx, 0);
        output = fz_new_output_with_buffer(ctx, buffer);
        // Paths preserve text appearance without relying on fonts installed on the device.
        device = fz_new_svg_device(ctx, output, bounds.x1 - bounds.x0, bounds.y1 - bounds.y0,
            FZ_SVG_TEXT_AS_PATH, 0);
        fz_run_page(ctx, pdfPage, device, fz_translate(-bounds.x0, -bounds.y0), NULL);
        fz_close_device(ctx, device);

        unsigned char* data = NULL;
        size_t size = fz_buffer_storage(ctx, buffer, &data);
        SvgDocument* svg = SvgParser().parseString((const char*)data, size);
        Page* page = new Page;
        if(!svg || !page->loadSVG(svg)) {
          delete page;
          fz_throw(ctx, FZ_ERROR_GENERIC, "could not parse generated SVG for page %d", ii + 1);
        }
        // Imported PDF content is a vector background, not editable Write ink.
        page->contentToRuling();
        pages->push_back(page);
      }
      fz_always(ctx) {
        fz_drop_device(ctx, device);
        fz_drop_output(ctx, output);
        fz_drop_buffer(ctx, buffer);
        fz_drop_page(ctx, pdfPage);
      }
      fz_catch(ctx) {
        fz_rethrow(ctx);
      }
    }
    ok = true;
  }
  fz_always(ctx) {
    fz_drop_document(ctx, document);
  }
  fz_catch(ctx) {
    *error = fz_caught_message(ctx);
  }
  fz_drop_context(ctx);

  if(!ok) {
    for(Page* page : *pages)
      delete page;
    pages->clear();
  }
  return ok;
}
#else
bool importPdfPages(const char*, std::vector<Page*>*, std::string* error)
{
  *error = "PDF import is not available on this platform.";
  return false;
}
#endif
