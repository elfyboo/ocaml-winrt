open Yojson.Basic.Util

let version = "0.1.0"

type param =
  { name : string
  ; typ : string
  ; is_out : bool
  }

type method_def =
  { raw_name : string
  ; unique_name : string
  ; vtable_slot : int
  ; return_type : string
  ; parameters : param list
  }

type type_def =
  { ns : string
  ; name : string
  ; kind : string
  ; guid : string option
  ; methods : method_def list
  }

let parse_param json =
  { name = json |> member "name" |> to_string
  ; typ = json |> member "type" |> to_string
  ; is_out = json |> member "is_out" |> to_bool
  }
;;

let parse_methods json_list =
  let counts = Hashtbl.create 16 in
  List.map
    (fun json ->
       let raw_name = json |> member "name" |> to_string in
       let n = Option.value (Hashtbl.find_opt counts raw_name) ~default:0 in
       Hashtbl.replace counts raw_name (n + 1);
       let unique_name = if n = 0 then raw_name else Printf.sprintf "%s_%d" raw_name n in
       { raw_name
       ; unique_name
       ; vtable_slot = json |> member "vtable_slot" |> to_int
       ; return_type = json |> member "return_type" |> to_string
       ; parameters = json |> member "parameters" |> to_list |> List.map parse_param
       })
    json_list
;;

let parse_type json =
  { ns = json |> member "ns" |> to_string
  ; name = json |> member "name" |> to_string
  ; kind = json |> member "kind" |> to_string
  ; guid = json |> member "guid" |> to_string_option
  ; methods = json |> member "methods" |> to_list |> parse_methods
  }
;;

let load_types path =
  let json = Yojson.Basic.from_file path in
  json |> member "types" |> to_list |> List.map parse_type
;;

let c_type_of = function
  | "String" -> Some "HSTRING"
  | "Int32" -> Some "int32_t"
  | "Boolean" -> Some "boolean"
  | "Double" -> Some "double"
  | "Windows.Foundation.Uri" -> Some "IInspectable *"
  | _ -> None
;;

let is_supported_method m =
  let ret_ok = m.return_type = "Void" || c_type_of m.return_type <> None in
  let params_ok =
    List.for_all (fun p -> (not p.is_out) && c_type_of p.typ <> None) m.parameters
  in
  ret_ok && params_ok
;;

let emit_c_vtbl buf td =
  Printf.bprintf buf "typedef struct %sVtbl {\n" td.name;
  Printf.bprintf
    buf
    "    HRESULT (STDMETHODCALLTYPE *QueryInterface)(void *This, REFIID riid, void \
     **ppvObject);\n";
  Printf.bprintf buf "    ULONG   (STDMETHODCALLTYPE *AddRef)(void *This);\n";
  Printf.bprintf buf "    ULONG   (STDMETHODCALLTYPE *Release)(void *This);\n";
  Printf.bprintf
    buf
    "    HRESULT (STDMETHODCALLTYPE *GetIids)(void *This, ULONG *iidCount, IID **iids);\n";
  Printf.bprintf
    buf
    "    HRESULT (STDMETHODCALLTYPE *GetRuntimeClassName)(void *This, HSTRING *className);\n";
  Printf.bprintf
    buf
    "    HRESULT (STDMETHODCALLTYPE *GetTrustLevel)(void *This, TrustLevel *trustLevel);\n";
  List.iter
    (fun m ->
       let args =
         "void *This"
         :: (List.map
               (fun p ->
                  let ct = Option.value (c_type_of p.typ) ~default:"void *" in
                  Printf.sprintf "%s %s" ct p.name)
               m.parameters
             @
             match c_type_of m.return_type with
             | Some ct -> [ Printf.sprintf "%s *out_val" ct ]
             | None -> [])
       in
       Printf.bprintf
         buf
         "    HRESULT (STDMETHODCALLTYPE *%s)(%s);\n"
         m.unique_name
         (String.concat ", " args))
    td.methods;
  Printf.bprintf buf "} %sVtbl;\n\n" td.name;
  Printf.bprintf
    buf
    "typedef struct %s { %sVtbl *lpVtbl; } %s;\n\n"
    td.name
    td.name
    td.name
;;

