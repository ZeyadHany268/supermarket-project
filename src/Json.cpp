#include "supermarket/Json.hpp"

#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace supermarket {
namespace json {
namespace {

std::string formatNumber(double value) {
    if (std::isnan(value) || std::isinf(value)) return "0";
    if (value == 0.0) return "0";
    if (std::floor(value) == value && std::fabs(value) < 9007199254740992.0) {
        char buffer[32];
        std::snprintf(buffer, sizeof buffer, "%lld", static_cast<long long>(value));
        return buffer;
    }
    // Shortest representation that reads back to the same double.
    char buffer[40];
    for (int precision = 15; precision <= 17; ++precision) {
        std::snprintf(buffer, sizeof buffer, "%.*g", precision, value);
        if (std::strtod(buffer, nullptr) == value) return buffer;
    }
    return buffer;
}

void appendEscaped(std::string& out, const std::string& text) {
    out.push_back('"');
    for (unsigned char c : text) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buffer[8];
                    std::snprintf(buffer, sizeof buffer, "\\u%04x", c);
                    out += buffer;
                } else {
                    out.push_back(static_cast<char>(c));
                }
        }
    }
    out.push_back('"');
}

void serializeInto(const Value& value, int indent, int depth, std::string& out) {
    const std::string pad = indent > 0 ? std::string(static_cast<std::size_t>(indent * (depth + 1)), ' ') : std::string();
    const std::string closePad = indent > 0 ? std::string(static_cast<std::size_t>(indent * depth), ' ') : std::string();
    const std::string newline = indent > 0 ? "\n" : "";
    const std::string space = indent > 0 ? " " : "";

    switch (value.type()) {
        case Value::Type::Null:
            out += "null";
            break;
        case Value::Type::Bool:
            out += value.asBool() ? "true" : "false";
            break;
        case Value::Type::Number:
            out += formatNumber(value.asNumber());
            break;
        case Value::Type::String:
            appendEscaped(out, value.asString());
            break;
        case Value::Type::Array: {
            const Array& array = value.asArray();
            if (array.empty()) {
                out += "[]";
                break;
            }
            out += "[";
            out += newline;
            for (std::size_t i = 0; i < array.size(); ++i) {
                out += pad;
                serializeInto(array[i], indent, depth + 1, out);
                if (i + 1 < array.size()) out += ",";
                out += newline;
            }
            out += closePad;
            out += "]";
            break;
        }
        case Value::Type::Object: {
            const Object& object = value.asObject();
            if (object.empty()) {
                out += "{}";
                break;
            }
            out += "{";
            out += newline;
            std::size_t index = 0;
            for (const auto& entry : object) {
                out += pad;
                appendEscaped(out, entry.first);
                out += ":";
                out += space;
                serializeInto(entry.second, indent, depth + 1, out);
                if (++index < object.size()) out += ",";
                out += newline;
            }
            out += closePad;
            out += "}";
            break;
        }
    }
}

class Parser {
public:
    Parser(const std::string& text, std::string& error) : text_(text), error_(error) {}

    bool run(Value& out) {
        skipWhitespace();
        if (!parseValue(out)) return false;
        skipWhitespace();
        if (position_ != text_.size()) {
            fail("unexpected trailing content");
            return false;
        }
        return true;
    }

private:
    bool fail(const std::string& reason) {
        if (error_.empty()) {
            error_ = reason + " at byte " + std::to_string(position_);
        }
        return false;
    }

