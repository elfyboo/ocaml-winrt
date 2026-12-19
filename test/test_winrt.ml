let () =
  Winrt_runtime.init ~multithreaded:true;
  Fun.protect ~finally:Winrt_runtime.uninit (fun () ->
    let roundtrip label value =
      let hs = Winrt_runtime.string_to_hstring value in
      let actual =
        Fun.protect
          ~finally:(fun () -> Winrt_runtime.delete_hstring hs)
          (fun () -> Winrt_runtime.hstring_to_string hs)
      in
      if not (String.equal actual value)
      then
        failwith
          (Printf.sprintf
             "%s: round trip changed the string (%S became %S)"
             label
             value
             actual)
    in
    let expect_invalid_argument label thunk =
      match thunk () with
      | () -> failwith (label ^ ": expected Invalid_argument")
      | exception Invalid_argument _ -> ()
    in
    List.iter
      (fun (label, value) -> roundtrip label value)
      [ "ASCII", "Hello from OCaml WinRT!"
      ; "empty string", ""
      ; "embedded NUL", "left\000right"
      ; "BMP and supplementary Unicode", "Grüße, 世界 👋"
      ];
    let hs = Winrt_runtime.string_to_hstring "kept alive across GC" in
    Gc.full_major ();
    let actual = Winrt_runtime.hstring_to_string hs in
    Winrt_runtime.delete_hstring hs;
    assert (String.equal actual "kept alive across GC");
    expect_invalid_argument "malformed UTF-8" (fun () ->
      ignore (Winrt_runtime.string_to_hstring "\xC3\x28"));
    print_endline "Brick 1: RoInitialize / RoUninitialize succeeded";
    print_endline "Brick 2: HSTRING UTF-8/UTF-16 marshaling succeeded")
;;
