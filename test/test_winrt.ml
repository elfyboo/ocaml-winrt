let () =
  Winrt_runtime.init ~multithreaded:true;
  Winrt_runtime.uninit ();
  print_endline "Brick 1: RoInitialize / RoUninitialize succeeded!"
;;