    void skipWhitespace() {
        while (position_ < text_.size()) {
            const char c = text_[position_];
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
                ++position_;
            } else {
                break;
            }
        }
    }

    bool parseValue(Value& out) {
        if (position_ >= text_.size()) return fail("unexpected end of input");
        switch (text_[position_]) {
            case '{': return parseObject(out);
            case '[': return parseArray(out);
            case '"': {
                std::string text;
                if (!parseString(text)) return false;
                out = Value(std::move(text));
                return true;
            }
            case 't':
                if (text_.compare(position_, 4, "true") == 0) {
                    position_ += 4;
                    out = Value(true);
                    return true;
                }
                return fail("invalid literal");
            case 'f':
                if (text_.compare(position_, 5, "false") == 0) {
                    position_ += 5;
                    out = Value(false);
                    return true;
                }
                return fail("invalid literal");
            case 'n':
                if (text_.compare(position_, 4, "null") == 0) {
                    position_ += 4;
                    out = Value();
                    return true;
                }
                return fail("invalid literal");
            default: return parseNumber(out);
        }
    }

    bool parseObject(Value& out) {
        ++position_;  // '{'
        Object object;
        skipWhitespace();
        if (position_ < text_.size() && text_[position_] == '}') {
            ++position_;
            out = Value(std::move(object));
            return true;
        }
        while (true) {
            skipWhitespace();
            std::string key;
            if (!parseString(key)) return false;
            skipWhitespace();
            if (position_ >= text_.size() || text_[position_] != ':') return fail("expected ':'");
            ++position_;
            skipWhitespace();
            Value member;
            if (!parseValue(member)) return false;
            object[key] = std::move(member);
            skipWhitespace();
            if (position_ >= text_.size()) return fail("unterminated object");
            if (text_[position_] == ',') {
                ++position_;
                continue;
            }
            if (text_[position_] == '}') {
                ++position_;
                out = Value(std::move(object));
                return true;
            }
            return fail("expected ',' or '}'");
        }
    }

    bool parseArray(Value& out) {
        ++position_;  // '['
        Array array;
        skipWhitespace();
        if (position_ < text_.size() && text_[position_] == ']') {
            ++position_;
            out = Value(std::move(array));
            return true;
        }
        while (true) {
            skipWhitespace();
            Value element;
            if (!parseValue(element)) return false;
            array.push_back(std::move(element));
            skipWhitespace();
            if (position_ >= text_.size()) return fail("unterminated array");
            if (text_[position_] == ',') {
                ++position_;
                continue;
            }
            if (text_[position_] == ']') {
                ++position_;
                out = Value(std::move(array));
                return true;
            }
            return fail("expected ',' or ']'");
        }
    }

    bool parseString(std::string& out) {
        if (position_ >= text_.size() || text_[position_] != '"') return fail("expected string");
        ++position_;
        out.clear();
        while (position_ < text_.size()) {
            const unsigned char c = static_cast<unsigned char>(text_[position_]);
            if (c == '"') {
                ++position_;
                return true;
            }
            if (c == '\\') {
                ++position_;
                if (position_ >= text_.size()) return fail("unterminated escape");
                const char escape = text_[position_++];
                switch (escape) {
                    case '"': out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/': out.push_back('/'); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    case 'u': {
                        unsigned int codePoint = 0;
                        if (!parseHex4(codePoint)) return false;
                        if (codePoint >= 0xD800 && codePoint <= 0xDBFF) {
                            // Surrogate pair.
                            if (position_ + 1 < text_.size() && text_[position_] == '\\' &&
                                text_[position_ + 1] == 'u') {
                                position_ += 2;
                                unsigned int low = 0;
                                if (!parseHex4(low)) return false;
                                if (low >= 0xDC00 && low <= 0xDFFF) {
                                    codePoint = 0x10000 + ((codePoint - 0xD800) << 10) + (low - 0xDC00);
                                } else {
                                    codePoint = 0xFFFD;
                                }
                            } else {
                                codePoint = 0xFFFD;
                            }
                        } else if (codePoint >= 0xDC00 && codePoint <= 0xDFFF) {
                            codePoint = 0xFFFD;
                        }
                        appendUtf8(out, codePoint);
                        break;
                    }
                    default: return fail("invalid escape");
                }
                continue;
            }
            if (c < 0x20) return fail("control character in string");
            out.push_back(static_cast<char>(c));
            ++position_;
        }
        return fail("unterminated string");
    }

    bool parseHex4(unsigned int& out) {
        if (position_ + 4 > text_.size()) return fail("truncated \\u escape");
        out = 0;
        for (int i = 0; i < 4; ++i) {
            const char c = text_[position_++];
            out <<= 4;
            if (c >= '0' && c <= '9') {
                out |= static_cast<unsigned int>(c - '0');
            } else if (c >= 'a' && c <= 'f') {
                out |= static_cast<unsigned int>(c - 'a' + 10);
            } else if (c >= 'A' && c <= 'F') {
                out |= static_cast<unsigned int>(c - 'A' + 10);
            } else {
                return fail("invalid hex digit");
            }
        }
        return true;
    }

    static void appendUtf8(std::string& out, unsigned int codePoint) {
        if (codePoint <= 0x7F) {
            out.push_back(static_cast<char>(codePoint));
        } else if (codePoint <= 0x7FF) {
            out.push_back(static_cast<char>(0xC0 | (codePoint >> 6)));
            out.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
        } else if (codePoint <= 0xFFFF) {
            out.push_back(static_cast<char>(0xE0 | (codePoint >> 12)));
            out.push_back(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
        } else {
            out.push_back(static_cast<char>(0xF0 | (codePoint >> 18)));
            out.push_back(static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
        }
    }

    bool parseNumber(Value& out) {
        const std::size_t start = position_;
        if (position_ < text_.size() && (text_[position_] == '-' || text_[position_] == '+')) {
            ++position_;
        }
        bool digits = false;
        while (position_ < text_.size() &&
               std::isdigit(static_cast<unsigned char>(text_[position_]))) {
            ++position_;
            digits = true;
        }
        if (position_ < text_.size() && text_[position_] == '.') {
            ++position_;
            while (position_ < text_.size() &&
                   std::isdigit(static_cast<unsigned char>(text_[position_]))) {
                ++position_;
                digits = true;
            }
        }
        if (!digits) return fail("expected value");
        if (position_ < text_.size() && (text_[position_] == 'e' || text_[position_] == 'E')) {
            ++position_;
            if (position_ < text_.size() && (text_[position_] == '-' || text_[position_] == '+')) {
                ++position_;
            }
            bool exponentDigits = false;
            while (position_ < text_.size() &&
                   std::isdigit(static_cast<unsigned char>(text_[position_]))) {
                ++position_;
                exponentDigits = true;
            }
            if (!exponentDigits) return fail("invalid exponent");
        }
        const std::string literal = text_.substr(start, position_ - start);
        out = Value(std::strtod(literal.c_str(), nullptr));
        return true;
    }

    const std::string& text_;
    std::string& error_;
    std::size_t position_ = 0;
};

}  // namespace

const Value* Value::find(const std::string& key) const {
    if (type_ != Type::Object) return nullptr;
    const auto it = object_.find(key);
    return it == object_.end() ? nullptr : &it->second;
}

void Value::set(const std::string& key, Value value) {
    type_ = Type::Object;
    object_[key] = std::move(value);
}

bool Value::getInt(long long& out) const {
    if (type_ != Type::Number) return false;
    if (std::floor(number_) != number_) return false;
    if (std::fabs(number_) > 9007199254740992.0) return false;
    out = static_cast<long long>(number_);
    return true;
}

bool Value::getDouble(double& out) const {
    if (type_ != Type::Number) return false;
    out = number_;
    return true;
}

void Value::push(Value value) {
    type_ = Type::Array;
    array_.push_back(std::move(value));
}

bool parse(const std::string& text, Value& out, std::string& error) {
    error.clear();
    Parser parser(text, error);
    Value parsed;
    if (!parser.run(parsed)) return false;
    out = std::move(parsed);
    return true;
}

std::string serialize(const Value& value, int indent) {
    std::string out;
    serializeInto(value, indent, 0, out);
    return out;
}

}  // namespace json
}  // namespace supermarket
