#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <stdexcept>
#include <cstdint>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <thread>
#include <chrono>
#include <random>
#include <utility>

namespace ds {

static void sleep_ms(double ms) {
    if (ms > 0) {
        std::this_thread::sleep_for(
            std::chrono::milliseconds(static_cast<long long>(ms))
        );
    }
}

#ifdef _WIN32
static WORD get_default_console_attr() {
    static WORD default_attr = []() -> WORD {
        CONSOLE_SCREEN_BUFFER_INFO info;
        HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
        if (h != INVALID_HANDLE_VALUE && GetConsoleScreenBufferInfo(h, &info)) {
            return info.wAttributes;
        }
        return FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
    }();
    return default_attr;
}
#endif

static void set_console_color(const std::string& raw_name, int line) {
    std::string c = raw_name;
    std::transform(c.begin(), c.end(), c.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });

    std::cout << std::flush;

#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    WORD def = get_default_console_attr();
    WORD bg = def & (BACKGROUND_RED | BACKGROUND_GREEN | BACKGROUND_BLUE | BACKGROUND_INTENSITY);
    WORD attr = def;

    if (c == "reset" || c == "default" || c == "normal" || c == "varsayilan") {
        attr = def;
    } else if (c == "red" || c == "kirmizi") {
        attr = bg | FOREGROUND_RED | FOREGROUND_INTENSITY;
    } else if (c == "green" || c == "yesil") {
        attr = bg | FOREGROUND_GREEN | FOREGROUND_INTENSITY;
    } else if (c == "blue" || c == "mavi") {
        attr = bg | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
    } else if (c == "yellow" || c == "sari") {
        attr = bg | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY;
    } else if (c == "purple" || c == "magenta" || c == "mor") {
        attr = bg | FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
    } else if (c == "cyan" || c == "turkuaz") {
        attr = bg | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
    } else if (c == "white" || c == "beyaz") {
        attr = bg | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
    } else if (c == "gray" || c == "grey" || c == "gri") {
        attr = bg | FOREGROUND_INTENSITY;
    } else {
        throw std::runtime_error("Satir " + std::to_string(line) + ": Bilinmeyen renk '" + raw_name + "'");
    }

    if (h != INVALID_HANDLE_VALUE) {
        SetConsoleTextAttribute(h, attr);
    }
#else
    if (c == "reset" || c == "default" || c == "normal" || c == "varsayilan") std::cout << "\033[0m";
    else if (c == "red" || c == "kirmizi") std::cout << "\033[91m";
    else if (c == "green" || c == "yesil") std::cout << "\033[92m";
    else if (c == "yellow" || c == "sari") std::cout << "\033[93m";
    else if (c == "blue" || c == "mavi") std::cout << "\033[94m";
    else if (c == "purple" || c == "magenta" || c == "mor") std::cout << "\033[95m";
    else if (c == "cyan" || c == "turkuaz") std::cout << "\033[96m";
    else if (c == "white" || c == "beyaz") std::cout << "\033[97m";
    else if (c == "gray" || c == "grey" || c == "gri") std::cout << "\033[90m";
    else throw std::runtime_error("Satir " + std::to_string(line) + ": Bilinmeyen renk '" + raw_name + "'");
    std::cout << std::flush;
#endif
}

static void reset_console_color() {
    std::cout << std::flush;
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (h != INVALID_HANDLE_VALUE) {
        SetConsoleTextAttribute(h, get_default_console_attr());
    }
#else
    std::cout << "\033[0m" << std::flush;
#endif
}

static void wait_any_key() {
    reset_console_color();
    std::cout << "\nKapatmak icin herhangi bir tusa basin..." << std::flush;
#ifdef _WIN32
    _getch();
    std::cout << '\n';
#else
    if (isatty(STDIN_FILENO)) {
        struct termios oldt, newt;
        if (tcgetattr(STDIN_FILENO, &oldt) == 0) {
            newt = oldt;
            newt.c_lflag &= ~(ICANON | ECHO);
            tcsetattr(STDIN_FILENO, TCSANOW, &newt);
            char ch = 0;
            ssize_t r = read(STDIN_FILENO, &ch, 1);
            (void)r;
            tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
            std::cout << '\n';
            return;
        }
    }
    std::cin.get();
#endif
}

static std::mt19937& get_rng() {
    static std::mt19937 rng([]() {
        std::random_device rd;
        uint64_t t = static_cast<uint64_t>(
            std::chrono::high_resolution_clock::now().time_since_epoch().count()
        );
        return static_cast<uint32_t>(rd() ^ (t ^ (t >> 32)));
    }());
    return rng;
}

static bool has_ds_extension(const std::string& filename) {
    return filename.size() >= 3 &&
           filename.compare(filename.size() - 3, 3, ".ds") == 0;
}

static int parse_rand_count(const std::string& name) {
    if (name == "rand") return 0;
    if (name.size() > 4 && name.compare(0, 4, "rand") == 0) {
        for (size_t i = 4; i < name.size(); i++) {
            if (!std::isdigit(static_cast<unsigned char>(name[i]))) return -1;
        }
        long long count = std::strtoll(name.c_str() + 4, nullptr, 10);
        if (count < 1 || count > 65535) return -2;
        return static_cast<int>(count);
    }
    return -1;
}

static bool is_reserved_rand_name(const std::string& name) {
    return parse_rand_count(name) != -1;
}

// ==========================================
// 1. LEXER (SÖZCÜK ÇÖZÜMLEYİCİ)
// ==========================================
enum class TokenType {
    NUMBER, STRING, IDENT,
    TRUE_KW, FALSE_KW, IF_KW, ELSE_KW, REPEAT_KW, WHILE_KW, AND_KW, OR_KW,
    PLUS, MINUS, MUL, DIV, BANG,
    EQ, EQEQ, NEQ, LT, GT, LE, GE, ANDAND, OROR,
    LPAREN, RPAREN, LBRACKET, RBRACKET, LBRACE, RBRACE, COMMA,
    NEWLINE, END_OF_FILE
};

struct Token {
    TokenType type;
    std::string text;
    double num = 0.0;
    int line = 1;
};

static bool is_ident_start(unsigned char c) {
    return std::isalpha(c) || c == '_' || c >= 0x80;
}

static bool is_ident_char(unsigned char c) {
    return std::isalnum(c) || c == '_' || c >= 0x80;
}

