let () = Printf.printf "ocaml-winrt-gen %s ready\n" Winrt_gen.Codegen.version

let () =
  if Array.length Sys.argv < 4
  then (
    prerr_endline "Usage: ocaml-winrt-gen <input.json> <out.ml> <out.c>";
    exit 1);
  Winrt_gen.Codegen.generate
    ~json_path:Sys.argv.(1)
    ~out_ml:Sys.argv.(2)
    ~out_c:Sys.argv.(3);
  print_endline "Generated WinRT bindings successfully."
;;
