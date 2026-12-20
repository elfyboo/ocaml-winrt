#include "winrt_runtime.h"
#include <stdlib.h>

CAMLprim value caml_winrt_hstring_probe(value v_string) {
    CAMLparam1(v_string);
    const char *src = String_val(v_string);
    int src_len = (int)caml_string_length(v_string);
    int wlen = 0;
    if (src_len > 0) {
        wlen = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, src, src_len, NULL, 0);
        if (wlen == 0) caml_failwith("MultiByteToWideChar sizing failed");
    }
    wchar_t *wbuf = wlen > 0 ? malloc((size_t)wlen * sizeof(wchar_t)) : NULL;
    if (wlen > 0 && wbuf == NULL) caml_raise_out_of_memory();
    if (wlen > 0 &&
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, src, src_len, wbuf, wlen) == 0) {
        free(wbuf);
        caml_failwith("MultiByteToWideChar conversion failed");
    }
    HSTRING hs = NULL;
    HRESULT hr = WindowsCreateString(wbuf, (UINT32)wlen, &hs);
    free(wbuf);
    if (FAILED(hr)) caml_failwith("WindowsCreateString failed");
    hr = WindowsDeleteString(hs);
    if (FAILED(hr)) caml_failwith("WindowsDeleteString failed");
    CAMLreturn(Val_unit);
}

CAMLprim value caml_winrt_init(value v_multithreaded) {
    CAMLparam1(v_multithreaded);
    RO_INIT_TYPE init_type =
        Bool_val(v_multithreaded) ? RO_INIT_MULTITHREADED : RO_INIT_SINGLETHREADED;
    HRESULT hr = RoInitialize(init_type);
    if (hr != S_OK && hr != S_FALSE) {
        caml_failwith("RoInitialize failed");
    }
    CAMLreturn(Val_unit);
}

CAMLprim value caml_winrt_uninit(value v_unit) {
    CAMLparam1(v_unit);
    RoUninitialize();
    CAMLreturn(Val_unit);
}