(* Standalone regression tests for the OCaml Expat binding. *)

let collect () =
  Gc.minor ();
  Gc.compact ()

let check_parse parse len =
  let parser = Expat.parser_create ~encoding:None in
  let expected = Stdlib.String.make len 'x' in
  let text = Buffer.create len in
  let elements = ref [] in
  Expat.set_start_element_handler parser (fun tag attributes ->
    collect ();
    elements := tag :: !elements;
    if tag = "root" then assert (attributes = ["attribute", expected])
  );
  Expat.set_end_element_handler parser (fun tag ->
    collect ();
    elements := tag :: !elements
  );
  Expat.set_character_data_handler parser (fun data ->
    collect ();
    Buffer.add_string text data
  );
  let xml = "<root attribute='" ^ expected ^ "'><child>" ^ expected ^ "</child></root>" in
  parse parser xml;
  Expat.final parser;
  assert (!elements = ["root"; "child"; "child"; "root"]);
  assert (Buffer.contents text = expected)

let parse_sub parser xml =
  let input = "prefix" ^ xml ^ "suffix" in
  Expat.parse_sub parser input 6 (Stdlib.String.length xml)

let parse_bytes parser xml =
  Expat.parse_bytes parser (Stdlib.Bytes.of_string xml)

let parse_sub_bytes parser xml =
  let input = Stdlib.Bytes.of_string ("prefix" ^ xml ^ "suffix") in
  Expat.parse_sub_bytes parser input 6 (Stdlib.String.length xml)

let check_cycle () =
  let make () =
    let parser = Expat.parser_create ~encoding:None in
    let weak = Weak.create 1 in
    Weak.set weak 0 (Some parser);
    Expat.set_start_element_handler parser (fun _ _ ->
      ignore (Expat.get_current_byte_index parser)
    );
    weak
  in
  let weak = make () in
  for _ = 1 to 3 do Gc.full_major () done;
  assert (not (Weak.check weak 0))

let check_callback_exception () =
  let parser = Expat.parser_create ~encoding:None in
  Expat.set_start_element_handler parser (fun _ _ -> collect (); raise Exit);
  (match Expat.parse parser "<root/>" with
   | () -> failwith "Callback exception lost"
   | exception Exit -> ());
  match Expat.parse parser "<root/>" with
  | () -> failwith "Aborted parser accepted more input"
  | exception Expat.Expat_error _ -> ()

let () =
  Stdlib.List.iter (fun parse ->
    for _ = 1 to 30 do
      check_parse parse 64;
      check_parse parse 16384
    done
  ) [Expat.parse; parse_sub; parse_bytes; parse_sub_bytes];
  check_cycle ();
  check_callback_exception ();
  print_endline "Expat GC regression tests passed"