let emit_c_stub buf td m =
  let stub_name = Printf.sprintf "caml_winrt_%s_%s" td.name m.unique_name in
  let ml_params =
    "value v_self" :: List.map (fun (p : param) -> "value v_" ^ p.name) m.parameters
  in
  Printf.bprintf buf "CAMLprim value %s(%s) {\n" stub_name (String.concat ", " ml_params);
  Printf.bprintf
    buf
    "    CAMLparam%d(%s);\n"
    (List.length ml_params)
    (String.concat
       ", "
       ("v_self" :: List.map (fun (p : param) -> "v_" ^ p.name) m.parameters));
  Printf.bprintf buf "    %s *self = (%s *)Inspectable_val(v_self);\n" td.name td.name;
  List.iter
    (fun p ->
       match p.typ with
       | "String" ->
         Printf.bprintf
           buf
           "    HSTRING c_%s = caml_winrt_utf8_to_hstring(String_val(v_%s));\n"
           p.name
           p.name
       | "Int32" ->
         Printf.bprintf buf "    int32_t c_%s = Int32_val(v_%s);\n" p.name p.name
       | "Boolean" ->
         Printf.bprintf buf "    boolean c_%s = Bool_val(v_%s) ? 1 : 0;\n" p.name p.name
       | "Double" ->
         Printf.bprintf buf "    double c_%s = Double_val(v_%s);\n" p.name p.name
       | "Windows.Foundation.Uri" ->
         Printf.bprintf
           buf
           "    IInspectable *c_%s = Inspectable_val(v_%s);\n"
           p.name
           p.name
       | _ -> ())
    m.parameters;
  let call_args =
    "self"
    :: (List.map (fun (p : param) -> "c_" ^ p.name) m.parameters
        @ if m.return_type <> "Void" then [ "&out_val" ] else [])
  in
  (match c_type_of m.return_type with
   | Some ct -> Printf.bprintf buf "    %s out_val = 0;\n" ct
   | None -> ());
  Printf.bprintf
    buf
    "    HRESULT hr = self->lpVtbl->%s(%s);\n"
    m.unique_name
    (String.concat ", " call_args);
  List.iter
    (fun p ->
       if p.typ = "String"
       then Printf.bprintf buf "    WindowsDeleteString(c_%s);\n" p.name)
    m.parameters;
  Printf.bprintf buf "    CHECK_HR(hr);\n";
  (match m.return_type with
   | "Void" -> Printf.bprintf buf "    CAMLreturn(Val_unit);\n"
   | "String" ->
     Printf.bprintf buf "    value v_ret = caml_winrt_hstring_to_ocaml(out_val);\n";
     Printf.bprintf buf "    WindowsDeleteString(out_val);\n";
     Printf.bprintf buf "    CAMLreturn(v_ret);\n"
   | "Int32" -> Printf.bprintf buf "    CAMLreturn(caml_copy_int32(out_val));\n"
   | "Boolean" -> Printf.bprintf buf "    CAMLreturn(Val_bool(out_val));\n"
   | "Double" -> Printf.bprintf buf "    CAMLreturn(caml_copy_double(out_val));\n"
   | "Windows.Foundation.Uri" ->
     Printf.bprintf buf "    CAMLreturn(caml_winrt_wrap_inspectable(out_val));\n"
   | _ -> Printf.bprintf buf "    CAMLreturn(Val_unit);\n");
  Printf.bprintf buf "}\n\n"
;;

let ocaml_type_of = function
  | "Void" -> "unit"
  | "String" -> "string"
  | "Int32" -> "int32"
  | "Boolean" -> "bool"
  | "Double" -> "float"
  | "Windows.Foundation.Uri" -> "Winrt_runtime.inspectable"
  | _ -> "unit"
;;

let emit_ml_module buf td =
  Printf.bprintf buf "module %s = struct\n" td.name;
  (match td.guid with
   | Some g -> Printf.bprintf buf "  let iid = %S\n" g
   | None -> ());
  List.iter
    (fun m ->
       if is_supported_method m
       then (
         let sig_parts =
           "Winrt_runtime.inspectable"
           :: (List.map (fun p -> ocaml_type_of p.typ) m.parameters
               @ [ ocaml_type_of m.return_type ])
         in
         let fn_name = String.uncapitalize_ascii m.unique_name in
         let stub_name = Printf.sprintf "caml_winrt_%s_%s" td.name m.unique_name in
         Printf.bprintf
           buf
           "  external %s : %s = %S\n"
           fn_name
           (String.concat " -> " sig_parts)
           stub_name))
    td.methods;
  Printf.bprintf buf "end\n\n"
;;

let generate ~json_path ~out_ml ~out_c =
  let types =
    load_types json_path
    |> List.filter (fun td ->
      td.name = "IUriRuntimeClass" || td.name = "IUriRuntimeClassFactory")
  in
  let c_buf = Buffer.create 4096 in
  let ml_buf = Buffer.create 4096 in
  Buffer.add_string c_buf "#include \"winrt_runtime.h\"\n\n";
  List.iter
    (fun td ->
       emit_c_vtbl c_buf td;
       List.iter
         (fun m -> if is_supported_method m then emit_c_stub c_buf td m)
         td.methods;
       emit_ml_module ml_buf td)
    types;
  Out_channel.with_open_text out_c (fun oc -> output_string oc (Buffer.contents c_buf));
  Out_channel.with_open_text out_ml (fun oc -> output_string oc (Buffer.contents ml_buf))
;;
