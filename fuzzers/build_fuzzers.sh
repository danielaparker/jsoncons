set -eu

oss_fuzz_compile_all()
{
    # Make sure we are in the root directory of the jsoncons
    DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" >/dev/null 2>&1 && pwd )"
    cd ${DIR}/..

    $CXX ./fuzzers/fuzz_bigint.cpp -I./include $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_bigint

    $CXX ./fuzzers/fuzz_parse.cpp -I./include $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_parse
    $CXX ./fuzzers/fuzz_csv.cpp -I./include $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_csv

    # With third party
    $CXX ./fuzzers/fuzz_cbor.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_cbor
    $CXX ./fuzzers/fuzz_bson.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_bson
    $CXX ./fuzzers/fuzz_msgpack.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_msgpack
    $CXX ./fuzzers/fuzz_msgpack_decode_bytes_source.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_msgpack_decode_bytes_source
    $CXX ./fuzzers/fuzz_msgpack_decode_iterator_source.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_msgpack_decode_iterator_source
    $CXX ./fuzzers/fuzz_ubjson.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_ubjson

    # Fuzzers with encoders
    $CXX ./fuzzers/fuzz_bson_encoder.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_bson_encoder
    $CXX ./fuzzers/fuzz_cbor_encoder.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_cbor_encoder
    $CXX ./fuzzers/fuzz_csv_encoder.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_csv_encoder
    $CXX ./fuzzers/fuzz_json_encoder.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_json_encoder
    $CXX ./fuzzers/fuzz_msgpack_encoder.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_msgpack_encoder
    $CXX ./fuzzers/fuzz_ubjson_encoder.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_ubjson_encoder

    # Fuzzers with max parser depth
    $CXX ./fuzzers/fuzz_bson_parser_max.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_bson_parser_max
    $CXX ./fuzzers/fuzz_cbor_parser_max.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_cbor_parser_max
    $CXX ./fuzzers/fuzz_json_parser_max.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_json_parser_max
    $CXX ./fuzzers/fuzz_msgpack_parser_max.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_msgpack_parser_max
    $CXX ./fuzzers/fuzz_ubjson_parser_max.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_ubjson_parser_max

    # Fuzzers that target the cursors
    $CXX ./fuzzers/fuzz_json_cursor.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_json_cursor
    $CXX ./fuzzers/fuzz_cbor_cursor.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_cbor_cursor
    $CXX ./fuzzers/fuzz_cbor_typed_array.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_cbor_typed_array

    # Fuzzers that target error_code paths
    $CXX ./fuzzers/fuzz_cbor_noexcept.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_cbor_noexcept

    # Seed corpora
    zip -j $OUT/fuzz_cbor_cursor_seed_corpus.zip ./fuzzers/corpus/cbor/*
    zip -j $OUT/fuzz_cbor_typed_array_seed_corpus.zip ./fuzzers/corpus/cbor/*
    zip -j $OUT/fuzz_cbor_noexcept_seed_corpus.zip ./fuzzers/corpus/cbor/*

    # Fuzzers that target the views
    $CXX ./fuzzers/fuzz_cbor_view.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_cbor_view
    $CXX ./fuzzers/fuzz_cbor_ondemand.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_cbor_ondemand

    # Fuzzers that target query and schema extensions
    $CXX ./fuzzers/fuzz_jsonpath.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_jsonpath
    $CXX ./fuzzers/fuzz_jmespath.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_jmespath
    $CXX ./fuzzers/fuzz_jsonschema.cpp -I./include -I./third_party $CXXFLAGS $LIB_FUZZING_ENGINE -o $OUT/fuzz_jsonschema

    zip -j $OUT/fuzz_jsonpath_seed_corpus.zip ./fuzzers/corpus/jsonpath/*
    zip -j $OUT/fuzz_jmespath_seed_corpus.zip ./fuzzers/corpus/jmespath/*
    zip -j $OUT/fuzz_jsonschema_seed_corpus.zip ./fuzzers/corpus/jsonschema/*

    cp ./fuzzers/dicts/jsonpath.dict $OUT/fuzz_jsonpath.dict
    cp ./fuzzers/dicts/jmespath.dict $OUT/fuzz_jmespath.dict
    cp ./fuzzers/dicts/jsonschema.dict $OUT/fuzz_jsonschema.dict
}

if [[ -z "${OUT:-}" ]]; then
  echo "This script assumes we run inside an oss-fuzz environment with the proper environment variables set"
  echo "Please set these environment variables for it to run properly"
else
  echo "Compiling the fuzzers"
  oss_fuzz_compile_all
fi
