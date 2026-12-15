// A small, dependency-free JSON reader/writer.
//
// The project deliberately has no third-party dependencies: it has to build
// with nothing but a C++17 compiler, which is what the original Visual Studio
// project effectively assumed. This covers exactly what the save file needs.
#pragma once

#include <map>
#include <string>
#include <vector>

namespace supermarket {
namespace json {

class Value;
using Array = std::vector<Value>;
using Object = std::map<std::string, Value>;  // sorted keys -> stable files

class Value {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    Value() = default;
    Value(std::nullptr_t) {}
    Value(bool b) : type_(Type::Bool), bool_(b) {}
    Value(int n) : type_(Type::Number), number_(static_cast<double>(n)) {}
    Value(long long n) : type_(Type::Number), number_(static_cast<double>(n)) {}
    Value(double n) : type_(Type::Number), number_(n) {}
    Value(const char* s) : type_(Type::String), string_(s) {}
    Value(std::string s) : type_(Type::String), string_(std::move(s)) {}
    Value(Array a) : type_(Type::Array), array_(std::move(a)) {}
    Value(Object o) : type_(Type::Object), object_(std::move(o)) {}

    Type type() const { return type_; }
    bool isNull() const { return type_ == Type::Null; }
    bool isBool() const { return type_ == Type::Bool; }
    bool isNumber() const { return type_ == Type::Number; }
    bool isString() const { return type_ == Type::String; }
    bool isArray() const { return type_ == Type::Array; }
    bool isObject() const { return type_ == Type::Object; }

    bool asBool() const { return bool_; }
    double asNumber() const { return number_; }
    const std::string& asString() const { return string_; }
    const Array& asArray() const { return array_; }
    Array& asArray() { return array_; }
    const Object& asObject() const { return object_; }
    Object& asObject() { return object_; }

    // Object member lookup; nullptr when this is not an object or the key is
    // absent. Callers check the type before dereferencing.
    const Value* find(const std::string& key) const;
    void set(const std::string& key, Value value);

    // Number readers that refuse to silently truncate.
    bool getInt(long long& out) const;
    bool getDouble(double& out) const;

    void push(Value value);

private:
    Type type_ = Type::Null;
    bool bool_ = false;
    double number_ = 0.0;
    std::string string_;
    Array array_;
    Object object_;
};

// Parses `text`. On failure returns false and fills `error` with the reason
// (including a byte offset) and leaves `out` untouched.
bool parse(const std::string& text, Value& out, std::string& error);

// Serialises with `indent` spaces per level (0 = single line).
std::string serialize(const Value& value, int indent = 2);

}  // namespace json
}  // namespace supermarket
