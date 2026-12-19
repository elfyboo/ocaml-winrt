# ocaml-winrt

**Native, zero-overhead Windows Runtime (WinRT) language projections for OCaml.**

`ocaml-winrt` is a compiler-style code generator and runtime library that translates Microsoft’s machine-readable `.winmd` (ECMA-335) metadata files into pure C COM vtable stubs and idiomatic, type-safe OCaml modules. It gives OCaml developers direct access to modern Windows APIs—without writing manual C++ or Rust glue code.

---

## Why `ocaml-winrt`?

* **Modern Windows APIs in Pure OCaml:** Access capabilities exclusively exposed via WinRT, including Bluetooth Low Energy, local Windows ML inference, screen capture (`Windows.Graphics.Capture`), OCR, toast notifications, and modern file pickers.
* **Zero Runtime Overhead:** Generates direct C COM vtable calls (`obj->lpVtbl->Method(...)`) and OCaml `external` declarations—performing identically to hand-written C bindings with no VM or reflection overhead.
* **Automatic COM Memory Management:** Ties WinRT’s reference counting (`AddRef` / `Release`) directly to OCaml GC custom blocks (`caml_alloc_custom`), preventing memory leaks and use-after-free bugs.
* **Type-Safe & Idiomatic:** Translates `HRESULT` error codes into OCaml exceptions (`Winrt_error`), maps UTF-8 `string`s to UTF-16 `HSTRING`s automatically, and represents WinRT enums, structs, and interfaces as native OCaml types.

---

## Project Architecture

This repository is organized as a multi-package Dune workspace:

```text
ocaml-winrt/
├── dune-project          # Multi-package Dune & opam configuration
├── runtime/              # `winrt_runtime`: Core C ABI, HSTRING, COM & GC custom blocks
├── generator/            # `winrt_gen` (`ocaml-winrt-gen`): .winmd metadata reader & codegen
├── bindings/             # `winrt`: Generated OCaml & C bindings for Windows namespaces
└── test/                 # Integration tests verifying live WinRT activation & GC safety
```

### Packages
1. **`winrt_runtime`**: Hand-written C and OCaml runtime handling `RoInitialize`, `RoGetActivationFactory`, UTF-8 $\leftrightarrow$ UTF-16 `HSTRING` conversion, `HRESULT` formatting, and GC-finalized `IInspectable*` pointers.
2. **`winrt_gen`**: Metadata parser and code generator CLI (`ocaml-winrt-gen`) that reads `.winmd` type tables, topologically sorts dependencies, and emits `.ml`, `.mli`, and `.c` files.
3. **`winrt`**: Pre-generated, `opam`-installable OCaml bindings for core Windows Runtime namespaces.

---

## Prerequisites & Setup (Windows)

`ocaml-winrt` targets **OCaml 5.1+** on Windows using the standard **MinGW-w64** toolchain (via MSYS2 MINGW64 or Diskuv OCaml) and links directly against MinGW-w64's WinRT import libraries (`-lruntimeobject -lole32`).

### 1. Ensure MinGW-w64 Headers Are Installed
If you are using MSYS2 MINGW64, verify that the Windows SDK headers and GCC toolchain are installed:

```bash
pacman -S --needed mingw-w64-x86_64-gcc mingw-w64-x86_64-headers-git mingw-w64-x86_64-crt-git
```

### 2. Build & Run Tests
From PowerShell or your MSYS2 MINGW64 shell:

```bash
dune build
dune runtest
```

*(Note: If running inside MSYS2 MINGW64 and `dune` is not on your `PATH`, run `eval $(opam env --set-root)` first.)*

---

## Roadmap

* [x] **Milestone 1 — Core Runtime & Workspace:** Multi-library Dune setup, `RoInitialize`, UTF-8 $\leftrightarrow$ `HSTRING` marshaling, `RoGetActivationFactory`, and GC-finalized `IInspectable` custom blocks.
* [ ] **Milestone 2 — `.winmd` Metadata Reader & Sync Codegen:** Parse ECMA-335 metadata tables and emit synchronous methods, enums, and structs for `Windows.Foundation`.
* [ ] **Milestone 3 — Async & Delegates:** Support `IAsyncAction`, `IAsyncOperation<T>`, and event callbacks (`EventRegistrationToken`) with OCaml 5 effects / `Eio` / `Lwt` hooks.
* [ ] **Milestone 4 — Parameterized Interfaces (PIIDs) & Release:** Implement SHA-1 Parameterized Interface IID calculation for generics (`IVector<T>`, `IMap<K, V>`) and publish to `opam-repository`.

---

## Contributing

Contributions are welcome! Whether you are tackling `.winmd` binary signature decoding, adding bindings for new Windows namespaces, or testing edge cases in the C vtable generator, feel free to open an issue or submit a pull request.

## License

MIT — see `LICENSE` for details.
