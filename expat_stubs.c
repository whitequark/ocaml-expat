/***********************************************************************/
/* The OcamlExpat library                                              */
/*                                                                     */
/* Copyright 2002, 2003 Maas-Maarten Zeeman. All rights reserved. See  */
/* LICENCE for details.                                                */
/***********************************************************************/

/* $Id: expat_stubs.c,v 1.20 2005/03/13 14:00:29 maas Exp $ */

/* Stub code to interface Ocaml with Expat */

#include <limits.h>
#include <stdio.h>
#include <string.h>

#include <expat.h>

/* This is needed to support older versions of Expat 1.95.x */
#ifndef XML_STATUS_OK
#define XML_STATUS_OK    1
#define XML_STATUS_ERROR 0
#endif

#include <caml/mlvalues.h>
#include <caml/custom.h>
#include <caml/alloc.h>
#include <caml/memory.h>
#include <caml/callback.h>
#include <caml/fail.h>

#define XML_Native_val(v) (*((XML_Parser *) Data_custom_val(v)))
#define XML_Parser_val(v) XML_Native_val(Field(v, 0))
#define XML_Handlers_val(v) Field(v, 1)

/*
 * Define the place where the handlers will be located inside the
 * handler tuple owned by the OCaml parser. Handlers for
 * new functions should go here.
 */
enum expat_handler {
    EXPAT_START_ELEMENT_HANDLER,
    EXPAT_END_ELEMENT_HANDLER,
    EXPAT_CHARACTER_DATA_HANDLER,
    EXPAT_PROCESSING_INSTRUCTION_HANDLER,
    EXPAT_COMMENT_HANDLER,
    EXPAT_START_CDATA_HANDLER,
    EXPAT_END_CDATA_HANDLER,
    EXPAT_DEFAULT_HANDLER,
    EXPAT_EXTERNAL_ENTITY_REF_HANDLER,

    NUM_HANDLERS /* keep this at the end */
};

/*
 * Return None if a null string is passed as a parameter, and Some str
 * if a string is used.
 */
static value
Val_option_string(const char *str)
{
    CAMLparam0();
    CAMLlocal2(some, some_str);

    if(str == NULL) {
	CAMLreturn (Val_int(0));
    } else {
	some = caml_alloc(1, 0);
	some_str = caml_copy_string(str);
	Store_field(some, 0, some_str);
	CAMLreturn (some);
    }
}

/*
 * Return NULL if we have None, Some str otherwise.
 */
static const char *
String_option_val(value string_option)
{
    if (Is_block(string_option))
	return String_val(Field(string_option, 0));
    return NULL;
}

static void
xml_parser_finalize(value native)
{
    XML_Parser xml_parser = XML_Native_val(native);
    if (xml_parser != NULL) XML_ParserFree(xml_parser);
}

static int
xml_parser_compare(value v1, value v2)
{
    XML_Parser p1 = XML_Native_val(v1);
    XML_Parser p2 = XML_Native_val(v2);
    if (p1 == p2) return 0;
    if (p1 < p2) return -1;
    return 1;
}

static intnat
xml_parser_hash(value v)
{
    return (intnat) XML_Native_val(v);
}

static struct custom_operations xml_parser_ops = {
    "Expat_XML_Parser",
    xml_parser_finalize,
    xml_parser_compare,
    xml_parser_hash,
    custom_serialize_default,
    custom_deserialize_default
};

/*
 * The parser owns its handlers through an ordinary OCaml tuple. There
 * is no permanent global root that could retain a callback/parser cycle.
 * Allocate the wrapper before the native parser, so a native allocation
 * failure or OCaml allocation failure cannot leak a parser.
 */
