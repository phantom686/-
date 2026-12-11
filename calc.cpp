#include <cctype>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

enum class TokenType {
    End,
    Number,
    Ident,
    LParen,
    RParen,
    Assign,
    Amp,
    AmpAmp,
    Pipe,
    PipePipe,
    Caret,
    Bang,
    Tilde,
    Semicolon
};

struct Token {
    TokenType type;
    uint64_t value = 0;
    std::string text;
};

class Lexer {
public:
    explicit Lexer(const std::string& input) : src_(input) {}

    std::vector<Token> tokenize() {
        std::vector<Token> tokens;
        while (pos_ < src_.size()) {
            char ch = src_[pos_];
            if (std::isspace(static_cast<unsigned char>(ch))) {
                ++pos_;
                continue;
            }
            if (std::isdigit(static_cast<unsigned char>(ch))) {
                tokens.push_back(readNumber());
                continue;
            }
            if (std::isalpha(static_cast<unsigned char>(ch)) || ch == '_') {
                tokens.push_back(readIdent());
                continue;
            }

            ++pos_;
            switch (ch) {
                case '(': tokens.push_back({TokenType::LParen, 0, "("}); break;
                case ')': tokens.push_back({TokenType::RParen, 0, ")"}); break;
                case '=': tokens.push_back({TokenType::Assign, 0, "="}); break;
                case '^': tokens.push_back({TokenType::Caret, 0, "^"}); break;
                case '!': tokens.push_back({TokenType::Bang, 0, "!"}); break;
                case '~': tokens.push_back({TokenType::Tilde, 0, "~"}); break;
                case ';': tokens.push_back({TokenType::Semicolon, 0, ";"}); break;
                case '&':
                    if (pos_ < src_.size() && src_[pos_] == '&') {
                        ++pos_;
                        tokens.push_back({TokenType::AmpAmp, 0, "&&"});
                    } else {
                        tokens.push_back({TokenType::Amp, 0, "&"});
                    }
                    break;
                case '|':
                    if (pos_ < src_.size() && src_[pos_] == '|') {
                        ++pos_;
                        tokens.push_back({TokenType::PipePipe, 0, "||"});
                    } else {
                        tokens.push_back({TokenType::Pipe, 0, "|"});
                    }
                    break;
                default:
                    throw std::runtime_error(std::string("Неизвестный символ: '") + ch + "'");
            }
        }
        tokens.push_back({TokenType::End, 0, ""});
        return tokens;
    }

private:
    const std::string& src_;
    size_t pos_ = 0;

    Token readNumber() {
        int base = 10;
        if (src_[pos_] == '0' && pos_ + 1 < src_.size()) {
            char prefix = static_cast<char>(std::tolower(static_cast<unsigned char>(src_[pos_ + 1])));
            if (prefix == 'b') {
                base = 2;
                pos_ += 2;
            } else if (prefix == 'x') {
                base = 16;
                pos_ += 2;
            }
        }

        uint64_t val = 0;
        size_t digits = 0;
        while (pos_ < src_.size()) {
            char c = src_[pos_];
            if (c == '_') {
                ++pos_;
                continue;
            }
            int digit = -1;
            if (c >= '0' && c <= '9') {
                digit = c - '0';
            } else if (c >= 'a' && c <= 'f') {
                digit = 10 + (c - 'a');
            } else if (c >= 'A' && c <= 'F') {
                digit = 10 + (c - 'A');
            } else if (std::isalpha(static_cast<unsigned char>(c))) {
                throw std::runtime_error("Некорректный символ в числовом литерале");
            } else {
                break;
            }

            if (digit >= base) {
                throw std::runtime_error("Цифра не соответствует системе счисления литерала");
            }
            val = val * static_cast<uint64_t>(base) + static_cast<uint64_t>(digit);
            ++digits;
            ++pos_;
        }

        if (digits == 0) {
            throw std::runtime_error("Пустой числовой литерал после префикса");
        }
        return {TokenType::Number, val, ""};
    }

    Token readIdent() {
        size_t start = pos_;
        while (pos_ < src_.size() &&
               (std::isalnum(static_cast<unsigned char>(src_[pos_])) || src_[pos_] == '_')) {
            ++pos_;
        }
        return {TokenType::Ident, 0, src_.substr(start, pos_ - start)};
    }
};

class Parser {
public:
    Parser(std::vector<Token> tokens, std::unordered_map<std::string, uint64_t>& vars)
        : tokens_(std::move(tokens)), vars_(vars) {}

