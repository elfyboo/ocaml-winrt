exception Winrt_error of int32 * string

let () = Callback.register_exception "Winrt_runtime.Winrt_error" (Winrt_error (0l, ""))

type apartment =
  | Single_threaded
  | Multi_threaded

type inspectable

external init : apartment -> unit = "caml_winrt_init"
external uninit : unit -> unit = "caml_winrt_uninit"
external string_to_hstring : string -> nativeint = "caml_winrt_string_to_hstring"
external hstring_to_string : nativeint -> string = "caml_winrt_hstring_to_string"
external delete_hstring : nativeint -> unit = "caml_winrt_delete_hstring"

external get_activation_factory
  :  string
  -> string
  -> inspectable
  = "caml_winrt_get_activation_factory"