static value
create_ocaml_expat_parser(void)
{
    CAMLparam0();
    CAMLlocal3(parser, native, handlers);
    int i;

    native = caml_alloc_custom(&xml_parser_ops, sizeof(XML_Parser), 1, 5000);
    XML_Native_val(native) = NULL;
    handlers = caml_alloc_tuple(NUM_HANDLERS);
    for (i = 0; i < NUM_HANDLERS; i++) {
        Store_field(handlers, i, Val_unit);
    }
    parser = caml_alloc_tuple(2);
    Store_field(parser, 0, native);
    Store_field(parser, 1, handlers);
    CAMLreturn (parser);
}

static void
set_native_parser(value parser, XML_Parser native)
{
    if (native == NULL) caml_raise_out_of_memory();
    XML_Parser_val(parser) = native;
    XML_SetUserData(native, NULL);
}

/*
 * parser_create : encoding:string option -> expat_parser =
 *   "expat_XML_ParserCreate"
 */
CAMLprim value
expat_XML_ParserCreate(value encoding)
{
    CAMLparam1(encoding);
    CAMLlocal1(parser);
    parser = create_ocaml_expat_parser();
    set_native_parser(parser, XML_ParserCreate(String_option_val(encoding)));
    CAMLreturn (parser);
}

/*
 * parser_create_ns : encoding:string option -> separator:char -> expat_parser =
 *   "expat_XML_ParserCreateNS"
 */
CAMLprim value
expat_XML_ParserCreateNS(value encoding, value sep)
{
    CAMLparam2(encoding, sep);
    CAMLlocal1(parser);
    parser = create_ocaml_expat_parser();
    set_native_parser(parser, XML_ParserCreateNS(String_option_val(encoding),
                                               (char) Long_val(sep)));
    CAMLreturn (parser);
}

/*
 * external_entity_parser_create : expat_parser -> context:string option
 *               -> encoding:string option -> expat_parser =
 *   "expat_XML_ExternalEntityParserCreate"
 */
CAMLprim value
expat_XML_ExternalEntityParserCreate(value p, value context, value encoding)
{
    CAMLparam3(p, context, encoding);
    CAMLlocal1(parser);
    int i;

    parser = create_ocaml_expat_parser();
    set_native_parser(parser, XML_ExternalEntityParserCreate(XML_Parser_val(p),
                                                            String_option_val(context),
                                                            String_option_val(encoding)));
    for (i = 0; i < NUM_HANDLERS; i++) {
        Store_field(XML_Handlers_val(parser), i, Field(XML_Handlers_val(p), i));
    }
    CAMLreturn (parser);
}

/*
 * get_base : expat_parser -> string option
 */
CAMLprim value
expat_XML_GetBase(value parser)
{
    CAMLparam1(parser);
    CAMLlocal1(option);
    const char *base = NULL;

    base = XML_GetBase(XML_Parser_val(parser));
    option = Val_option_string(base);

    CAMLreturn (option);
}

/*
 * val set_base : expat_parser -> string option -> unit
 */
CAMLprim value
expat_XML_SetBase(value parser, value string)
{
    CAMLparam2(parser, string);

    XML_SetBase(XML_Parser_val(parser), String_option_val(string));

    CAMLreturn (Val_unit);
}

/*
 * Retain the position APIs supported by older Expat versions.
 */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"

/*
 * external get_current_byte_index : expat_parser -> int =
 *   "expat_XML_GetCurrentByteIndex"
 */
CAMLprim value
expat_XML_GetCurrentByteIndex(value parser)
{
    return Val_long(XML_GetCurrentByteIndex(XML_Parser_val(parser)));
}

/*
 * external get_current_byte_count : expat_parser -> int =
 *   "expat_XML_GetCurrentByteCount"
 */
CAMLprim value
expat_XML_GetCurrentByteCount(value parser)
{
    return Val_long(XML_GetCurrentByteCount(XML_Parser_val(parser)));
}

/*
 * external get_current_column_number : expat_parser -> int =
 *   "expat_XML_GetCurrentColumnNumber"
 */