    uint64_t parseStatement() {
        uint64_t result = 0;

        if (current().type == TokenType::Ident && isDeclKeyword(current().text)) {
            consume();
            if (current().type != TokenType::Ident || isDeclKeyword(current().text)) {
                throw std::runtime_error("Ожидалось имя переменной после объявления");
            }
            std::string name = consume().text;
            expect(TokenType::Assign, "Ожидался оператор '=' при объявлении переменной");
            result = parseLogicalOr();
            vars_[name] = result;
        } else if (current().type == TokenType::Ident && peek().type == TokenType::Assign) {
            std::string name = consume().text;
            consume();
            result = parseLogicalOr();
            vars_[name] = result;
        } else {
            result = parseLogicalOr();
        }

        if (current().type == TokenType::Semicolon) {
            consume();
        }
        if (current().type != TokenType::End) {
            throw std::runtime_error("Лишние токены в конце выражения");
        }
        return result;
    }

private:
    std::vector<Token> tokens_;
    size_t pos_ = 0;
    std::unordered_map<std::string, uint64_t>& vars_;

    static bool isDeclKeyword(const std::string& text) {
        return text == "let" || text == "var" || text == "int" || text == "bool";
    }

    const Token& current() const { return tokens_[pos_]; }
    const Token& peek() const {
        return (pos_ + 1 < tokens_.size()) ? tokens_[pos_ + 1] : tokens_.back();
    }
    Token consume() { return tokens_[pos_++]; }

    void expect(TokenType type, const std::string& msg) {
        if (current().type != type) {
            throw std::runtime_error(msg);
        }
        consume();
    }

    uint64_t parseLogicalOr() {
        uint64_t left = parseLogicalAnd();
        while (current().type == TokenType::PipePipe) {
            consume();
            uint64_t right = parseLogicalAnd();
            left = ((left != 0) || (right != 0)) ? 1ULL : 0ULL;
        }
        return left;
    }

    uint64_t parseLogicalAnd() {
        uint64_t left = parseBitwiseOr();
        while (current().type == TokenType::AmpAmp) {
            consume();
            uint64_t right = parseBitwiseOr();
            left = ((left != 0) && (right != 0)) ? 1ULL : 0ULL;
        }
        return left;
    }

    uint64_t parseBitwiseOr() {
        uint64_t left = parseBitwiseXor();
        while (current().type == TokenType::Pipe) {
            consume();
            uint64_t right = parseBitwiseXor();
            left |= right;
        }
        return left;
    }

    uint64_t parseBitwiseXor() {
        uint64_t left = parseBitwiseAnd();
        while (current().type == TokenType::Caret) {
            consume();
            uint64_t right = parseBitwiseAnd();
            left ^= right;
        }
        return left;
    }

    uint64_t parseBitwiseAnd() {
        uint64_t left = parseUnary();
        while (current().type == TokenType::Amp) {
            consume();
            uint64_t right = parseUnary();
            left &= right;
        }
        return left;
    }

    uint64_t parseUnary() {
        if (current().type == TokenType::Bang) {
            consume();
            return (parseUnary() == 0) ? 1ULL : 0ULL;
        }
        if (current().type == TokenType::Tilde) {
            consume();
            return ~parseUnary();
        }
        return parsePrimary();
    }

    uint64_t parsePrimary() {
        if (current().type == TokenType::Number) {
            return consume().value;
        }
        if (current().type == TokenType::Ident) {
            std::string name = consume().text;
            auto it = vars_.find(name);
            if (it == vars_.end()) {
                throw std::runtime_error("Необъявленная переменная: " + name);
            }
            return it->second;
        }
        if (current().type == TokenType::LParen) {
            consume();
            uint64_t val = parseLogicalOr();
            expect(TokenType::RParen, "Ожидалась закрывающая скобка ')'");
            return val;
        }
        throw std::runtime_error("Ожидалось число, переменная или '('");
    }
};

std::string toBinary(uint64_t val) {
    if (val == 0) return "0b0";
    std::string bits;
    bool started = false;
    for (int i = 63; i >= 0; --i) {
        if ((val >> i) & 1ULL) {
            started = true;
            bits.push_back('1');
        } else if (started) {
            bits.push_back('0');
        }
    }
    return "0b" + bits;
}

int main() {
    std::unordered_map<std::string, uint64_t> vars;
    std::cout << "Двоичный калькулятор (операторы: && || & | ^ ! ~, скобки, переменные)\n";
    std::cout << "Примеры: let a = 0b1010 | b = 0b1100 | (a ^ b) & ~0b0010\n";
    std::cout << "Команды: vars - список переменных, exit - выход\n\n";

    std::string line;
    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, line)) break;

        if (line == "exit" || line == "quit") break;
        if (line == "vars") {
            if (vars.empty()) {
                std::cout << "(переменных нет)\n";
            } else {
                for (const auto& [k, v] : vars) {
                    std::cout << k << " = " << toBinary(v) << " (" << v << ")\n";
                }
            }
            continue;
        }

        try {
            Lexer lexer(line);
            auto tokens = lexer.tokenize();
            if (tokens.size() == 1 && tokens[0].type == TokenType::End) {
                continue;
            }
            Parser parser(std::move(tokens), vars);
            uint64_t res = parser.parseStatement();
            std::cout << "= " << toBinary(res) << " (" << res << ")\n";
        } catch (const std::exception& e) {
            std::cout << "Ошибка: " << e.what() << '\n';
        }
    }
    return 0;
}