static std::vector<Token> tokenize(const std::string& src) {
    std::vector<Token> tokens;
    size_t i = 0;
    int line = 1;

    while (i < src.size()) {
        unsigned char c = static_cast<unsigned char>(src[i]);

        if (c == ' ' || c == '\t' || c == '\r') {
            i++;
        } else if (c == '#') {
            while (i < src.size() && src[i] != '\n') i++;
        } else if (c == '\n') {
            tokens.push_back({TokenType::NEWLINE, "\\n", 0.0, line});
            line++;
            i++;
        } else if (std::isdigit(c)) {
            size_t start = i;
            bool dot = false;
            while (i < src.size() && (std::isdigit(static_cast<unsigned char>(src[i])) || src[i] == '.')) {
                if (src[i] == '.') {
                    if (dot) break;
                    dot = true;
                }
                i++;
            }
            std::string num_str = src.substr(start, i - start);
            double val = std::strtod(num_str.c_str(), nullptr);
            tokens.push_back({TokenType::NUMBER, num_str, val, line});
        } else if (c == '"') {
            i++;
            std::string str;
            while (i < src.size() && src[i] != '"') {
                char ch = src[i++];
                if (ch == '\\' && i < src.size()) {
                    char esc = src[i++];
                    if (esc == 'n') ch = '\n';
                    else if (esc == 't') ch = '\t';
                    else ch = esc;
                }
                str.push_back(ch);
            }
            if (i >= src.size() || src[i] != '"') {
                throw std::runtime_error("Satir " + std::to_string(line) + ": Kapatilmamis metin (string)!");
            }
            i++;
            tokens.push_back({TokenType::STRING, str, 0.0, line});
        } else if (is_ident_start(c)) {
            size_t start = i;
            while (i < src.size() && is_ident_char(static_cast<unsigned char>(src[i]))) {
                i++;
            }
            std::string word = src.substr(start, i - start);
            TokenType type = TokenType::IDENT;
            if (word == "true") type = TokenType::TRUE_KW;
            else if (word == "false") type = TokenType::FALSE_KW;
            else if (word == "if") type = TokenType::IF_KW;
            else if (word == "else") type = TokenType::ELSE_KW;
            else if (word == "repeat") type = TokenType::REPEAT_KW;
            else if (word == "while") type = TokenType::WHILE_KW;
            else if (word == "and") type = TokenType::AND_KW;
            else if (word == "or") type = TokenType::OR_KW;
            tokens.push_back({type, std::move(word), 0.0, line});
        } else if (c == '=' && i + 1 < src.size() && src[i + 1] == '=') {
            tokens.push_back({TokenType::EQEQ, "==", 0.0, line});
            i += 2;
        } else if (c == '!' && i + 1 < src.size() && src[i + 1] == '=') {
            tokens.push_back({TokenType::NEQ, "!=", 0.0, line});
            i += 2;
        } else if (c == '<' && i + 1 < src.size() && src[i + 1] == '=') {
            tokens.push_back({TokenType::LE, "<=", 0.0, line});
            i += 2;
        } else if (c == '>' && i + 1 < src.size() && src[i + 1] == '=') {
            tokens.push_back({TokenType::GE, ">=", 0.0, line});
            i += 2;
        } else if (c == '&' && i + 1 < src.size() && src[i + 1] == '&') {
            tokens.push_back({TokenType::ANDAND, "&&", 0.0, line});
            i += 2;
        } else if (c == '|' && i + 1 < src.size() && src[i + 1] == '|') {
            tokens.push_back({TokenType::OROR, "||", 0.0, line});
            i += 2;
        } else {
            TokenType type;
            switch (c) {
                case '+': type = TokenType::PLUS; break;
                case '-': type = TokenType::MINUS; break;
                case '*': type = TokenType::MUL; break;
                case '/': type = TokenType::DIV; break;
                case '!': type = TokenType::BANG; break;
                case '=': type = TokenType::EQ; break;
                case '<': type = TokenType::LT; break;
                case '>': type = TokenType::GT; break;
                case '(': type = TokenType::LPAREN; break;
                case ')': type = TokenType::RPAREN; break;
                case '[': type = TokenType::LBRACKET; break;
                case ']': type = TokenType::RBRACKET; break;
                case '{': type = TokenType::LBRACE; break;
                case '}': type = TokenType::RBRACE; break;
                case ',': type = TokenType::COMMA; break;
                default:
                    throw std::runtime_error("Satir " + std::to_string(line) + ": Taninmayan karakter '" + std::string(1, static_cast<char>(c)) + "'");
            }
            tokens.push_back({type, std::string(1, static_cast<char>(c)), 0.0, line});
            i++;
        }
    }

    tokens.push_back({TokenType::END_OF_FILE, "EOF", 0.0, line});
    return tokens;
}

// ==========================================
// 2. AST (SOYUT SÖZDİZİMİ AĞACI)
// ==========================================
enum class NodeType {
    NUM, BOOL, STR, VAR, VAR_OR_STR, ASSIGN, UNARY, BINOP, LOGIC, CONCAT,
    LIST, INDEX, CALL, ADD_LIST, DEL_LIST, BLOCK, IF, REPEAT, WHILE
};

struct ASTNode {
    NodeType type;
    int line = 1;
    double num = 0.0;
    bool flag = false;
    std::string text;
    TokenType op = TokenType::END_OF_FILE;
    std::unique_ptr<ASTNode> left;
    std::unique_ptr<ASTNode> right;
    std::vector<std::unique_ptr<ASTNode>> args;
    std::vector<std::unique_ptr<ASTNode>> else_args;
};

using ASTPtr = std::unique_ptr<ASTNode>;

static ASTPtr make_node(NodeType type, int line) {
    auto n = std::make_unique<ASTNode>();
    n->type = type;
    n->line = line;
    return n;
}

// ==========================================
// 3. PARSER (AYRIŞTIRICI)
// ==========================================
class Parser {
    const std::vector<Token>& tokens_;
    size_t pos_ = 0;

    const Token& curr() const { return tokens_[pos_]; }
    const Token& peek() const {
        return (pos_ + 1 < tokens_.size()) ? tokens_[pos_ + 1] : tokens_.back();
    }
    void advance() {
        if (pos_ + 1 < tokens_.size()) pos_++;
    }

    static bool can_continue_concat(TokenType t) {
        return t == TokenType::STRING   ||
               t == TokenType::NUMBER   ||
               t == TokenType::TRUE_KW  ||
               t == TokenType::FALSE_KW ||
               t == TokenType::IDENT    ||
               t == TokenType::LPAREN;
    }

    ASTPtr parse_list_mut_call(const std::string& fn_name, NodeType node_type, int line) {
        advance(); // '('
        std::string list_name;

        if (curr().type == TokenType::LBRACKET) {
            advance(); // '['
            if (curr().type != TokenType::IDENT) {
                throw std::runtime_error("Satir " + std::to_string(curr().line) + ": " + fn_name + "([...]) icinde liste degisken adi bekleniyordu");
            }
            list_name = curr().text;
            if (is_reserved_rand_name(list_name)) {
                throw std::runtime_error("Satir " + std::to_string(curr().line) + ": '" + list_name + "' degisken adi olarak kullanilamaz!");
            }
            advance();
            if (curr().type != TokenType::RBRACKET) {
                throw std::runtime_error("Satir " + std::to_string(curr().line) + ": " + fn_name + "([liste]...) sonunda ']' bekleniyordu");
            }
            advance();
            if (curr().type == TokenType::COMMA) advance();
        } else if (curr().type == TokenType::IDENT) {
            list_name = curr().text;
            if (is_reserved_rand_name(list_name)) {
                throw std::runtime_error("Satir " + std::to_string(curr().line) + ": '" + list_name + "' degisken adi olarak kullanilamaz!");
            }
            advance();
            if (curr().type != TokenType::COMMA) {
                throw std::runtime_error("Satir " + std::to_string(curr().line) + ": " + fn_name + "(liste, deger) kullaniminda ',' bekleniyordu");
            }
            advance();
        } else {
            throw std::runtime_error("Satir " + std::to_string(curr().line) + ": " + fn_name + "([liste]deger) veya " + fn_name + "(liste, deger) seklinde kullanilmalidir");
        }

        auto val = parse_expr();
        if (curr().type != TokenType::RPAREN) {
            throw std::runtime_error("Satir " + std::to_string(curr().line) + ": " + fn_name + "(...) cagrisinda ')' eksik");
        }
        advance();

        auto n = make_node(node_type, line);
        n->text = std::move(list_name);
        n->left = std::move(val);
        return n;
    }