CAMLprim value
expat_XML_GetCurrentColumnNumber(value parser)
{
    return Val_long(XML_GetCurrentColumnNumber(XML_Parser_val(parser)));
}

/*
 * external get_current_line_number : expat_parser -> int =
 *   "expat_XML_GetCurrentLineNumber"
 */
CAMLprim value
expat_XML_GetCurrentLineNumber(value parser)
{
    return Val_long(XML_GetCurrentLineNumber(XML_Parser_val(parser)));
}

#pragma GCC diagnostic pop

/*
 * external expat_version : unit -> string = "expat_XML_ExpatVersion"
 */
CAMLprim value
expat_XML_ExpatVersion(value unit)
{
    return caml_copy_string(XML_ExpatVersion());
}

/*
 * external set_param_entity_parsing : expat_parser ->
 *   xml_param_entity_parsing_choice -> bool =
 *     "expat_XML_SetParamEntityParsing"
 */
CAMLprim value
expat_XML_SetParamEntityParsing(value parser, value choice) {
    CAMLparam2(parser, choice);
    CAMLreturn (Val_bool(XML_SetParamEntityParsing(XML_Parser_val(parser),
						   Int_val(choice))));
}

/*
 * external xml_error_to_string : xml_error -> string = "expat_XML_ErrorString"
 */
CAMLprim value
expat_XML_ErrorString(value error_code)
{
    CAMLparam1(error_code);
    intnat code = Is_long(error_code) ? Long_val(error_code) : Long_val(Field(error_code, 0));
    const char *error_string = NULL;
    if (code >= 0 && code <= INT_MAX) {
        error_string = XML_ErrorString((enum XML_Error)code);
    }

    /* XML_ErrorString(XML_ERROR_NONE) returns NULL, this check
     * will return an empty string whenever this happens. Note:
     * it checks for NULL, because that is the safest way.
     */
    if (error_string == NULL)
	CAMLreturn (caml_alloc_string(0));
    CAMLreturn (caml_copy_string(error_string));
}

/*
 * Raise an expat_error exception
 */
/* Keep this in sync with the last nullary constructor of xml_error. */
#define EXPAT_LAST_KNOWN_ERROR 44

static void
expat_error(int error_code)
{
    CAMLparam0();
    CAMLlocal1(error);
    static const value *expat_error_exn = NULL;

    if (expat_error_exn == NULL) {
        expat_error_exn = caml_named_value("expat_error");
        if (expat_error_exn == NULL) {
            caml_invalid_argument("Exception Expat_error not initialized");
        }
    }

    if (error_code >= 0 && error_code <= EXPAT_LAST_KNOWN_ERROR) {
        error = Val_long(error_code);
    } else {
        error = caml_alloc(1, 0);
        Store_field(error, 0, Val_long(error_code));
    }
    caml_raise_with_arg(*expat_error_exn, error);
    CAMLreturn0;
}

/*
 * Expat calls handlers only during a native parse. The context points
 * to OCaml local roots, which the collector updates even if a callback
 * causes collection. It is removed before returning to OCaml.
 */
struct parse_context {
    XML_Parser parser;
    value *handlers;
    value *exception;
};

static void
callback_result(struct parse_context *ctx, value result)
{
    if (Is_exception_result(result)) {
        *ctx->exception = Extract_exception(result);
        XML_StopParser(ctx->parser, XML_FALSE);
    }
}

/*
 * The source string may move during callbacks. Copy to Expat-owned
 * storage before invoking any callback. Raise callback exceptions only
 * after the native parse has stopped and cleared its user data.
 */
