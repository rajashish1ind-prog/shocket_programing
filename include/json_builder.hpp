#ifndef JSON_BUILDER_HPP
#define JSON_BUILDER_HPP

#include <string>
#include <sstream>
#include <vector>
#include <iomanip>

class JsonBuilder {
private:
    std::ostringstream ss;
    bool needs_comma = false;

public:
    JsonBuilder() {
        ss << "{";
    }

    void start_array(const std::string& key) {
        if (needs_comma) ss << ",";
        ss << "\"" << key << "\":[";
        needs_comma = false;
    }

    void end_array() {
        ss << "]";
        needs_comma = true;
    }

    void add_string(const std::string& key, const std::string& val) {
        if (needs_comma) ss << ",";
        ss << "\"" << key << "\":\"" << escape(val) << "\"";
        needs_comma = true;
    }

    void add_number(const std::string& key, double val, int precision = 2) {
        if (needs_comma) ss << ",";
        ss << "\"" << key << "\":";
        ss << std::fixed << std::setprecision(precision) << val;
        needs_comma = true;
    }

    void add_int(const std::string& key, int64_t val) {
        if (needs_comma) ss << ",";
        ss << "\"" << key << "\":" << val;
        needs_comma = true;
    }

    void add_bool(const std::string& key, bool val) {
        if (needs_comma) ss << ",";
        ss << "\"" << key << "\":" << (val ? "true" : "false");
        needs_comma = true;
    }

    void add_raw_json(const std::string& key, const std::string& raw_json) {
        if (needs_comma) ss << ",";
        ss << "\"" << key << "\":" << raw_json;
        needs_comma = true;
    }

    std::string finish() {
        ss << "}";
        return ss.str();
    }

private:
    std::string escape(const std::string& s) {
        std::string res;
        for (char c : s) {
            if (c == '"') res += "\\\"";
            else if (c == '\\') res += "\\\\";
            else if (c == '\b') res += "\\b";
            else if (c == '\f') res += "\\f";
            else if (c == '\n') res += "\\n";
            else if (c == '\r') res += "\\r";
            else if (c == '\t') res += "\\t";
            else res += c;
        }
        return res;
    }
};

#endif // JSON_BUILDER_HPP
