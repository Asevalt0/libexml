
#ifndef EXML_HPP
#define EXML_HPP

#include <string>
#include <vector>
#include <memory>
#include <variant>
#include <fstream>
#include <sstream>
#include <regex>
#include <algorithm>

class EXMLNode {
public:
    std::string name;
    std::variant<std::vector<std::unique_ptr<EXMLNode>>, std::string, int, bool> data;

    inline bool is_block() const { return std::holds_alternative<std::vector<std::unique_ptr<EXMLNode>>>(data); }
    inline bool is_string() const { return std::holds_alternative<std::string>(data); }
    inline bool is_int() const { return std::holds_alternative<int>(data); }
    inline bool is_bool() const { return std::holds_alternative<bool>(data); }

    inline std::string get_string() const { return is_string() ? std::get<std::string>(data) : ""; }
    inline int get_int() const { return is_int() ? std::get<int>(data) : 0; }
    inline bool get_bool() const { return is_bool() ? std::get<bool>(data) : false; }
    
    inline const EXMLNode* get_child(const std::string& child_name) const {
        if (!is_block()) return nullptr;
        const auto& children = std::get<std::vector<std::unique_ptr<EXMLNode>>>(data);
        for (const auto& child : children) {
            if (child->name == child_name) return child.get();
        }
        return nullptr;
    }
};

class EXMLParser {
private:
    static inline std::string trim(const std::string& str) {
        size_t first = str.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) return "";
        size_t last = str.find_last_not_of(" \t\r\n");
        std::string result = str.substr(first, (last - first + 1));
        if (result.front() == '"' && result.back() == '"' && result.length() >= 2) {
            result = result.substr(1, result.length() - 2);
        }
        return result;
    }

    static inline bool is_number(const std::string& s) {
        return !s.empty() && std::all_of(s.begin(), s.end(), ::isdigit);
    }

public:
    static inline std::unique_ptr<EXMLNode> parse_string(const std::string& source) {
        std::string text = std::regex_replace(source, std::regex(R"(<<-[\s\S]*?->>)"), "");
        text = std::regex_replace(text, std::regex(R"(#.*)"), "");

        auto root = std::make_unique<EXMLNode>();
        root->name = "root";
        root->data = std::vector<std::unique_ptr<EXMLNode>>();

        std::vector<EXMLNode*> stack;
        stack.push_back(root.get());

        std::stringstream ss(text);
        std::string line;

        while (std::getline(ss, line)) {
            line = trim(line);
            if (line.empty()) continue;

            if (line.rfind('[', 0) == 0) {
                size_t pipe_pos = line.find(">>");
                if (pipe_pos != std::string::npos) {
                    std::string block_name = trim(line.substr(1, pipe_pos - 1));
                    auto new_block = std::make_unique<EXMLNode>();
                    new_block->name = block_name;
                    new_block->data = std::vector<std::unique_ptr<EXMLNode>>();
                    EXMLNode* ptr = new_block.get();
                    std::get<std::vector<std::unique_ptr<EXMLNode>>>(stack.back()->data).push_back(std::move(new_block));
                    stack.push_back(ptr);
                }
                continue;
            }

            if (line == "]") {
                if (stack.size() > 1) stack.pop_back();
                continue;
            }

            size_t comma_pos = line.find(',');
            if (comma_pos != std::string::npos) {
                std::string key = trim(line.substr(0, comma_pos));
                std::string val = trim(line.substr(comma_pos + 1));

                auto kv_node = std::make_unique<EXMLNode>();
                kv_node->name = key;

                if (val == "true") kv_node->data = true;
                else if (val == "false") kv_node->data = false;
                else if (is_number(val)) kv_node->data = std::stoi(val);
                else kv_node->data = val;

                std::get<std::vector<std::unique_ptr<EXMLNode>>>(stack.back()->data).push_back(std::move(kv_node));
            }
        }
        return root;
    }

    static inline std::unique_ptr<EXMLNode> parse_file(const std::string& filepath) {
        std::ifstream file(filepath);
        if (!file.is_open()) return nullptr;
        std::stringstream buffer;
        buffer << file.rdbuf();
        return parse_string(buffer.str());
    }
};

#endif