    ASTPtr parse_primary() {
        const Token& tok = curr();

        if (tok.type == TokenType::PLUS || tok.type == TokenType::MINUS || tok.type == TokenType::BANG) {
            TokenType op = tok.type;
            int line = tok.line;
            advance();
            auto n = make_node(NodeType::UNARY, line);
            n->op = op;
            n->left = parse_factor();
            return n;
        }
        if (tok.type == TokenType::NUMBER) {
            auto n = make_node(NodeType::NUM, tok.line);
            n->num = tok.num;
            advance();
            return n;
        }
        if (tok.type == TokenType::TRUE_KW || tok.type == TokenType::FALSE_KW) {
            auto n = make_node(NodeType::BOOL, tok.line);
            n->flag = (tok.type == TokenType::TRUE_KW);
            advance();
            return n;
        }
        if (tok.type == TokenType::STRING) {
            auto n = make_node(NodeType::STR, tok.line);
            n->text = tok.text;
            advance();
            return n;
        }
        if (tok.type == TokenType::LPAREN) {
            advance();
            auto n = parse_expr();
            if (curr().type != TokenType::RPAREN) {
                throw std::runtime_error("Satir " + std::to_string(curr().line) + ": ')' bekleniyordu");
            }
            advance();
            return n;
        }
        if (tok.type == TokenType::LBRACKET) {
            int line = tok.line;
            advance();
            auto n = make_node(NodeType::LIST, line);
            while (curr().type == TokenType::NEWLINE) advance();
            if (curr().type != TokenType::RBRACKET) {
                while (true) {
                    while (curr().type == TokenType::NEWLINE) advance();
                    auto elem = parse_expr();
                    if (elem->type == NodeType::VAR) {
                        elem->type = NodeType::VAR_OR_STR;
                    }
                    n->args.push_back(std::move(elem));
                    while (curr().type == TokenType::NEWLINE) advance();
                    if (curr().type == TokenType::COMMA) advance();
                    else break;
                }
            }
            while (curr().type == TokenType::NEWLINE) advance();
            if (curr().type != TokenType::RBRACKET) {
                throw std::runtime_error("Satir " + std::to_string(curr().line) + ": Liste sonunda ']' bekleniyordu");
            }
            advance();
            return n;
        }
        if (tok.type == TokenType::IDENT) {
            std::string name = tok.text;
            int line = tok.line;
            advance();
            if (curr().type == TokenType::LPAREN) {
                if (name == "add") return parse_list_mut_call("add", NodeType::ADD_LIST, line);
                if (name == "del") return parse_list_mut_call("del", NodeType::DEL_LIST, line);
                advance();
                auto n = make_node(NodeType::CALL, line);
                n->text = name;
                if (curr().type != TokenType::RPAREN) {
                    while (true) {
                        n->args.push_back(parse_expr());
                        if (curr().type == TokenType::COMMA) advance();
                        else break;
                    }
                }
                if (curr().type != TokenType::RPAREN) {
                    throw std::runtime_error("Satir " + std::to_string(curr().line) + ": Fonksiyon cagrisinda ')' eksik");
                }
                advance();
                return n;
            }
            if (is_reserved_rand_name(name)) {
                throw std::runtime_error("Satir " + std::to_string(line) + ": '" + name + "' degisken adi olarak kullanilamaz!");
            }
            auto n = make_node(NodeType::VAR, line);
            n->text = name;
            return n;
        }

        throw std::runtime_error("Satir " + std::to_string(tok.line) + ": Gecersiz sozdizimi '" + tok.text + "'");
    }

    ASTPtr parse_factor() {
        auto node = parse_primary();
        while (curr().type == TokenType::LBRACKET) {
            int line = curr().line;
            advance();
            auto idx = parse_expr();
            if (curr().type != TokenType::RBRACKET) {
                throw std::runtime_error("Satir " + std::to_string(curr().line) + ": Indeks sonunda ']' bekleniyordu");
            }
            advance();
            auto n = make_node(NodeType::INDEX, line);
            n->left = std::move(node);
            n->right = std::move(idx);
            node = std::move(n);
        }
        return node;
    }

    ASTPtr parse_term() {
        auto left = parse_factor();
        while (curr().type == TokenType::MUL || curr().type == TokenType::DIV) {
            TokenType op = curr().type;
            int line = curr().line;
            advance();
            auto n = make_node(NodeType::BINOP, line);
            n->op = op;
            n->left = std::move(left);
            n->right = parse_factor();
            left = std::move(n);
        }
        return left;
    }

    ASTPtr parse_add_sub() {
        auto left = parse_term();
        while (curr().type == TokenType::PLUS || curr().type == TokenType::MINUS) {
            TokenType op = curr().type;
            int line = curr().line;
            advance();
            auto n = make_node(NodeType::BINOP, line);
            n->op = op;
            n->left = std::move(left);
            n->right = parse_term();
            left = std::move(n);
        }
        return left;
    }

    ASTPtr parse_comparison() {
        auto left = parse_add_sub();
        while (curr().type == TokenType::EQEQ || curr().type == TokenType::EQ ||
               curr().type == TokenType::NEQ  || curr().type == TokenType::LT ||
               curr().type == TokenType::GT   || curr().type == TokenType::LE ||
               curr().type == TokenType::GE) {
            TokenType op = curr().type;
            if (op == TokenType::EQ) op = TokenType::EQEQ;
            int line = curr().line;
            advance();
            auto n = make_node(NodeType::BINOP, line);
            n->op = op;
            n->left = std::move(left);
            n->right = parse_add_sub();
            left = std::move(n);
        }
        return left;
    }

    ASTPtr parse_and() {
        auto left = parse_comparison();
        while (curr().type == TokenType::AND_KW || curr().type == TokenType::ANDAND) {
            int line = curr().line;
            advance();
            auto n = make_node(NodeType::LOGIC, line);
            n->op = TokenType::AND_KW;
            n->left = std::move(left);
            n->right = parse_comparison();
            left = std::move(n);
        }
        return left;
    }

    ASTPtr parse_or() {
        auto left = parse_and();
        while (curr().type == TokenType::OR_KW || curr().type == TokenType::OROR) {
            int line = curr().line;
            advance();
            auto n = make_node(NodeType::LOGIC, line);
            n->op = TokenType::OR_KW;
            n->left = std::move(left);
            n->right = parse_and();
            left = std::move(n);
        }
        return left;
    }

    ASTPtr parse_expr() {
        auto left = parse_or();
        while (can_continue_concat(curr().type)) {
            int line = curr().line;
            auto n = make_node(NodeType::CONCAT, line);
            n->left = std::move(left);
            n->right = parse_or();
            left = std::move(n);
        }
        return left;
    }

    std::vector<ASTPtr> parse_block_stmts(bool stop_on_else) {
        std::vector<ASTPtr> stmts;
        while (curr().type == TokenType::NEWLINE) advance();
        while (curr().type != TokenType::RBRACE &&
               !(stop_on_else && curr().type == TokenType::ELSE_KW) &&
               curr().type != TokenType::END_OF_FILE) {
            stmts.push_back(parse_statement());
            if (curr().type != TokenType::NEWLINE &&
                curr().type != TokenType::RBRACE &&
                !(stop_on_else && curr().type == TokenType::ELSE_KW) &&
                curr().type != TokenType::END_OF_FILE) {
                throw std::runtime_error("Satir " + std::to_string(curr().line) + ": Beklenmeyen ifade '" + curr().text + "'");
            }
            while (curr().type == TokenType::NEWLINE) advance();
        }
        return stmts;
    }

