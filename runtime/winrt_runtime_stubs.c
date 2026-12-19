#include "winrt_runtime.h"

CAMLprim value caml_winrt_hstring_probe(value v_unit) {
    CAMLparam1(v_unit);
    static const wchar_t text[] = L"WinRT";
    HSTRING hs = NULL;

    HRESULT hr = WindowsCreateString(text, 5, &hs);
    if (FAILED(hr)) {
        caml_failwith("WindowsCreateString failed");
    }
    if (hs == NULL) {
        caml_failwith("WindowsCreateString returned a null HSTRING");
    }

    hr = WindowsDeleteString(hs);
    if (FAILED(hr)) {
        caml_failwith("WindowsDeleteString failed");
    }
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