static value
parse_copy(value parser, const char *data, int len, int final)
{
    CAMLparam1(parser);
    CAMLlocal2(handlers, exception);
    XML_Parser native = XML_Parser_val(parser);
    struct parse_context ctx;
    int status;

    if (XML_GetUserData(native) != NULL) {
        caml_invalid_argument("Expat: recursive parse of the same parser");
    }

    handlers = XML_Handlers_val(parser);
    exception = Val_unit;
    ctx.parser = native;
    ctx.handlers = &handlers;
    ctx.exception = &exception;
    XML_SetUserData(native, &ctx);

    if (len == 0) {
        status = XML_Parse(native, NULL, 0, final);
    } else {
        void *buffer = XML_GetBuffer(native, len);
        if (buffer == NULL) {
            status = XML_STATUS_ERROR;
        } else {
            memcpy(buffer, data, len);
            status = XML_ParseBuffer(native, len, final);
        }
    }

    XML_SetUserData(native, NULL);
    if (exception != Val_unit) caml_raise(exception);
    if (status == XML_STATUS_ERROR) expat_error(XML_GetErrorCode(native));
    CAMLreturn (Val_unit);
}

/*
 * external parse : expat_parser -> string -> unit =  "expat_XML_Parse"
 */
CAMLprim value
expat_XML_Parse(value parser, value string)
{
    CAMLparam2(parser, string);
    mlsize_t len = caml_string_length(string);

    if (len > INT_MAX) {
        caml_invalid_argument("Expat.parse");
    }
    CAMLreturn (parse_copy(parser, String_val(string), (int)len, 0));
}

/*
 * external parse_sub : expat_parser -> string -> int -> int -> unit =
 *   "expat_XML_ParseSub"
 */
CAMLprim value
expat_XML_ParseSub(value vparser, value vstring, value voffset, value vlen)
{
    CAMLparam2(vparser, vstring);
    intnat len = Long_val(vlen);
    intnat offset = Long_val(voffset);
    mlsize_t string_len = caml_string_length(vstring);

    /* Validate before narrowing len to the Expat API's int. */
    if (offset < 0 || len < 0 || len > INT_MAX ||
        (mlsize_t)offset > string_len ||
        (mlsize_t)len > string_len - (mlsize_t)offset) {
        caml_invalid_argument("Expat.parse_sub");
    }

    CAMLreturn (parse_copy(vparser, String_val(vstring) + offset, (int)len, 0));
}

/*
 * external final : expat_parser -> unit = "expat_XML_Final"
 */
CAMLprim value
expat_XML_Final(value parser)
{
    CAMLparam1(parser);
    CAMLreturn (parse_copy(parser, NULL, 0, 1));
}

/*
 * Start element handling, setting and resetting.
 */
static void
start_element_handler(void *user_data, const char *name, const char **attr)
{
    CAMLparam0();
    CAMLlocal5(list, cons, prev, att, tag);
    struct parse_context *ctx = user_data;
    int i;
    if (*ctx->exception != Val_unit) CAMLreturn0;

    list = Val_unit;
    prev = Val_unit;

    /* Create an assoc list with the attributes */
    for(i = 0; attr[i]; i += 2) {
	/* Create a tuple */
	att = caml_alloc_tuple(2);
	Store_field(att, 0, caml_copy_string(attr[i]));
	Store_field(att, 1, caml_copy_string(attr[i + 1]));

	/* Create a cons */
	cons = caml_alloc_tuple(2);
	Store_field(cons, 0, att);
	Store_field(cons, 1, Val_unit);
	if(prev != Val_unit) {
	    Store_field(prev, 1, cons);
	}
	prev = cons;
	if(list == Val_unit) {
	    list = cons;
	}
    }
    tag = caml_copy_string(name);
    callback_result(ctx, caml_callback2_exn(Field(*ctx->handlers, EXPAT_START_ELEMENT_HANDLER), tag, list));

    CAMLreturn0;
}

static value set_start_handler(value parser,
			       XML_StartElementHandler c_handler,
			       value ocaml_handler)
{
    CAMLparam2(parser, ocaml_handler);
    XML_Parser xml_parser = XML_Parser_val(parser);
    value handlers = XML_Handlers_val(parser);

    Store_field(handlers, EXPAT_START_ELEMENT_HANDLER, ocaml_handler);
    XML_SetStartElementHandler(xml_parser, c_handler);

    CAMLreturn (Val_unit);
}