    ASTPtr parse_repeat() {
        int line = curr().line;
        advance();
        if (curr().type != TokenType::LPAREN) {
            throw std::runtime_error("Satir " + std::to_string(curr().line) + ": repeat(...) icin '(' bekleniyordu");
        }
        advance();
        auto count_expr = parse_expr();
        if (curr().type != TokenType::RPAREN) {
            throw std::runtime_error("Satir " + std::to_string(curr().line) + ": repeat(...) sonunda ')' bekleniyordu");
        }
        advance();
        while (curr().type == TokenType::NEWLINE) advance();
        if (curr().type != TokenType::LBRACE) {
            throw std::runtime_error("Satir " + std::to_string(curr().line) + ": repeat blogu icin '{' bekleniyordu");
        }
        advance();
        auto body = parse_block_stmts(false);
        if (curr().type != TokenType::RBRACE) {
            throw std::runtime_error("Satir " + std::to_string(curr().line) + ": repeat blogu sonunda '}' bekleniyordu");
        }
        advance();

        auto n = make_node(NodeType::REPEAT, line);
        n->left = std::move(count_expr);
        n->args = std::move(body);
        return n;
    }

    ASTPtr parse_while() {
        int line = curr().line;
        advance();
        if (curr().type != TokenType::LPAREN) {
            throw std::runtime_error("Satir " + std::to_string(curr().line) + ": while(...) icin '(' bekleniyordu");
        }
        advance();
        auto cond = parse_expr();
        if (curr().type != TokenType::RPAREN) {
            throw std::runtime_error("Satir " + std::to_string(curr().line) + ": while(...) kosulunun sonunda ')' bekleniyordu");
        }
        advance();
        while (curr().type == TokenType::NEWLINE) advance();
        if (curr().type != TokenType::LBRACE) {
            throw std::runtime_error("Satir " + std::to_string(curr().line) + ": while blogu icin '{' bekleniyordu");
        }
        advance();
        auto body = parse_block_stmts(false);
        if (curr().type != TokenType::RBRACE) {
            throw std::runtime_error("Satir " + std::to_string(curr().line) + ": while blogu sonunda '}' bekleniyordu");
        }
        advance();

        auto n = make_node(NodeType::WHILE, line);
        n->left = std::move(cond);
        n->args = std::move(body);
        return n;
    }

    ASTPtr parse_if() {
        int line = curr().line;
        advance();
        if (curr().type != TokenType::LPAREN) {
            throw std::runtime_error("Satir " + std::to_string(curr().line) + ": if(...) icin '(' bekleniyordu");
        }
        advance();
        auto cond = parse_expr();
        if (curr().type != TokenType::RPAREN) {
            throw std::runtime_error("Satir " + std::to_string(curr().line) + ": if(...) kosulunun sonunda ')' bekleniyordu");
        }
        advance();
        while (curr().type == TokenType::NEWLINE) advance();
        if (curr().type != TokenType::LBRACE) {
            throw std::runtime_error("Satir " + std::to_string(curr().line) + ": if blogu icin '{' bekleniyordu");
        }
        advance();

        auto n = make_node(NodeType::IF, line);
        n->left = std::move(cond);
        n->args = parse_block_stmts(true);

        if (curr().type == TokenType::ELSE_KW) {
            advance();
            n->else_args = parse_block_stmts(false);
            if (curr().type != TokenType::RBRACE) {
                throw std::runtime_error("Satir " + std::to_string(curr().line) + ": if/else blogu sonunda '}' bekleniyordu");
            }
            advance();
        } else {
            if (curr().type != TokenType::RBRACE) {
                throw std::runtime_error("Satir " + std::to_string(curr().line) + ": if blogu sonunda '}' bekleniyordu");
            }
            advance();

            size_t saved_pos = pos_;
            while (curr().type == TokenType::NEWLINE) advance();
            if (curr().type == TokenType::ELSE_KW) {
                advance();
                while (curr().type == TokenType::NEWLINE) advance();
                if (curr().type == TokenType::IF_KW) {
                    n->else_args.push_back(parse_if());
                } else {
                    if (curr().type != TokenType::LBRACE) {
                        throw std::runtime_error("Satir " + std::to_string(curr().line) + ": else blogu icin '{' bekleniyordu");
                    }
                    advance();
                    n->else_args = parse_block_stmts(false);
                    if (curr().type != TokenType::RBRACE) {
                        throw std::runtime_error("Satir " + std::to_string(curr().line) + ": else blogu sonunda '}' bekleniyordu");
                    }
                    advance();
                }
            } else {
                pos_ = saved_pos;
            }
        }
        return n;
    }

    ASTPtr parse_statement() {
        if (curr().type == TokenType::IF_KW) return parse_if();
        if (curr().type == TokenType::REPEAT_KW) return parse_repeat();
        if (curr().type == TokenType::WHILE_KW) return parse_while();
        if (curr().type == TokenType::IDENT && peek().type == TokenType::EQ) {
            std::string name = curr().text;
            int line = curr().line;
            if (is_reserved_rand_name(name)) {
                throw std::runtime_error("Satir " + std::to_string(line) + ": '" + name + "' degisken adi olarak kullanilamaz!");
            }
            advance();
            advance();
            auto n = make_node(NodeType::ASSIGN, line);
            n->text = name;
            n->left = parse_expr();
            return n;
        }
        return parse_expr();
    }

public:
    explicit Parser(const std::vector<Token>& tokens) : tokens_(tokens) {}

    std::vector<ASTPtr> parse_all() {
        std::vector<ASTPtr> stmts;
        while (curr().type == TokenType::NEWLINE) advance();
        while (curr().type != TokenType::END_OF_FILE) {
            stmts.push_back(parse_statement());
            if (curr().type != TokenType::NEWLINE && curr().type != TokenType::END_OF_FILE) {
                throw std::runtime_error("Satir " + std::to_string(curr().line) + ": Beklenmeyen ifade '" + curr().text + "'");
            }
            while (curr().type == TokenType::NEWLINE) advance();
        }
        return stmts;
    }
};

// ==========================================
// 4. DEĞER TİPLERİ VE BYTECODE YAPISI
// ==========================================
enum class ValType { UNDEF, NULL_VAL, BOOL, NUM, STR, LIST };

struct Value {
    ValType type = ValType::UNDEF;
    double num = 0.0;
    bool flag = false;
    std::string str;
    std::vector<Value> list;

    static Value make_null() { return {ValType::NULL_VAL, 0.0, false, "", {}}; }
    static Value make_bool(bool b) { return {ValType::BOOL, 0.0, b, "", {}}; }
    static Value make_num(double v) { return {ValType::NUM, v, false, "", {}}; }
    static Value make_str(std::string s) { return {ValType::STR, 0.0, false, std::move(s), {}}; }
    static Value make_list(std::vector<Value> l) { return {ValType::LIST, 0.0, false, "", std::move(l)}; }

    bool is_truthy() const {
        switch (type) {
            case ValType::BOOL: return flag;
            case ValType::NUM:  return num != 0.0;
            case ValType::STR:  return !str.empty();
            case ValType::LIST: return !list.empty();
            default: return false;
        }
    }

