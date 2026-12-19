#include "winrt_runtime.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

static char *winrt_format_hresult(HRESULT hr) {
    LPWSTR wmsg = NULL;
    DWORD wlen;
    int ulen;
    char *utf8;

    wlen = FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER |
                              FORMAT_MESSAGE_FROM_SYSTEM |
                              FORMAT_MESSAGE_IGNORE_INSERTS,
                          NULL, (DWORD)hr,
                          MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
                          (LPWSTR)&wmsg, 0, NULL);
    if (wlen == 0) {
        return NULL;
    }
    while (wlen > 0 && (wmsg[wlen - 1] == L'\r' || wmsg[wlen - 1] == L'\n' ||
                        wmsg[wlen - 1] == L' ' || wmsg[wlen - 1] == L'.')) {
        wlen--;
    }
    ulen = WideCharToMultiByte(CP_UTF8, 0, wmsg, (int)wlen, NULL, 0, NULL,
                               NULL);
    if (ulen <= 0) {
        LocalFree(wmsg);
        return NULL;
    }
    utf8 = (char *)malloc((size_t)ulen + 1);
    if (utf8 == NULL) {
        LocalFree(wmsg);
        return NULL;
    }
    WideCharToMultiByte(CP_UTF8, 0, wmsg, (int)wlen, utf8, ulen, NULL, NULL);
    utf8[ulen] = '\0';
    LocalFree(wmsg);
    return utf8;
}

void caml_winrt_raise_hr(HRESULT hr) {
    CAMLparam0();
    CAMLlocal2(v_code, v_message);
    char *formatted;
    char fallback[64];
    const value *exn;
    value args[2];

    formatted = winrt_format_hresult(hr);
    if (formatted == NULL) {
        snprintf(fallback, sizeof(fallback), "HRESULT 0x%08lX",
                 (unsigned long)hr);
    }
    v_code = caml_copy_int32((int32_t)hr);
    v_message = caml_copy_string(formatted != NULL ? formatted : fallback);
    free(formatted);

    exn = caml_named_value("Winrt_runtime.Winrt_error");
    if (exn == NULL) {
        caml_failwith("WinRT HRESULT failure (Winrt_error is not registered)");
    }
    args[0] = v_code;
    args[1] = v_message;
    caml_raise_with_args(*exn, 2, args);
    CAMLreturn0;
}

static void winrt_raise_win32(DWORD error) {
    HRESULT hr = HRESULT_FROM_WIN32(error);
    if (hr == S_OK) {
        hr = E_FAIL;
    }
    caml_winrt_raise_hr(hr);
}

static wchar_t *winrt_utf8_to_utf16(const char *utf8, size_t utf8_len,
                                    int *utf16_len) {
    int wlen;
    wchar_t *wbuf;

    if (utf8_len > (size_t)INT_MAX) {
        caml_invalid_argument(
            "Winrt_runtime.string_to_hstring: input is too large");
    }
    if (utf8_len == 0) {
        *utf16_len = 0;
        return NULL;
    }

    wlen = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8,
                               (int)utf8_len, NULL, 0);
    if (wlen == 0) {
        DWORD error = GetLastError();
        if (error == ERROR_NO_UNICODE_TRANSLATION) {
            caml_invalid_argument(
                "Winrt_runtime.string_to_hstring: input is not valid UTF-8");
        }
        winrt_raise_win32(error);
    }

    wbuf = (wchar_t *)malloc((size_t)wlen * sizeof(wchar_t));
    if (wbuf == NULL) {
        caml_raise_out_of_memory();
    }
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8,
                            (int)utf8_len, wbuf, wlen) == 0) {
        DWORD error = GetLastError();
        free(wbuf);
        winrt_raise_win32(error);
    }
    *utf16_len = wlen;
    return wbuf;
}

HSTRING caml_winrt_utf8_to_hstring(const char *utf8, size_t utf8_len) {
    static const wchar_t empty[] = L"";
    int wlen = 0;
    wchar_t *wbuf = winrt_utf8_to_utf16(utf8, utf8_len, &wlen);
    HSTRING hs = NULL;
    HRESULT hr =
        WindowsCreateString(wbuf != NULL ? wbuf : empty, (UINT32)wlen, &hs);
    free(wbuf);
    CHECK_HR(hr);
    return hs;
}

value caml_winrt_hstring_to_ocaml(HSTRING hs) {
    CAMLparam0();
    CAMLlocal1(v_result);
    UINT32 wlen = 0;
    const wchar_t *wbuf;
    int ulen;

    if (hs == NULL) {
        CAMLreturn(caml_copy_string(""));
    }
    wbuf = WindowsGetStringRawBuffer(hs, &wlen);
    if (wlen == 0) {
        CAMLreturn(caml_copy_string(""));
    }
    if (wlen > (UINT32)INT_MAX) {
        caml_invalid_argument(
            "Winrt_runtime.hstring_to_string: HSTRING is too large");
    }

    ulen = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wbuf, (int)wlen,
                               NULL, 0, NULL, NULL);
    if (ulen == 0) {
        DWORD error = GetLastError();
        if (error == ERROR_NO_UNICODE_TRANSLATION) {
            caml_invalid_argument(
                "Winrt_runtime.hstring_to_string: HSTRING contains an "
                "unpaired UTF-16 surrogate");
        }
        winrt_raise_win32(error);
    }

    v_result = caml_alloc_string((mlsize_t)ulen);
    if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wbuf, (int)wlen,
                            (char *)Bytes_val(v_result), ulen, NULL, NULL) ==
        0) {
        DWORD error = GetLastError();
        winrt_raise_win32(error);
    }
    CAMLreturn(v_result);
}

CAMLprim value caml_winrt_init(value v_multithreaded) {
    CAMLparam1(v_multithreaded);
    RO_INIT_TYPE init_type =
        Bool_val(v_multithreaded) ? RO_INIT_MULTITHREADED : RO_INIT_SINGLETHREADED;
    HRESULT hr = RoInitialize(init_type);
    if (hr != S_OK && hr != S_FALSE) {
        caml_winrt_raise_hr(hr);
    }
    CAMLreturn(Val_unit);
}

CAMLprim value caml_winrt_uninit(value v_unit) {
    CAMLparam1(v_unit);
    RoUninitialize();
    CAMLreturn(Val_unit);
}

CAMLprim value caml_winrt_string_to_hstring(value v_string) {
    CAMLparam1(v_string);
    HSTRING hs = caml_winrt_utf8_to_hstring(
        String_val(v_string), caml_string_length(v_string));
    CAMLreturn(caml_copy_nativeint((intnat)hs));
}

CAMLprim value caml_winrt_hstring_to_string(value v_hstring) {
    CAMLparam1(v_hstring);
    HSTRING hs = (HSTRING)Nativeint_val(v_hstring);
    CAMLreturn(caml_winrt_hstring_to_ocaml(hs));
}

CAMLprim value caml_winrt_delete_hstring(value v_hstring) {
    CAMLparam1(v_hstring);
    HSTRING hs = (HSTRING)Nativeint_val(v_hstring);
    if (hs != NULL) {
        CHECK_HR(WindowsDeleteString(hs));
    }
    CAMLreturn(Val_unit);
}