/*
 * external set_start_element_handler : expat_parser ->
 *  (string -> (string * string) list -> unit) -> unit =
 *   "expat_XML_SetStartElementHandler"
 */
CAMLprim value
expat_XML_SetStartElementHandler(value parser, value handler)
{
    CAMLparam2(parser, handler);
    CAMLreturn (set_start_handler(parser, start_element_handler, handler));
}

/*
 * external reset_start_element_handler : expat_parser -> unit =
 *   "expat_XML_ResetStartElementHandler"
 */
CAMLprim value
expat_XML_ResetStartElementHandler(value parser)
{
    CAMLparam1(parser);
    CAMLreturn (set_start_handler(parser, NULL, Val_unit));
}

static void
end_element_handler(void *user_data, const char *name)
{
    CAMLparam0();
    CAMLlocal1(tag);
    struct parse_context *ctx = user_data;
    if (*ctx->exception != Val_unit) CAMLreturn0;

    tag = caml_copy_string(name);
    callback_result(ctx, caml_callback_exn(Field(*ctx->handlers, EXPAT_END_ELEMENT_HANDLER), tag));
    CAMLreturn0;
}

static value
set_end_handler(value parser, XML_EndElementHandler c_handler,
		value ocaml_handler)
{
    CAMLparam2(parser, ocaml_handler);
    XML_Parser xml_parser = XML_Parser_val(parser);
    value handlers = XML_Handlers_val(parser);

    Store_field(handlers, EXPAT_END_ELEMENT_HANDLER, ocaml_handler);
    XML_SetEndElementHandler(xml_parser, c_handler);

    CAMLreturn (Val_unit);
}

/*
 * external set_end_element_handler : expat_parser -> (string -> unit) -> unit =
 *   "expat_XML_SetEndElementHandler"
 */
CAMLprim value
expat_XML_SetEndElementHandler(value parser, value handler)
{
    CAMLparam2(parser, handler);
    CAMLreturn (set_end_handler(parser, end_element_handler, handler));
}

/*
 * external reset_end_element_handler : expat_parser -> unit =
 *   "expat_XML_ResetEndElementHandler"
 */
CAMLprim value
expat_XML_ResetEndElementHandler(value parser)
{
    CAMLparam1(parser);
    CAMLreturn (set_end_handler(parser, NULL, Val_unit));
}

/*
 * Character data handling, setting, and resetting
 */
static void
character_data_handler(void *user_data, const char *data, int len)
{
    CAMLparam0();
    CAMLlocal1(str);
    struct parse_context *ctx = user_data;
    if (*ctx->exception != Val_unit) CAMLreturn0;

    str = caml_alloc_string(len);
    memcpy(Bytes_val(str), data, len);
    callback_result(ctx, caml_callback_exn(Field(*ctx->handlers, EXPAT_CHARACTER_DATA_HANDLER), str));

    CAMLreturn0;
}

static value set_character_data_handler(value parser,
					XML_CharacterDataHandler c_handler,
					value ocaml_handler)
{
    CAMLparam2(parser, ocaml_handler);
    XML_Parser xml_parser = XML_Parser_val(parser);
    value handlers = XML_Handlers_val(parser);

    Store_field(handlers, EXPAT_CHARACTER_DATA_HANDLER, ocaml_handler);
    XML_SetCharacterDataHandler(xml_parser, c_handler);

    CAMLreturn (Val_unit);
}


/*
 * external set_character_data_handler : expat_parser -> (string -> unit) -> unit =
 *   "expat_XML_SetCharacterDataHandler"
 */
CAMLprim value
expat_XML_SetCharacterDataHandler(value parser, value handler)
{
    CAMLparam2(parser, handler);
    CAMLreturn (set_character_data_handler(parser, character_data_handler,
					   handler));
}