    bool equals(const Value& other) const {
        if (type != other.type) return false;
        switch (type) {
            case ValType::NULL_VAL: return true;
            case ValType::BOOL:     return flag == other.flag;
            case ValType::NUM:      return num == other.num;
            case ValType::STR:      return str == other.str;
            case ValType::LIST:
                if (list.size() != other.list.size()) return false;
                for (size_t i = 0; i < list.size(); i++) {
                    if (!list[i].equals(other.list[i])) return false;
                }
                return true;
            default: return false;
        }
    }

    std::string to_string() const {
        if (type == ValType::STR) return str;
        if (type == ValType::BOOL) return flag ? "true" : "false";
        if (type == ValType::NUM) {
            char buf[64];
            std::snprintf(buf, sizeof(buf), "%.15g", num);
            return std::string(buf);
        }
        if (type == ValType::LIST) {
            std::string res;
            for (size_t i = 0; i < list.size(); i++) {
                if (i > 0) res += ' ';
                res += list[i].to_string();
            }
            return res;
        }
        return "null";
    }
};

static Value parse_input_value(const std::string& raw) {
    size_t start = raw.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return Value::make_str("");
    size_t end = raw.find_last_not_of(" \t\r\n");
    std::string trimmed = raw.substr(start, end - start + 1);

    if (trimmed == "true") return Value::make_bool(true);
    if (trimmed == "false") return Value::make_bool(false);

    char* endptr = nullptr;
    double num = std::strtod(trimmed.c_str(), &endptr);
    if (endptr != trimmed.c_str() && *endptr == '\0') {
        return Value::make_num(num);
    }
    return Value::make_str(trimmed);
}

enum class OpCode : uint8_t {
    OP_CONST,
    OP_GET_GLOBAL,
    OP_GET_OR_STR,
    OP_SET_GLOBAL,
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_EQ,
    OP_NEQ,
    OP_LT,
    OP_GT,
    OP_LE,
    OP_GE,
    OP_AND_SHORT,
    OP_OR_SHORT,
    OP_TO_BOOL,
    OP_CONCAT,
    OP_NEG,
    OP_POS,
    OP_NOT,
    OP_MAKE_LIST,
    OP_ADD_LIST,
    OP_DEL_LIST,
    OP_INDEX,
    OP_WRITE,
    OP_SLEEP,
    OP_COLOR,
    OP_INPUT,
    OP_RAND,
    OP_JUMP,
    OP_JUMP_IF_FALSE,
    OP_LOOP,
    OP_REPEAT_INIT,
    OP_REPEAT_NEXT,
    OP_POP,
    OP_HALT
};

struct Chunk {
    std::vector<uint8_t> code;
    std::vector<int> lines;
    std::vector<Value> constants;

    void emit_byte(uint8_t b, int line) {
        code.push_back(b);
        lines.push_back(line);
    }

    void emit_op(OpCode op, int line) {
        emit_byte(static_cast<uint8_t>(op), line);
    }

    void emit_u16(uint16_t val, int line) {
        emit_byte(static_cast<uint8_t>((val >> 8) & 0xFF), line);
        emit_byte(static_cast<uint8_t>(val & 0xFF), line);
    }

    size_t emit_jump(OpCode op, int line) {
        emit_op(op, line);
        emit_u16(0xFFFF, line);
        return code.size() - 2;
    }

    void patch_jump(size_t offset, int line) {
        size_t jump = code.size() - offset - 2;
        if (jump > 65535) {
            throw std::runtime_error("Satir " + std::to_string(line) + ": Atlanacak kod blogu cok buyuk!");
        }
        code[offset] = static_cast<uint8_t>((jump >> 8) & 0xFF);
        code[offset + 1] = static_cast<uint8_t>(jump & 0xFF);
    }

    void emit_loop(OpCode op, size_t loop_start, int line) {
        emit_op(op, line);
        size_t offset = code.size() - loop_start + 2;
        if (offset > 65535) {
            throw std::runtime_error("Satir " + std::to_string(line) + ": Dongu govdesi cok buyuk!");
        }
        emit_u16(static_cast<uint16_t>(offset), line);
    }

    uint16_t add_constant(Value v) {
        constants.push_back(std::move(v));
        return static_cast<uint16_t>(constants.size() - 1);
    }
};

// ==========================================
// 5. BYTECODE COMPILER (DERLEYİCİ)
// ==========================================
struct SymTable {
    std::unordered_map<std::string, uint16_t> map;
    std::vector<std::string> names;

    uint16_t resolve(const std::string& name) {
        auto it = map.find(name);
        if (it != map.end()) return it->second;
        uint16_t slot = static_cast<uint16_t>(names.size());
        names.push_back(name);
        map[name] = slot;
        return slot;
    }
};

static bool is_stmt_node(NodeType t) {
    return t == NodeType::IF || t == NodeType::REPEAT || t == NodeType::WHILE || t == NodeType::BLOCK;
}

