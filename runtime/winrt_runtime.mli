exception Winrt_error of int32 * string
(** An HRESULT and its formatted system error message. *)

val init : multithreaded:bool -> unit
val uninit : unit -> unit

(** A Windows Runtime [HSTRING] handle.

    Values of this type own one HSTRING reference. The caller must release it
    with [delete_hstring]; handles are not managed by the OCaml GC. *)
type hstring

val string_to_hstring : string -> hstring
(** [string_to_hstring value] creates an HSTRING containing the UTF-16
    equivalent of the UTF-8 string [value]. Embedded NUL bytes are preserved.

    Raises [Invalid_argument] if [value] is not well-formed UTF-8 and
    [Winrt_error] if [WindowsCreateString] fails. *)

val hstring_to_string : hstring -> string
(** [hstring_to_string handle] decodes the complete contents of [handle] as
    UTF-8. Embedded NUL bytes are preserved. The handle remains valid.

    Raises [Invalid_argument] if the HSTRING contains an unpaired UTF-16
    surrogate and [Winrt_error] if [WindowsGetStringRawBuffer] or the
    conversion fails. *)

val delete_hstring : hstring -> unit
(** [delete_hstring handle] releases the HSTRING reference by calling
    [WindowsDeleteString]. Do not use [handle] after this call.

    Raises [Winrt_error] if [WindowsDeleteString] fails. *)
