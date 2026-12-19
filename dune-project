(lang dune 3.22)

(name ocaml_winrt)

(generate_opam_files true)

(source
 (github username/reponame))

(authors "Author Name <author@example.com>")

(maintainers "Maintainer Name <maintainer@example.com>")

(license MIT)

(documentation https://url/to/documentation)

(package
 (name winrt_runtime)
 (synopsis "Core C/OCaml runtime for Windows Runtime (WinRT) projections")
 (description
  "Provides COM apartment initialization, HSTRING marshaling, HRESULT error handling, and GC-managed IInspectable pointers for WinRT bindings.")
 (depends
  (ocaml
   (>= 5.1))
  dune)
 (tags
  ("windows" "winrt" "com" "ffi")))

(package
 (name winrt_gen)
 (synopsis "Code generator for OCaml WinRT bindings from .winmd metadata")
 (description
  "Parses ECMA-335 Windows Metadata (.winmd) files and emits zero-overhead C COM vtable stubs and idiomatic OCaml modules.")
 (depends
  (ocaml
   (>= 5.1))
  dune
  winrt_runtime
  yojson)
 (tags
  ("windows" "winrt" "codegen" "ffi")))

(package
 (name winrt)
 (synopsis "Generated OCaml bindings for Windows Runtime (WinRT) APIs")
 (description
  "Idiomatic, type-safe OCaml bindings for modern Windows Runtime APIs.")
 (depends
  (ocaml
   (>= 5.1))
  dune
  winrt_runtime)
 (tags
  ("windows" "winrt" "bindings")))