static void compile_node(const ASTNode* node, Chunk& chunk, SymTable& sym) {
    int line = node->line;
    switch (node->type) {
        case NodeType::NUM: {
            uint16_t idx = chunk.add_constant(Value::make_num(node->num));
            chunk.emit_op(OpCode::OP_CONST, line);
            chunk.emit_u16(idx, line);
            break;
        }
        case NodeType::BOOL: {
            uint16_t idx = chunk.add_constant(Value::make_bool(node->flag));
            chunk.emit_op(OpCode::OP_CONST, line);
            chunk.emit_u16(idx, line);
            break;
        }
        case NodeType::STR: {
            uint16_t idx = chunk.add_constant(Value::make_str(node->text));
            chunk.emit_op(OpCode::OP_CONST, line);
            chunk.emit_u16(idx, line);
            break;
        }
        case NodeType::VAR: {
            uint16_t slot = sym.resolve(node->text);
            chunk.emit_op(OpCode::OP_GET_GLOBAL, line);
            chunk.emit_u16(slot, line);
            break;
        }
        case NodeType::VAR_OR_STR: {
            uint16_t slot = sym.resolve(node->text);
            chunk.emit_op(OpCode::OP_GET_OR_STR, line);
            chunk.emit_u16(slot, line);
            break;
        }
        case NodeType::ASSIGN: {
            compile_node(node->left.get(), chunk, sym);
            uint16_t slot = sym.resolve(node->text);
            chunk.emit_op(OpCode::OP_SET_GLOBAL, line);
            chunk.emit_u16(slot, line);
            break;
        }
        case NodeType::UNARY: {
            compile_node(node->left.get(), chunk, sym);
            if (node->op == TokenType::MINUS) chunk.emit_op(OpCode::OP_NEG, line);
            else if (node->op == TokenType::BANG) chunk.emit_op(OpCode::OP_NOT, line);
            else chunk.emit_op(OpCode::OP_POS, line);
            break;
        }
        case NodeType::BINOP: {
            compile_node(node->left.get(), chunk, sym);
            compile_node(node->right.get(), chunk, sym);
            switch (node->op) {
                case TokenType::PLUS:  chunk.emit_op(OpCode::OP_ADD, line); break;
                case TokenType::MINUS: chunk.emit_op(OpCode::OP_SUB, line); break;
                case TokenType::MUL:   chunk.emit_op(OpCode::OP_MUL, line); break;
                case TokenType::DIV:   chunk.emit_op(OpCode::OP_DIV, line); break;
                case TokenType::EQEQ:  chunk.emit_op(OpCode::OP_EQ, line); break;
                case TokenType::NEQ:   chunk.emit_op(OpCode::OP_NEQ, line); break;
                case TokenType::LT:    chunk.emit_op(OpCode::OP_LT, line); break;
                case TokenType::GT:    chunk.emit_op(OpCode::OP_GT, line); break;
                case TokenType::LE:    chunk.emit_op(OpCode::OP_LE, line); break;
                case TokenType::GE:    chunk.emit_op(OpCode::OP_GE, line); break;
                default: break;
            }
            break;
        }
        case NodeType::LOGIC: {
            compile_node(node->left.get(), chunk, sym);
            size_t end_jump = chunk.emit_jump(
                node->op == TokenType::AND_KW ? OpCode::OP_AND_SHORT : OpCode::OP_OR_SHORT,
                line
            );
            compile_node(node->right.get(), chunk, sym);
            chunk.emit_op(OpCode::OP_TO_BOOL, line);
            chunk.patch_jump(end_jump, line);
            break;
        }
        case NodeType::CONCAT: {
            compile_node(node->left.get(), chunk, sym);
            compile_node(node->right.get(), chunk, sym);
            chunk.emit_op(OpCode::OP_CONCAT, line);
            break;
        }
        case NodeType::LIST: {
            for (const auto& elem : node->args) {
                compile_node(elem.get(), chunk, sym);
            }
            chunk.emit_op(OpCode::OP_MAKE_LIST, line);
            chunk.emit_u16(static_cast<uint16_t>(node->args.size()), line);
            break;
        }
        case NodeType::ADD_LIST: {
            compile_node(node->left.get(), chunk, sym);
            uint16_t slot = sym.resolve(node->text);
            chunk.emit_op(OpCode::OP_ADD_LIST, line);
            chunk.emit_u16(slot, line);
            break;
        }
        case NodeType::DEL_LIST: {
            compile_node(node->left.get(), chunk, sym);
            uint16_t slot = sym.resolve(node->text);
            chunk.emit_op(OpCode::OP_DEL_LIST, line);
            chunk.emit_u16(slot, line);
            break;
        }
        case NodeType::INDEX: {
            compile_node(node->left.get(), chunk, sym);
            compile_node(node->right.get(), chunk, sym);
            chunk.emit_op(OpCode::OP_INDEX, line);
            break;
        }
        case NodeType::CALL: {
            if (node->args.size() > 255) {
                throw std::runtime_error("Satir " + std::to_string(line) + ": En fazla 255 arguman verilebilir!");
            }
            for (const auto& arg : node->args) {
                compile_node(arg.get(), chunk, sym);
            }
            if (node->text == "write") {
                chunk.emit_op(OpCode::OP_WRITE, line);
                chunk.emit_byte(static_cast<uint8_t>(node->args.size()), line);
            } else if (node->text == "sleep") {
                if (node->args.size() != 1) {
                    throw std::runtime_error("Satir " + std::to_string(line) + ": sleep() tam olarak 1 sayi argumani bekler!");
                }
                chunk.emit_op(OpCode::OP_SLEEP, line);
            } else if (node->text == "color") {
                if (node->args.size() != 1) {
                    throw std::runtime_error("Satir " + std::to_string(line) + ": color() tam olarak 1 renk adi bekler!");
                }
                chunk.emit_op(OpCode::OP_COLOR, line);
            } else if (node->text == "a") {
                chunk.emit_op(OpCode::OP_INPUT, line);
                chunk.emit_byte(static_cast<uint8_t>(node->args.size()), line);
            } else {
                int rcount = parse_rand_count(node->text);
                if (rcount == -2) {
                    throw std::runtime_error("Satir " + std::to_string(line) + ": Gecersiz rand sayisi!");
                }
                if (rcount >= 0) {
                    if (node->args.size() != 2) {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": " + node->text + "(min, max) 2 sayi bekler!");
                    }
                    chunk.emit_op(OpCode::OP_RAND, line);
                    chunk.emit_u16(static_cast<uint16_t>(rcount), line);
                } else {
                    throw std::runtime_error("Satir " + std::to_string(line) + ": Tanimsiz fonksiyon '" + node->text + "'");
                }
            }
            break;
        }
        case NodeType::BLOCK: {
            for (const auto& s : node->args) {
                compile_node(s.get(), chunk, sym);
                if (!is_stmt_node(s->type)) {
                    chunk.emit_op(OpCode::OP_POP, s->line);
                }
            }
            break;
        }
        case NodeType::IF: {
            compile_node(node->left.get(), chunk, sym);
            size_t else_jump = chunk.emit_jump(OpCode::OP_JUMP_IF_FALSE, line);

            for (const auto& s : node->args) {
                compile_node(s.get(), chunk, sym);
                if (!is_stmt_node(s->type)) {
                    chunk.emit_op(OpCode::OP_POP, s->line);
                }
            }

            if (!node->else_args.empty()) {
                size_t end_jump = chunk.emit_jump(OpCode::OP_JUMP, line);
                chunk.patch_jump(else_jump, line);
                for (const auto& s : node->else_args) {
                    compile_node(s.get(), chunk, sym);
                    if (!is_stmt_node(s->type)) {
                        chunk.emit_op(OpCode::OP_POP, s->line);
                    }
                }
                chunk.patch_jump(end_jump, line);
            } else {
                chunk.patch_jump(else_jump, line);
            }
            break;
        }
        case NodeType::REPEAT: {
            compile_node(node->left.get(), chunk, sym);
            size_t end_jump = chunk.emit_jump(OpCode::OP_REPEAT_INIT, line);
            size_t loop_start = chunk.code.size();

            for (const auto& s : node->args) {
                compile_node(s.get(), chunk, sym);
                if (!is_stmt_node(s->type)) {
                    chunk.emit_op(OpCode::OP_POP, s->line);
                }
            }

            chunk.emit_loop(OpCode::OP_REPEAT_NEXT, loop_start, line);
            chunk.patch_jump(end_jump, line);
            break;
        }
        case NodeType::WHILE: {
            size_t loop_start = chunk.code.size();
            compile_node(node->left.get(), chunk, sym);
            size_t exit_jump = chunk.emit_jump(OpCode::OP_JUMP_IF_FALSE, line);

            for (const auto& s : node->args) {
                compile_node(s.get(), chunk, sym);
                if (!is_stmt_node(s->type)) {
                    chunk.emit_op(OpCode::OP_POP, s->line);
                }
            }

            chunk.emit_loop(OpCode::OP_LOOP, loop_start, line);
            chunk.patch_jump(exit_jump, line);
            break;
        }
    }
}

// ==========================================
// 6. VIRTUAL MACHINE (SANAL MAKİNE)
// ==========================================
class VM {
    std::vector<Value> stack_;
    std::vector<Value> globals_;
    std::vector<long long> loop_counters_;

    void push(Value v) { stack_.push_back(std::move(v)); }
    Value pop() {
        Value v = std::move(stack_.back());
        stack_.pop_back();
        return v;
    }

    static uint16_t read_u16(const Chunk& c, size_t& ip) {
        uint16_t val = static_cast<uint16_t>((c.code[ip] << 8) | c.code[ip + 1]);
        ip += 2;
        return val;
    }

public:
    SymTable sym;

    bool should_pause_on_exit() const {
        auto it = sym.map.find("kill");
        if (it == sym.map.end()) return false;
        uint16_t slot = it->second;
        if (slot >= globals_.size()) return false;
        const Value& v = globals_[slot];
        if (v.type == ValType::BOOL) return !v.flag;
        if (v.type == ValType::NUM) return v.num == 0.0;
        return false;
    }

