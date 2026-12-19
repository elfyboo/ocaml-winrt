#ifndef WINRT_RUNTIME_H
#define WINRT_RUNTIME_H

#define CAML_NAME_SPACE
#include <caml/alloc.h>
#include <caml/callback.h>
#include <caml/custom.h>
#include <caml/fail.h>
#include <caml/memory.h>
#include <caml/mlvalues.h>


#include <inspectable.h>
#include <roapi.h>
#include <windows.h>
#include <winstring.h>


#define Inspectable_val(v) (*((IInspectable **)Data_custom_val(v)))

void caml_winrt_raise_hr(HRESULT hr);
value caml_winrt_wrap_inspectable(IInspectable *ptr);
HSTRING caml_winrt_utf8_to_hstring(const char *utf8, size_t utf8_len);
value caml_winrt_hstring_to_ocaml(HSTRING hs);

#define CHECK_HR(hr)                                                           \
  do {                                                                         \
    HRESULT _hr = (hr);                                                        \
    if (FAILED(_hr))                                                           \
      caml_winrt_raise_hr(_hr);                                                \
  } while (0)

#endif