/*
 * external reset_end_element_handler : expat_parser -> unit =
 *   "expat_XML_ResetEndElementHandler"
 */
CAMLprim value
expat_XML_ResetCharacterDataHandler(value parser)
{
    CAMLparam1(parser);
    CAMLreturn (set_character_data_handler(parser, NULL, Val_unit));
}

/*
 * Process instruction, setting and resetting
 */
static void
processing_instruction_handler(void *user_data,  const char *target,
			       const char *data)
{
    CAMLparam0();
    CAMLlocal2(t, d);
    struct parse_context *ctx = user_data;
    if (*ctx->exception != Val_unit) CAMLreturn0;

    t = caml_copy_string(target);
    d = caml_copy_string(data);
    callback_result(ctx, caml_callback2_exn(Field(*ctx->handlers, EXPAT_PROCESSING_INSTRUCTION_HANDLER), t, d));

    CAMLreturn0;
}

static value
set_processing_instruction_handler(value parser,
				   XML_ProcessingInstructionHandler c_handler,
				   value ocaml_handler)
{
    CAMLparam2(parser, ocaml_handler);
    XML_Parser xml_parser = XML_Parser_val(parser);
    value handlers = XML_Handlers_val(parser);

    Store_field(handlers,
		EXPAT_PROCESSING_INSTRUCTION_HANDLER, ocaml_handler);
    XML_SetProcessingInstructionHandler(xml_parser, c_handler);

    CAMLreturn (Val_unit);
}

/*
 * external set_processing_instruction_handler : expat_parser ->
 *   (string -> string -> unit) -> unit =
 *      "expat_XML_SetProcessingInstructionHandler"
 */
CAMLprim value
expat_XML_SetProcessingInstructionHandler(value parser, value handler)
{
    CAMLparam2(parser, handler);
    CAMLreturn (set_processing_instruction_handler(parser,
						   processing_instruction_handler,
						   handler));
}

/*
 * external reset_processing_instruction_handler : expat_parser -> unit =
 *   "expat_XML_ResetProcessingInstructionHandler"
 */
CAMLprim value
expat_XML_ResetProcessingInstructionHandler(value parser)
{
    CAMLparam1(parser);
    CAMLreturn (set_processing_instruction_handler(parser, NULL, Val_unit));
}

/*
 * Comment handler, setting and resetting
 */
static void
comment_handler(void *user_data, const char *data)
{
    CAMLparam0();
    CAMLlocal1(d);

    struct parse_context *ctx = user_data;
    if (*ctx->exception != Val_unit) CAMLreturn0;
    d = caml_copy_string(data);
    callback_result(ctx, caml_callback_exn(Field(*ctx->handlers, EXPAT_COMMENT_HANDLER), d));

    CAMLreturn0;
}

static value
set_comment_handler(value parser,
		    XML_CommentHandler c_handler, value ocaml_handler)
{
    CAMLparam2(parser, ocaml_handler);
    XML_Parser xml_parser = XML_Parser_val(parser);
    value handlers = XML_Handlers_val(parser);

    Store_field(handlers, EXPAT_COMMENT_HANDLER, ocaml_handler);
    XML_SetCommentHandler(xml_parser, c_handler);

    CAMLreturn (Val_unit);
}

/*
 * external set_comment_handler : expat_parser -> (string -> unit) -> unit =
 *   "expat_XML_SetCommentHandler"
 */
CAMLprim value
expat_XML_SetCommentHandler(value parser, value handler)
{
    CAMLparam2(parser, handler);
    CAMLreturn (set_comment_handler(parser, comment_handler, handler));
}

/*
 * external reset_comment_handler : expat_parser -> unit =
 *   "expat_XML_ResetCommentHandler"
 */
CAMLprim value
expat_XML_ResetCommentHandler(value parser)
{
    CAMLparam1(parser);
    CAMLreturn (set_comment_handler(parser, NULL, Val_unit));
}

