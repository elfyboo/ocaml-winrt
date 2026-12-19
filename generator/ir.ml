type primitive =
  | Void
  | Boolean
  | Int32
  | UInt32
  | Int64
  | UInt64
  | Single
  | Double
  | HString
  | Guid

type winrt_type =
  | Prim of primitive
  | Named of string
  | ByRef of winrt_type
  | Array of winrt_type
  | Generic of string * winrt_type list

type param =
  { name : string
  ; typ : winrt_type
  ; is_out : bool
  }

type method_def =
  { name : string
  ; vtable_slot : int
  ; is_special : bool
  ; return_type : winrt_type
  ; parameters : param list
  }

type type_kind =
  | Interface
  | Class
  | Enum
  | Struct
  | Delegate

type type_def =
  { ns : string
  ; name : string
  ; kind : type_kind
  ; guid : string option
  ; methods : method_def list
  }
