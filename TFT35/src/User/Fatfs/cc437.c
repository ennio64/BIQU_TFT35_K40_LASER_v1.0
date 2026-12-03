/* ASCII-only Unicode/OEM converter for the K40 firmware. */
#include "ff.h"

#if !_USE_LFN || _CODE_PAGE != 437
#error This file requires LFN and code page 437.
#endif

WCHAR ff_convert(WCHAR src, UINT dir)
{
  (void)dir;
  return (src < 0x80) ? src : 0;
}

WCHAR ff_wtoupper(WCHAR chr)
{
  if (chr >= 'a' && chr <= 'z')
    return (WCHAR)(chr - ('a' - 'A'));
  return chr;
}