/*
 * Start CData handler, setting and resetting
 */
static void
start_cdata_handler(void *user_data)
{
    CAMLparam0();
    struct parse_context *ctx = user_data;
    if (*ctx->exception != Val_unit) CAMLreturn0;

    callback_result(ctx, caml_callback_exn(Field(*ctx->handlers, EXPAT_START_CDATA_HANDLER), Val_unit));

    CAMLreturn0;
}

static value
set_start_cdata_handler(value parser,
			XML_StartCdataSectionHandler c_handler,
			value ocaml_handler)
{
    CAMLparam2(parser, ocaml_handler);
    XML_Parser xml_parser = XML_Parser_val(parser);
    value handlers = XML_Handlers_val(parser);

    Store_field(handlers, EXPAT_START_CDATA_HANDLER, ocaml_handler);
    XML_SetStartCdataSectionHandler(xml_parser, c_handler);

    CAMLreturn (Val_unit);
}

/*
 * external set_start_cdata_handler : expat_parser -> (unit -> unit) -> unit =
 *   "expat_XML_SetStartCDataHandler"
 */
CAMLprim value
expat_XML_SetStartCDataHandler(value parser, value handler)
{
    CAMLparam2(parser, handler);
    CAMLreturn (set_start_cdata_handler(parser, start_cdata_handler, handler));
}

/*
 * external reset_start_cdata_handler : expat_parser -> unit =
 *   "expat_XML_ResetStartCDataHandler"
 */
CAMLprim value
expat_XML_ResetStartCDataHandler(value parser)
{
    CAMLparam1(parser);
    CAMLreturn (set_start_cdata_handler(parser, NULL, Val_unit));
}

/*
 * End CData handler, setting and resetting
 */
static void
end_cdata_handler(void *user_data)
{
    CAMLparam0();
    struct parse_context *ctx = user_data;
    if (*ctx->exception != Val_unit) CAMLreturn0;

    callback_result(ctx, caml_callback_exn(Field(*ctx->handlers, EXPAT_END_CDATA_HANDLER), Val_unit));

    CAMLreturn0;
}

static value
set_end_cdata_handler(value parser,
		      XML_EndCdataSectionHandler c_handler,
		      value ocaml_handler)
{
    CAMLparam2(parser, ocaml_handler);
    XML_Parser xml_parser = XML_Parser_val(parser);
    value handlers = XML_Handlers_val(parser);

    Store_field(handlers, EXPAT_END_CDATA_HANDLER, ocaml_handler);
    XML_SetEndCdataSectionHandler(xml_parser, c_handler);

    CAMLreturn (Val_unit);
}

/*
 * external set_end_cdata_handler : expat_parser -> (unit -> unit) -> unit =
 *   "expat_XML_SetEndCDataHandler"
 */
CAMLprim value
expat_XML_SetEndCDataHandler(value parser, value handler)
{
    CAMLparam2(parser, handler);
    CAMLreturn (set_end_cdata_handler(parser, end_cdata_handler, handler));
}

/*
 * external reset_end_cdata_handler : expat_parser -> unit =
 *   "expat_XML_ResetEndCDataHandler"
 */
CAMLprim value
expat_XML_ResetEndCDataHandler(value parser)
{
    CAMLparam1(parser);
    CAMLreturn (set_end_cdata_handler(parser, NULL, Val_unit));
}


/*
 * Default handler, setting and resetting
 */
static void
default_handler(void *user_data, const char *data, int len)
{
    CAMLparam0();
    CAMLlocal1(d);
    struct parse_context *ctx = user_data;
    if (*ctx->exception != Val_unit) CAMLreturn0;

    d = caml_alloc_string(len);
    memmove(Bytes_val(d), data, len);
    callback_result(ctx, caml_callback_exn(Field(*ctx->handlers, EXPAT_DEFAULT_HANDLER), d));

    CAMLreturn0;
}

