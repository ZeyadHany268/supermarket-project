// The JSON reader and writer the save file depends on.

#include "test_framework.hpp"

#include <string>

#include "supermarket/Json.hpp"

using supermarket::json::Value;

TEST(round_trips_a_scalar_object) {
    const std::string text = "{\"a\": 1, \"b\": \"two\", \"c\": true, \"d\": null, \"e\": 2.5}";
    Value root;
    std::string error;
    CHECK_MSG(supermarket::json::parse(text, root, error), error);
    CHECK(root.isObject());
    long long a = 0;
    CHECK(root.find("a")->getInt(a));
    CHECK_EQ(a, 1LL);
    CHECK_EQ(root.find("b")->asString(), std::string("two"));
    CHECK(root.find("c")->asBool());
    CHECK(root.find("d")->isNull());
    double e = 0;
    CHECK(root.find("e")->getDouble(e));
    CHECK_EQ(e, 2.5);

    const std::string written = supermarket::json::serialize(root);
    Value again;
    CHECK_MSG(supermarket::json::parse(written, again, error), error);
    CHECK_EQ(again.find("b")->asString(), std::string("two"));
}

TEST(escapes_survive_a_round_trip) {
    const std::string awkward = "line\nbreak \"quoted\" back\\slash tab\t ctrl\x01 caf\xC3\xA9";
    supermarket::json::Object object;
    object["text"] = Value(awkward);
    const std::string written = supermarket::json::serialize(Value(object));
    Value parsed;
    std::string error;
    CHECK_MSG(supermarket::json::parse(written, parsed, error), error);
    CHECK_EQ(parsed.find("text")->asString(), awkward);
}

TEST(unicode_escapes_are_decoded) {
    Value parsed;
    std::string error;
    CHECK_MSG(supermarket::json::parse("{\"t\":\"caf\\u00e9 \\u0632\\u064a\\u0627\\u062f\"}", parsed, error),
              error);
    CHECK_EQ(parsed.find("t")->asString(), std::string("caf\xC3\xA9 \xD8\xB2\xD9\x8A\xD8\xA7\xD8\xAF"));
}

TEST(numbers_keep_their_value) {
    Value parsed;
    std::string error;
    CHECK_MSG(supermarket::json::parse("[0.1, 25.5, 1e3, -7, 1234567890123]", parsed, error), error);
    const supermarket::json::Array& array = parsed.asArray();
    CHECK_EQ(array[0].asNumber(), 0.1);
    CHECK_EQ(array[1].asNumber(), 25.5);
    CHECK_EQ(array[2].asNumber(), 1000.0);
    CHECK_EQ(array[3].asNumber(), -7.0);
    long long big = 0;
    CHECK(array[4].getInt(big));
    CHECK_EQ(big, 1234567890123LL);

    // Integers are written without a decimal point so ids stay readable.
    CHECK_EQ(supermarket::json::serialize(Value(42)), std::string("42"));
    CHECK_EQ(supermarket::json::serialize(Value(25.5)), std::string("25.5"));
}

TEST(getInt_refuses_fractions) {
    Value parsed;
    std::string error;
    CHECK_MSG(supermarket::json::parse("2.5", parsed, error), error);
    long long value = 0;
    CHECK(!parsed.getInt(value));
}

TEST(malformed_input_is_reported) {
    const char* bad[] = {
        "",
        "{",
        "{\"a\": }",
        "[1,]",
        "{\"a\" 1}",
        "tru",
        "\"unterminated",
        "{} trailing",
        "{\"a\": 1,}",
        "nul",
    };
    for (const char* text : bad) {
        Value parsed;
        std::string error;
        CHECK_MSG(!supermarket::json::parse(text, parsed, error), std::string("accepted: ") + text);
        CHECK_MSG(!error.empty(), std::string("no error for: ") + text);
    }
}

TEST(find_is_safe_on_the_wrong_type) {
    Value parsed;
    std::string error;
    CHECK_MSG(supermarket::json::parse("[1,2,3]", parsed, error), error);
    CHECK(parsed.find("a") == nullptr);
    CHECK(parsed.find("a") == nullptr);
}

int main() { return testing::runAll("json"); }
