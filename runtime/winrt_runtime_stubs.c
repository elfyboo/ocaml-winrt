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


static void raise_winrt_error(HRESULT hr) {
  char *msg_buf = NULL;
  FormatMessageA(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
                     FORMAT_MESSAGE_IGNORE_INSERTS,
                 NULL, (DWORD)hr, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
                 (LPSTR)&msg_buf, 0, NULL);

  CAMLparam0();
  CAMLlocal2(v_hr, v_msg);
  v_hr = caml_copy_int32((int32_t)hr);
  v_msg = caml_copy_string(msg_buf ? msg_buf : "Unknown WinRT error");
  if (msg_buf)
    LocalFree(msg_buf);

  const value *exn = caml_named_value("Winrt_runtime.Winrt_error");
  if (exn != NULL) {
    value args[2] = {v_hr, v_msg};
    caml_raise_with_args(*exn, 2, args);
  } else {
    caml_failwith("WinRT error");
  }
  CAMLreturn0;
}

#define CHECK_HR(hr)                                                           \
  do {                                                                         \
    HRESULT _hr = (hr);                                                        \
    if (FAILED(_hr))                                                           \
      raise_winrt_error(_hr);                                                  \
  } while (0)

/* GC Custom Block for IInspectable* */
#define Inspectable_val(v) (*((IInspectable **)Data_custom_val(v)))

static void finalize_inspectable(value v) {
  IInspectable *ptr = Inspectable_val(v);
  if (ptr != NULL) {
    ptr->lpVtbl->Release(ptr);
  }
}

static struct custom_operations inspectable_ops = {
    "winrt.inspectable",        finalize_inspectable,
    custom_compare_default,     custom_hash_default,
    custom_serialize_default,   custom_deserialize_default,
    custom_compare_ext_default, custom_fixed_length_default};

value caml_winrt_wrap_inspectable(IInspectable *ptr) {
  CAMLparam0();
  CAMLlocal1(v);
  v = caml_alloc_custom(&inspectable_ops, sizeof(IInspectable *), 0, 1);
  Inspectable_val(v) = ptr;
  CAMLreturn(v);
}

/* Apartment Init */
CAMLprim value caml_winrt_init(value v_apt) {
  CAMLparam1(v_apt);
  RO_INIT_TYPE type =
      (Int_val(v_apt) == 0) ? RO_INIT_SINGLETHREADED : RO_INIT_MULTITHREADED;
  HRESULT hr = RoInitialize(type);
  if (hr != S_OK && hr != S_FALSE && hr != RPC_E_CHANGED_MODE) {
    CHECK_HR(hr);
  }
  CAMLreturn(Val_unit);
}

CAMLprim value caml_winrt_uninit(value v_unit) {
  CAMLparam1(v_unit);
  RoUninitialize();
  CAMLreturn(Val_unit);
}

/* HSTRING Marshaling (UTF-8 <-> UTF-16) */
static HSTRING utf8_to_hstring_raw(const char *utf8) {
  int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8, -1, NULL, 0);
  if (wlen <= 0)
    raise_winrt_error(E_INVALIDARG);
  wchar_t *wbuf = (wchar_t *)malloc(wlen * sizeof(wchar_t));
  MultiByteToWideChar(CP_UTF8, 0, utf8, -1, wbuf, wlen);

  HSTRING hs = NULL;
  HRESULT hr = WindowsCreateString(wbuf, (UINT32)(wlen - 1), &hs);
  free(wbuf);
  CHECK_HR(hr);
  return hs;
}

CAMLprim value caml_winrt_string_to_hstring(value v_str) {
  CAMLparam1(v_str);
  HSTRING hs = utf8_to_hstring_raw(String_val(v_str));
  CAMLreturn(caml_copy_nativeint((intnat)hs));
}

CAMLprim value caml_winrt_hstring_to_string(value v_hs) {
  CAMLparam1(v_hs);
  CAMLlocal1(v_res);
  HSTRING hs = (HSTRING)Nativeint_val(v_hs);
  UINT32 wlen = 0;
  const wchar_t *wbuf = WindowsGetStringRawBuffer(hs, &wlen);
  if (wlen == 0) {
    v_res = caml_copy_string("");
    CAMLreturn(v_res);
  }
  int ulen =
      WideCharToMultiByte(CP_UTF8, 0, wbuf, (int)wlen, NULL, 0, NULL, NULL);
  v_res = caml_alloc_string(ulen);
  WideCharToMultiByte(CP_UTF8, 0, wbuf, (int)wlen, (char *)Bytes_val(v_res),
                      ulen, NULL, NULL);
  CAMLreturn(v_res);
}

CAMLprim value caml_winrt_delete_hstring(value v_hs) {
  CAMLparam1(v_hs);
  HSTRING hs = (HSTRING)Nativeint_val(v_hs);
  CHECK_HR(WindowsDeleteString(hs));
  CAMLreturn(Val_unit);
}

/* Activation Factory */
CAMLprim value caml_winrt_get_activation_factory(value v_class_id,
                                                 value v_iid_str) {
  CAMLparam2(v_class_id, v_iid_str);
  HSTRING hs_class = utf8_to_hstring_raw(String_val(v_class_id));

  IID iid;
  int wlen =
      MultiByteToWideChar(CP_UTF8, 0, String_val(v_iid_str), -1, NULL, 0);
  wchar_t *wiid = (wchar_t *)malloc(wlen * sizeof(wchar_t));
  MultiByteToWideChar(CP_UTF8, 0, String_val(v_iid_str), -1, wiid, wlen);
  HRESULT hr_iid = IIDFromString(wiid, &iid);
  free(wiid);
  if (FAILED(hr_iid)) {
    WindowsDeleteString(hs_class);
    raise_winrt_error(hr_iid);
  }

  IInspectable *factory = NULL;
  HRESULT hr = RoGetActivationFactory(hs_class, &iid, (void **)&factory);
  WindowsDeleteString(hs_class);
  CHECK_HR(hr);

  CAMLreturn(caml_winrt_wrap_inspectable(factory));
}