static value
set_default_handler(value parser,
		    XML_DefaultHandler c_handler,
		    value ocaml_handler)
{
    CAMLparam2(parser, ocaml_handler);
    XML_Parser xml_parser = XML_Parser_val(parser);
    value handlers = XML_Handlers_val(parser);

    Store_field(handlers, EXPAT_DEFAULT_HANDLER, ocaml_handler);
    XML_SetDefaultHandler(xml_parser, c_handler);

    CAMLreturn (Val_unit);
}

/*
 * external set_default_handler : expat_parser -> (string -> unit) -> unit =
 *   "expat_XML_SetDefaultHandler"
 */
CAMLprim value
expat_XML_SetDefaultHandler(value parser, value handler)
{
    CAMLparam2(parser, handler);
    CAMLreturn (set_default_handler(parser, default_handler, handler));
}

/*
 * external reset_default_handler : expat_parser -> unit =
 *   "expat_XML_ResetDefaultHandler"
 */
CAMLprim value
expat_XML_ResetDefaultHandler(value parser)
{
    CAMLparam1(parser);
    CAMLreturn (set_default_handler(parser, NULL, Val_unit));
}



/*
 * External Entity Ref handler, setting and resetting
 */
static int
external_entity_ref_handler(XML_Parser xml_parser,
			    const char *context, const char *base,
			    const char *systemId, const char *publicId)
{
    CAMLparam0();
    CAMLlocal4(caml_context, caml_base, caml_systemId, caml_publicId);
    struct parse_context *ctx = XML_GetUserData(xml_parser);
    value arg[4];
    if (*ctx->exception != Val_unit) CAMLreturnT(int, XML_STATUS_ERROR);

    /*
     * Now put the strings into ocaml values. The parameters context,
     * base, and publicId are optional systemId is never optional.
     */
    caml_context = Val_option_string(context);
    caml_base = Val_option_string(base);
    caml_systemId = caml_copy_string(systemId);
    caml_publicId = Val_option_string(publicId);

    /* Call the callback which has more than 3 parameters */
    arg[0] = caml_context;
    arg[1] = caml_base;
    arg[2] = caml_systemId;
    arg[3] = caml_publicId;
    callback_result(ctx, caml_callbackN_exn(Field(*ctx->handlers, EXPAT_EXTERNAL_ENTITY_REF_HANDLER), 4, arg));

    CAMLreturnT(int, *ctx->exception == Val_unit ? XML_STATUS_OK : XML_STATUS_ERROR);
}

static value
set_external_entity_ref_handler(value parser,
				XML_ExternalEntityRefHandler c_handler,
				value ocaml_handler)
{
    CAMLparam2(parser, ocaml_handler);
    XML_Parser xml_parser = XML_Parser_val(parser);
    value handlers = XML_Handlers_val(parser);

    Store_field(handlers, EXPAT_EXTERNAL_ENTITY_REF_HANDLER, ocaml_handler);
    XML_SetExternalEntityRefHandler(xml_parser, c_handler);

    CAMLreturn (Val_unit);
}

/*
 * external set_external_entity_ref_handler : expat_parser ->
 *   (string option -> string option -> string -> string option -> unit) ->
 *     unit = "expat_XML_SetExternalEntityRefHandler"
 */
CAMLprim value
expat_XML_SetExternalEntityRefHandler(value parser, value handler)
{
    CAMLparam2(parser, handler);
    CAMLreturn (set_external_entity_ref_handler(parser,
						external_entity_ref_handler,
						handler));
}

/*
 * external reset_external_entity_ref_handler : expat_parser -> unit =
 *   "expat_XML_ResetDefaultHandler"
 */
CAMLprim value
expat_XML_ResetExternalEntityRefHandler(value parser)
{
    CAMLparam1(parser);
    CAMLreturn (set_external_entity_ref_handler(parser, NULL, Val_unit));
}




