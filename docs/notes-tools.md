# Developer & Generator Operations Notes

This document explains how to locate Windows Runtime metadata (`.winmd`) files on a Windows development machine and operate the `ocaml-winrt` binding generation pipeline.

---

## 1. Locating `Windows.winmd`

Windows Runtime APIs are defined in ECMA-335 binary metadata files shipped with the Windows 10/11 SDK.

### Find Installed SDK Paths (PowerShell)
Run the following command in PowerShell to list all installed `Windows.winmd` files sorted by SDK version:

```powershell
Get-ChildItem "C:\Program Files (x86)\Windows Kits\10\UnionMetadata" -Recurse -Filter "Windows.winmd" | Select-Object FullName
```

### Which `.winmd` File to Use
* **Use the versioned main file:** `C:\Program Files (x86)\Windows Kits\10\UnionMetadata\<version>\Windows.winmd` (for example, `10.0.26100.0\Windows.winmd`). This contains the complete union of all Windows SDK type definitions.
* **Avoid `Facade\` directories:** Files under `...\UnionMetadata\Facade\` or `...\10.0.x.0\Facade\` only contain assembly type forwarders and lack full method/interface definitions.
* **Contract-specific `.winmd` files (Optional):** Individual API contracts also live under `C:\Program Files (x86)\Windows Kits\10\References\<version>\` (e.g., `Windows.Foundation.FoundationContract`).

---

## 2. Operating the Binding Generation Pipeline

Generating OCaml bindings from a `.winmd` file is a two-step process:
1. **`WinmdDumper` (.NET C# CLI):** Reads binary ECMA-335 metadata tables via `System.Reflection.Metadata` and exports a JSON Intermediate Representation (IR).
2. **`ocaml-winrt-gen` (OCaml CLI):** Reads the JSON IR, resolves vtable layouts, and emits pure C COM vtable stubs (`.c`) and OCaml `external` modules (`.ml`).

### Step 1: Dump Metadata to JSON
From the repository root in PowerShell, run `WinmdDumper` with the path to `Windows.winmd` and the target namespace prefix:

```powershell
dotnet run --project tools/WinmdDumper -- "C:\Program Files (x86)\Windows Kits\10\UnionMetadata\10.0.26100.0\Windows.winmd" "Windows.Foundation" > foundation.json
```

*Note: `tools/` is excluded from Dune via `(dirs :standard \ tools)` in the root `dune` file, and `*.json` / `tools/**/bin/` / `tools/**/obj/` are ignored in `.gitignore`.*

### Step 2: Generate C Stubs and OCaml Modules
Pass the dumped JSON IR and output file paths to `ocaml-winrt-gen`:

```powershell
dune exec ocaml-winrt-gen -- foundation.json bindings/winrt_foundation.ml bindings/winrt_foundation_stubs.c
```

### Step 3: Build & Run Tests
Compile the generated C stubs (linked against MinGW64's `-lruntimeobject -lole32`) and run the test suite:

```powershell
dune build
dune runtest
```

---

## 3. Environment & Toolchain Notes

* **PowerShell vs. MSYS2 MINGW64:**
  * Both shells work as long as your opam `bin` directory (`C:\Users\<user>\AppData\Local\opam\default\bin`) and MinGW64 `bin` directory are on your `PATH`.
  * If running inside an **MSYS2 MINGW64** terminal and `dune` reports missing `Makefile.config` or command not found, initialize the opam environment first:
    ```bash
    export OPAMROOT="C:/Users/\$USER/AppData/Local/opam"
    eval \$(opam env --set-root)
    ```
* **Opam File Sync:** Whenever dependencies or package metadata in `dune-project` change, run `dune build` to regenerate `winrt_runtime.opam`, `winrt_gen.opam`, and `winrt.opam`, then validate with `opam lint`.
