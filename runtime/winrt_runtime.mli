exception Winrt_error of int32 * string

type apartment =
  | Single_threaded
  | Multi_threaded

(** GC-managed COM [IInspectable*] pointer. Automatically calls [Release()] when collected. *)
type inspectable

val init : apartment -> unit
val uninit : unit -> unit
val string_to_hstring : string -> nativeint
val hstring_to_string : nativeint -> string
val delete_hstring : nativeint -> unit

(** [get_activation_factory class_id iid_str] activates a WinRT static factory. *)
val get_activation_factory : string -> string -> inspectable
