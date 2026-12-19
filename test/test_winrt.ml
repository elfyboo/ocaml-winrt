let () =
  Winrt_runtime.init Multi_threaded;
  let hs = Winrt_runtime.string_to_hstring "Hello from OCaml WinRT!" in
  let roundtrip = Winrt_runtime.hstring_to_string hs in
  Winrt_runtime.delete_hstring hs;
  assert (roundtrip = "Hello from OCaml WinRT!");
  let _uri_factory =
    Winrt_runtime.get_activation_factory
      "Windows.Foundation.Uri"
      "{44A9796F-723E-4FDF-A218-033E75B0C084}"
  in
  Gc.full_major ();
  Winrt_runtime.uninit ();
  print_endline "WinRT runtime smoke test passed!"
;;
