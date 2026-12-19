exception Winrt_error of int32 * string

let () =
  Callback.register_exception "Winrt_runtime.Winrt_error" (Winrt_error (0l, ""))
;;

type hstring = nativeint

external init : multithreaded:bool -> unit = "caml_winrt_init"
external uninit : unit -> unit = "caml_winrt_uninit"

external string_to_hstring : string -> hstring = "caml_winrt_string_to_hstring"
external hstring_to_string : hstring -> string = "caml_winrt_hstring_to_string"
external delete_hstring : hstring -> unit = "caml_winrt_delete_hstring"