    void run(const Chunk& chunk) {
        stack_.clear();
        loop_counters_.clear();
        if (globals_.size() < sym.names.size()) {
            globals_.resize(sym.names.size());
        }

        size_t ip = 0;
        while (ip < chunk.code.size()) {
            int line = chunk.lines[ip];
            OpCode op = static_cast<OpCode>(chunk.code[ip++]);

            switch (op) {
                case OpCode::OP_CONST: {
                    uint16_t idx = read_u16(chunk, ip);
                    push(chunk.constants[idx]);
                    break;
                }
                case OpCode::OP_GET_GLOBAL: {
                    uint16_t slot = read_u16(chunk, ip);
                    if (globals_[slot].type == ValType::UNDEF) {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": Tanimsiz degisken '" + sym.names[slot] + "'");
                    }
                    push(globals_[slot]);
                    break;
                }
                case OpCode::OP_GET_OR_STR: {
                    uint16_t slot = read_u16(chunk, ip);
                    if (globals_[slot].type == ValType::UNDEF) {
                        push(Value::make_str(sym.names[slot]));
                    } else {
                        push(globals_[slot]);
                    }
                    break;
                }
                case OpCode::OP_SET_GLOBAL: {
                    uint16_t slot = read_u16(chunk, ip);
                    globals_[slot] = stack_.back();
                    break;
                }
                case OpCode::OP_NEG: {
                    Value v = pop();
                    if (v.type != ValType::NUM) {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": '-' sadece sayilarla kullanilir");
                    }
                    push(Value::make_num(-v.num));
                    break;
                }
                case OpCode::OP_POS: {
                    Value v = pop();
                    if (v.type != ValType::NUM) {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": '+' sadece sayilarla kullanilir");
                    }
                    push(std::move(v));
                    break;
                }
                case OpCode::OP_NOT: {
                    Value v = pop();
                    push(Value::make_bool(!v.is_truthy()));
                    break;
                }
                case OpCode::OP_ADD: {
                    Value r = pop();
                    Value l = pop();
                    if (l.type == ValType::STR || r.type == ValType::STR) {
                        push(Value::make_str(l.to_string() + r.to_string()));
                    } else if (l.type == ValType::NUM && r.type == ValType::NUM) {
                        push(Value::make_num(l.num + r.num));
                    } else {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": Gecersiz toplama tipleri");
                    }
                    break;
                }
                case OpCode::OP_CONCAT: {
                    Value r = pop();
                    Value l = pop();
                    push(Value::make_str(l.to_string() + r.to_string()));
                    break;
                }
                case OpCode::OP_SUB: {
                    Value r = pop();
                    Value l = pop();
                    if (l.type != ValType::NUM || r.type != ValType::NUM) {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": Cikarma sadece sayilarla yapilir");
                    }
                    push(Value::make_num(l.num - r.num));
                    break;
                }
                case OpCode::OP_MUL: {
                    Value r = pop();
                    Value l = pop();
                    if (l.type != ValType::NUM || r.type != ValType::NUM) {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": Carpma sadece sayilarla yapilir");
                    }
                    push(Value::make_num(l.num * r.num));
                    break;
                }
                case OpCode::OP_DIV: {
                    Value r = pop();
                    Value l = pop();
                    if (l.type != ValType::NUM || r.type != ValType::NUM) {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": Bolme sadece sayilarla yapilir");
                    }
                    if (r.num == 0.0) {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": Sifira bolme hatasi!");
                    }
                    push(Value::make_num(l.num / r.num));
                    break;
                }
                case OpCode::OP_EQ: {
                    Value r = pop();
                    Value l = pop();
                    push(Value::make_bool(l.equals(r)));
                    break;
                }
                case OpCode::OP_NEQ: {
                    Value r = pop();
                    Value l = pop();
                    push(Value::make_bool(!l.equals(r)));
                    break;
                }
                case OpCode::OP_LT: {
                    Value r = pop();
                    Value l = pop();
                    if (l.type == ValType::NUM && r.type == ValType::NUM) {
                        push(Value::make_bool(l.num < r.num));
                    } else if (l.type == ValType::STR && r.type == ValType::STR) {
                        push(Value::make_bool(l.str < r.str));
                    } else {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": '<' karsilastirmasi ayni tipte sayi veya metin ister");
                    }
                    break;
                }
                case OpCode::OP_GT: {
                    Value r = pop();
                    Value l = pop();
                    if (l.type == ValType::NUM && r.type == ValType::NUM) {
                        push(Value::make_bool(l.num > r.num));
                    } else if (l.type == ValType::STR && r.type == ValType::STR) {
                        push(Value::make_bool(l.str > r.str));
                    } else {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": '>' karsilastirmasi ayni tipte sayi veya metin ister");
                    }
                    break;
                }
                case OpCode::OP_LE: {
                    Value r = pop();
                    Value l = pop();
                    if (l.type == ValType::NUM && r.type == ValType::NUM) {
                        push(Value::make_bool(l.num <= r.num));
                    } else if (l.type == ValType::STR && r.type == ValType::STR) {
                        push(Value::make_bool(l.str <= r.str));
                    } else {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": '<=' karsilastirmasi ayni tipte sayi veya metin ister");
                    }
                    break;
                }
                case OpCode::OP_GE: {
                    Value r = pop();
                    Value l = pop();
                    if (l.type == ValType::NUM && r.type == ValType::NUM) {
                        push(Value::make_bool(l.num >= r.num));
                    } else if (l.type == ValType::STR && r.type == ValType::STR) {
                        push(Value::make_bool(l.str >= r.str));
                    } else {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": '>=' karsilastirmasi ayni tipte sayi veya metin ister");
                    }
                    break;
                }
                case OpCode::OP_AND_SHORT: {
                    uint16_t offset = read_u16(chunk, ip);
                    if (!stack_.back().is_truthy()) {
                        stack_.back() = Value::make_bool(false);
                        ip += offset;
                    } else {
                        stack_.pop_back();
                    }
                    break;
                }
                case OpCode::OP_OR_SHORT: {
                    uint16_t offset = read_u16(chunk, ip);
                    if (stack_.back().is_truthy()) {
                        stack_.back() = Value::make_bool(true);
                        ip += offset;
                    } else {
                        stack_.pop_back();
                    }
                    break;
                }
                case OpCode::OP_TO_BOOL: {
                    Value v = pop();
                    push(Value::make_bool(v.is_truthy()));
                    break;
                }
                case OpCode::OP_MAKE_LIST: {
                    uint16_t count = read_u16(chunk, ip);
                    size_t base = stack_.size() - count;
                    std::vector<Value> elems;
                    elems.reserve(count);
                    for (size_t i = 0; i < count; i++) {
                        elems.push_back(std::move(stack_[base + i]));
                    }
                    stack_.resize(base);
                    push(Value::make_list(std::move(elems)));
                    break;
                }
                case OpCode::OP_ADD_LIST: {
                    uint16_t slot = read_u16(chunk, ip);
                    Value val = pop();
                    if (globals_[slot].type == ValType::UNDEF) {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": Tanimsiz liste '" + sym.names[slot] + "'");
                    }
                    if (globals_[slot].type != ValType::LIST) {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": add() sadece listelere eleman ekleyebilir!");
                    }
                    globals_[slot].list.push_back(std::move(val));
                    push(Value::make_null());
                    break;
                }
                case OpCode::OP_DEL_LIST: {
                    uint16_t slot = read_u16(chunk, ip);
                    Value idx = pop();
                    if (globals_[slot].type == ValType::UNDEF) {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": Tanimsiz liste '" + sym.names[slot] + "'");
                    }
                    if (globals_[slot].type != ValType::LIST) {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": del() sadece listelerden eleman silebilir!");
                    }
                    if (idx.type != ValType::NUM || std::floor(idx.num) != idx.num) {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": del() indeksi tam sayi olmalidir!");
                    }
                    long long pos = static_cast<long long>(idx.num);
                    if (pos < 1 || static_cast<size_t>(pos) > globals_[slot].list.size()) {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": del() indeksi sinir disi!");
                    }
                    globals_[slot].list.erase(globals_[slot].list.begin() + (pos - 1));
                    push(Value::make_null());
                    break;
                }
                case OpCode::OP_INDEX: {
                    Value idx = pop();
                    Value target = pop();
                    if (idx.type != ValType::NUM || std::floor(idx.num) != idx.num) {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": Liste indeksi tam sayi olmalidir!");
                    }
                    long long pos = static_cast<long long>(idx.num);
                    if (target.type == ValType::LIST) {
                        if (pos < 1 || static_cast<size_t>(pos) > target.list.size()) {
                            throw std::runtime_error("Satir " + std::to_string(line) + ": Liste indeksi sinir disi!");
                        }
                        push(target.list[static_cast<size_t>(pos - 1)]);
                    } else {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": Sadece listeler indekslenebilir!");
                    }
                    break;
                }
                case OpCode::OP_WRITE: {
                    uint8_t argc = chunk.code[ip++];
                    size_t base = stack_.size() - argc;
                    for (size_t i = 0; i < argc; i++) {
                        std::cout << stack_[base + i].to_string()
                                  << (i + 1 < argc ? " " : "");
                    }
                    std::cout << '\n' << std::flush;
                    stack_.resize(base);
                    push(Value::make_null());
                    break;
                }
                case OpCode::OP_SLEEP: {
                    Value v = pop();
                    if (v.type != ValType::NUM) {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": sleep() sadece sayi (milisaniye) kabul eder!");
                    }
                    sleep_ms(v.num);
                    push(Value::make_null());
                    break;
                }
                case OpCode::OP_COLOR: {
                    Value v = pop();
                    if (v.type != ValType::STR) {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": color() sadece renk adi (metin) kabul eder!");
                    }
                    set_console_color(v.str, line);
                    push(Value::make_null());
                    break;
                }
                case OpCode::OP_INPUT: {
                    uint8_t argc = chunk.code[ip++];
                    size_t base = stack_.size() - argc;
                    if (argc > 0) {
                        for (size_t i = 0; i < argc; i++) {
                            std::cout << stack_[base + i].to_string()
                                      << (i + 1 < argc ? " " : "");
                        }
                        std::cout << " > " << std::flush;
                    } else {
                        std::cout << "> " << std::flush;
                    }
                    stack_.resize(base);

                    std::string input;
                    if (!std::getline(std::cin, input)) {
                        push(Value::make_str(""));
                    } else {
                        push(parse_input_value(input));
                    }
                    break;
                }
                case OpCode::OP_RAND: {
                    uint16_t count = read_u16(chunk, ip);
                    Value hiVal = pop();
                    Value loVal = pop();
                    if (loVal.type != ValType::NUM || hiVal.type != ValType::NUM) {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": rand sadece sayi araligi kabul eder!");
                    }
                    long long lo = static_cast<long long>(loVal.num);
                    long long hi = static_cast<long long>(hiVal.num);
                    if (lo > hi) std::swap(lo, hi);

                    std::uniform_int_distribution<long long> dist(lo, hi);
                    auto& rng = get_rng();

                    if (count == 0) {
                        push(Value::make_num(static_cast<double>(dist(rng))));
                    } else {
                        std::vector<Value> nums;
                        nums.reserve(count);
                        for (uint16_t i = 0; i < count; i++) {
                            nums.push_back(Value::make_num(static_cast<double>(dist(rng))));
                        }
                        push(Value::make_list(std::move(nums)));
                    }
                    break;
                }
                case OpCode::OP_JUMP: {
                    uint16_t offset = read_u16(chunk, ip);
                    ip += offset;
                    break;
                }
                case OpCode::OP_JUMP_IF_FALSE: {
                    uint16_t offset = read_u16(chunk, ip);
                    Value cond = pop();
                    if (!cond.is_truthy()) {
                        ip += offset;
                    }
                    break;
                }
                case OpCode::OP_LOOP: {
                    uint16_t offset = read_u16(chunk, ip);
                    ip -= offset;
                    break;
                }
                case OpCode::OP_REPEAT_INIT: {
                    uint16_t offset = read_u16(chunk, ip);
                    Value v = pop();
                    if (v.type != ValType::NUM) {
                        throw std::runtime_error("Satir " + std::to_string(line) + ": repeat() sadece sayi kabul eder!");
                    }
                    long long count = static_cast<long long>(v.num);
                    if (count <= 0) {
                        ip += offset;
                    } else {
                        loop_counters_.push_back(count);
                    }
                    break;
                }
                case OpCode::OP_REPEAT_NEXT: {
                    uint16_t offset = read_u16(chunk, ip);
                    if (--loop_counters_.back() > 0) {
                        ip -= offset;
                    } else {
                        loop_counters_.pop_back();
                    }
                    break;
                }
                case OpCode::OP_POP: {
                    pop();
                    break;
                }
                case OpCode::OP_HALT:
                    return;
            }
        }
    }
};

