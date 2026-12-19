#include "winrt_runtime.h"

CAMLprim value caml_winrt_init(value v_multithreaded) {
    CAMLparam1(v_multithreaded);
    RO_INIT_TYPE init_type =
        Bool_val(v_multithreaded) ? RO_INIT_MULTITHREADED : RO_INIT_SINGLETHREADED;
    HRESULT hr = RoInitialize(init_type);
    /* S_OK = initialized; S_FALSE = already initialized on this thread. */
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
