let () =
  Winrt_runtime.init ~multithreaded:true;
  Winrt_runtime.hstring_probe "Grüße, 世界 👋";
  Winrt_runtime.uninit ();
  print_endline "RoInitialize / RoUninitialize succeeded!"
;;