static void run_source(const std::string& src, VM& vm) {
    auto tokens = tokenize(src);
    Parser parser(tokens);
    auto stmts = parser.parse_all();

    Chunk chunk;
    for (const auto& stmt : stmts) {
        compile_node(stmt.get(), chunk, vm.sym);
        if (!is_stmt_node(stmt->type)) {
            chunk.emit_op(OpCode::OP_POP, stmt->line);
        }
    }
    chunk.emit_op(OpCode::OP_HALT, 0);

    vm.run(chunk);
}

} // namespace ds

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    ds::get_default_console_attr();
#endif

    ds::VM vm;

    if (argc > 1) {
        std::string filename = argv[1];
        if (!ds::has_ds_extension(filename)) {
            std::cerr << "Hata: Sadece '.ds' uzantili dosyalar calistirilabilir! (" << filename << ")\n";
            return 1;
        }
        std::ifstream file(filename, std::ios::binary);
        if (!file.is_open()) {
            std::cerr << "Dosya acilamadi: " << filename << "\n";
            return 1;
        }
        std::ostringstream ss;
        ss << file.rdbuf();
        try {
            ds::run_source(ss.str(), vm);
        } catch (const std::exception& e) {
            ds::reset_console_color();
            std::cerr << "Hata: " << e.what() << "\n";
            if (vm.should_pause_on_exit()) ds::wait_any_key();
            return 1;
        }
        if (vm.should_pause_on_exit()) {
            ds::wait_any_key();
        } else {
            ds::reset_console_color();
        }
    } else {
        std::cout << "DScript VM v0.6 (.ds) [C++ Bytecode VM] (Cikmak icin 'exit')\n";
        std::string line;
        while (true) {
            std::cout << ">>> ";
            if (!std::getline(std::cin, line)) break;
            if (line == "exit") break;
            if (line.empty()) continue;
            try {
                ds::run_source(line, vm);
            } catch (const std::exception& e) {
                ds::reset_console_color();
                std::cerr << "Hata: " << e.what() << "\n";
            }
        }
        ds::reset_console_color();
    }

    return 0;
}