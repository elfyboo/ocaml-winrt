let () =
  Winrt_runtime.init ~multithreaded:true;
  Winrt_runtime.hstring_probe ();
  Winrt_runtime.uninit ();
  print_endline "Brick 1: RoInitialize / RoUninitialize succeeded!"
;;
