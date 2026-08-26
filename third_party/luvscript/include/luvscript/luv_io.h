#ifndef LUV_IO_H
#define LUV_IO_H

#include "luv_api.h"

LUV_BEGIN_DECLS

LUV_API luv_result luv_io_write_bytes(luv_writer w, const char* bytes, luv_size len);
LUV_API luv_result luv_io_write_cstr(luv_writer w, const char* s);
LUV_API luv_result luv_io_write_str(luv_writer w, luv_str s);
LUV_API luv_result luv_io_write_char(luv_writer w, char ch);
LUV_API luv_result luv_io_write_int(luv_writer w, luv_int value);
LUV_API luv_result luv_io_write_fixed(luv_writer w, luv_fixed value, int decimals);
LUV_API luv_result luv_io_write_value(luv_writer w, luv_value value);

LUV_END_DECLS

#endif
