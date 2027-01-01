#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <fstream>
#include <filesystem>
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace nex {

struct Error : std::runtime_error {
    std::size_t line, column;
    Error(const std::string& message, std::size_t l = 1, std::size_t c = 1)
        : std::runtime_error(message), line(l), column(c) {}
};

enum class TokenKind { Word, Name, Text, Number, Symbol, Newline, End };
struct Token { TokenKind kind; std::string value; std::size_t line, column; };

class Lexer {
public:
    explicit Lexer(const std::string& source) : source_(source) {}
    std::vector<Token> run() {
        std::vector<Token> tokens;
        while (pos_ < source_.size()) {
            const char ch = peek();
            if (ch == ' ' || ch == '\t' || ch == '\r') { step(); continue; }
            if (ch == '\n') { tokens.push_back({TokenKind::Newline, "\n", line_, column_}); step(); continue; }
            if (ch == '!' && next() == '!') { while (pos_ < source_.size() && peek() != '\n') step(); continue; }
            if (ch == '#' && next() == '#') { tokens.push_back(readText()); continue; }
            if (ch == '"') { tokens.push_back(readName()); continue; }
            if (std::isdigit(static_cast<unsigned char>(ch))) { tokens.push_back(readNumber()); continue; }
            if (wordStart(ch)) { tokens.push_back(readWord()); continue; }
            if (isSymbol(ch)) { tokens.push_back(readSymbol()); continue; }
            throw Error(std::string("unexpected character '") + ch + "'", line_, column_);
        }
        tokens.push_back({TokenKind::End, "<end>", line_, column_});
        return tokens;
    }
private:
    const std::string& source_;
    std::size_t pos_ = 0, line_ = 1, column_ = 1;
    char peek() const { return source_[pos_]; }
    char next() const { return pos_ + 1 < source_.size() ? source_[pos_ + 1] : '\0'; }
    char step() {
        const char ch = source_[pos_++];
        if (ch == '\n') { ++line_; column_ = 1; } else { ++column_; }
        return ch;
    }
    static bool wordStart(char ch) {
        const auto u = static_cast<unsigned char>(ch);
        return std::isalpha(u) || ch == '_' || u >= 0x80;
    }
    static bool wordChar(char ch) {
        const auto u = static_cast<unsigned char>(ch);
        return std::isalnum(u) || ch == '_' || u >= 0x80;
    }
    static bool isSymbol(char ch) {
        return std::string("()[]{},:+-*/%^=!<>").find(ch) != std::string::npos;
    }
    Token readText() {
        const auto line = line_, column = column_;
        step(); step();
        std::string value;
        while (pos_ < source_.size() && !(peek() == '#' && next() == '#')) {
            if (peek() == '\n') throw Error("text literals cannot cross a line", line_, column_);
            value += step();
        }
        if (pos_ >= source_.size()) throw Error("unterminated ## text literal", line, column);
        step(); step();
        // Quotes immediately inside ## delimiters are wrappers, not text content.
        if (value.size() >= 2 && value.front() == '"' && value.back() == '"')
            value = value.substr(1, value.size() - 2);
        return {TokenKind::Text, value, line, column};
    }
    Token readName() {
        const auto line = line_, column = column_;
        step();
        std::string value;
        while (pos_ < source_.size() && peek() != '"') {
            if (peek() == '\n') throw Error("quoted names cannot cross a line", line_, column_);
            if (peek() == '\\') {
                step();
                if (pos_ >= source_.size()) throw Error("unfinished escape in quoted name", line_, column_);
                const char escaped = step();
                if (escaped != '"' && escaped != '\\') throw Error("only quote and backslash escapes are supported", line_, column_ - 1);
                value += escaped;
            } else {
                value += step();
            }
        }
        if (pos_ >= source_.size()) throw Error("unterminated quoted name", line, column);
        step();
        if (value.empty()) throw Error("quoted names cannot be empty", line, column);
        return {TokenKind::Name, value, line, column};
    }
    Token readNumber() {
        const auto line = line_, column = column_;
        std::string value;
        while (pos_ < source_.size() && std::isdigit(static_cast<unsigned char>(peek()))) value += step();
        if (pos_ + 1 < source_.size() && peek() == '.' && std::isdigit(static_cast<unsigned char>(next()))) {
            value += step();
            while (pos_ < source_.size() && std::isdigit(static_cast<unsigned char>(peek()))) value += step();
        }
        return {TokenKind::Number, value, line, column};
    }
    Token readWord() {
        const auto line = line_, column = column_;
        std::string value;
        while (pos_ < source_.size() && wordChar(peek())) value += step();
        static const std::unordered_set<std::string> rustKeywords = {
            "_","as","async","await","break","const","continue","crate","dyn","else","enum","extern","false","fn","for","if","impl","in","let","loop","match","mod","move","mut","pub","ref","return","self","Self","static","struct","super","trait","true","type","unsafe","use","where","while",
            "abstract","become","box","do","final","gen","macro","override","priv","try","typeof","unsized","virtual","yield","union","macro_rules","raw","safe"
        };
        if (rustKeywords.count(value)) throw Error("Rust keyword spelling '" + value + "' is not part of NexLang", line, column);
        return {TokenKind::Word, value, line, column};
    }
    Token readSymbol() {
        const auto line = line_, column = column_;
        std::string value(1, step());
        if ((value == "=" || value == "!" || value == "<" || value == ">") && pos_ < source_.size() && peek() == '=') value += step();
        return {TokenKind::Symbol, value, line, column};
    }
};

enum class Type { Text, Letter, Number, Byte, Decimal, Flag, Empty, List, Record, Memory, Buffer, File, Connection, Process, Task, Dynamic, Invalid };
std::string typeName(Type type) {
    switch (type) {
        case Type::Text: return "text";
        case Type::Letter: return "letter";
        case Type::Number: return "number";
        case Type::Byte: return "byte";
        case Type::Decimal: return "decimal";
        case Type::Flag: return "flag";
        case Type::Empty: return "empty";
        case Type::List: return "list";
        case Type::Record: return "record";
        case Type::Memory: return "memory";
        case Type::Buffer: return "buffer";
        case Type::File: return "file";
        case Type::Connection: return "connection";
        case Type::Process: return "process";
        case Type::Task: return "task";
        case Type::Dynamic: return "raw";
        case Type::Invalid: return "invalid";
    }
    return "invalid";
}
Type parseType(const Token& token) {
    if (token.kind != TokenKind::Word) throw Error("expected a NexLang kind", token.line, token.column);
    if (token.value == "text" || token.value == "textval") return Type::Text;
    if (token.value == "letterval") return Type::Letter;
    if (token.value == "number" || token.value == "wholeval") return Type::Number;
    if (token.value == "byteval") return Type::Byte;
    if (token.value == "decimal" || token.value == "decimalval") return Type::Decimal;
    if (token.value == "flag" || token.value == "truthval") return Type::Flag;
    if (token.value == "empty" || token.value == "emptyval") return Type::Empty;
    if (token.value == "listval") return Type::List;
    if (token.value == "recordval") return Type::Record;
    if (token.value == "memoryval") return Type::Memory;
    if (token.value == "bufferval") return Type::Buffer;
    if (token.value == "fileval") return Type::File;
    if (token.value == "connectionval") return Type::Connection;
    if (token.value == "taskval") return Type::Task;
    if (token.value == "rawval") return Type::Dynamic;
    throw Error("kind '" + token.value + "' is not implemented by this compiler subset", token.line, token.column);
}

enum class ExprKind { Number, Decimal, Infinity, Text, Flag, Empty, FailureMessage, TaskCancelled, Variable, Unary, Binary };
struct Expr;
using ExprPtr = std::shared_ptr<Expr>;
struct Expr {
    ExprKind kind;
    std::string value;
    ExprPtr left, right;
    std::size_t line = 1, column = 1;
    Type inferredType = Type::Invalid;
};
ExprPtr makeExpr(ExprKind kind, std::string value, ExprPtr left = {}, ExprPtr right = {}, std::size_t line = 1, std::size_t column = 1) {
    auto result = std::make_shared<Expr>();
    result->kind = kind; result->value = std::move(value);
    result->left = std::move(left); result->right = std::move(right);
    result->line = line; result->column = column;
    return result;
}

struct Parameter { std::string name; Type type; };
enum class StmtKind { Print, Input, StorageCreate, StorageSet, StorageRead, StorageDelete, Calculate, ListCreate, ListAdd, ListGet, ListDrop, ListSort, ListFind, ListCount, FieldSet, FieldGet, FieldDrop, FieldCount, MemoryAllocate, MemoryRead, MemoryWrite, MemoryRelease, MemoryCount, BufferRead, BufferWrite, BufferCount, FileOpen, FileCreate, FileRead, FileWrite, FileClose, FileErase, OpenPath, RunProcess, EndProcess, AskAccess, InspectSystem, LinkUp, SendPacket, CatchPacket, LinkDown, CheckLink, StartTask, WaitTask, JoinTask, CancelTask, Attempt, RaiseFailure, ClearFailure, Condition, RepeatCount, RepeatDuring, StopCycle, SkipCycle, Function, Return, FunctionCall, Import };
struct Statement {
    StmtKind kind;
    std::string name, action, module;
    Type declaredType = Type::Empty;
    ExprPtr expression;
    std::vector<ExprPtr> arguments;
    std::vector<Parameter> parameters;
    std::vector<Statement> body, otherwiseBody;
    bool exported = false;
    std::size_t line = 1, column = 1;
};
struct Program { std::vector<Statement> statements; };

class ExpressionParser {
public:
    explicit ExpressionParser(const std::vector<Token>& tokens) : tokens_(tokens) {}
    ExprPtr parse() { return parseDeduction(); }
    bool done() const { return index_ == tokens_.size(); }
private:
    const std::vector<Token>& tokens_;
    std::size_t index_ = 0;
    const Token& current() const { return tokens_[index_ < tokens_.size() ? index_ : tokens_.size() - 1]; }
    bool is(TokenKind kind, const std::string& value = "") const {
        return index_ < tokens_.size() && current().kind == kind && (value.empty() || current().value == value);
    }
    bool takeWord(const std::string& value) {
        if (is(TokenKind::Word, value)) { ++index_; return true; }
        return false;
    }
    [[noreturn]] void fail(const std::string& message) const {
        throw Error(message + " (found '" + current().value + "')", current().line, current().column);
    }
    ExprPtr parseDeduction() {
        auto expr = parseOr();
        if (takeWord("deductive_conclusion_marker"))
            return makeExpr(ExprKind::Binary, "implies", expr, parseOr(), expr->line, expr->column);
        if (takeWord("premise_origin_marker"))
            return makeExpr(ExprKind::Binary, "because", expr, parseOr(), expr->line, expr->column);
        return expr;
    }
    ExprPtr parseOr() {
        auto expr = parseXor();
        while (takeWord("or") || takeWord("disjunctive_operator"))
            expr = makeExpr(ExprKind::Binary, "or", expr, parseXor(), expr->line, expr->column);
        return expr;
    }
    ExprPtr parseXor() {
        auto expr = parseAnd();
        while (takeWord("exclusive_disjunction_operator"))
            expr = makeExpr(ExprKind::Binary, "xor", expr, parseAnd(), expr->line, expr->column);
        return expr;
    }
    ExprPtr parseAnd() {
        auto expr = parseCompare();
        while (takeWord("and") || takeWord("conjunctive_operator"))
            expr = makeExpr(ExprKind::Binary, "and", expr, parseCompare(), expr->line, expr->column);
        return expr;
    }
    ExprPtr parseCompare() {
        auto expr = parseAdd();
        std::string op;
        if (is(TokenKind::Symbol,"==") || is(TokenKind::Symbol,"!=") || is(TokenKind::Symbol,"<") ||
            is(TokenKind::Symbol,">") || is(TokenKind::Symbol,"<=") || is(TokenKind::Symbol,">=")) {
            op = current().value; ++index_;
        } else if (takeWord("inequivalence_operator") || takeWord("differval")) op = "!=";
        else if (takeWord("upperinclusive_operator") || takeWord("atleastval")) op = ">=";
        else if (takeWord("lowerinclusive_operator") || takeWord("atmostval")) op = "<=";
        else if (takeWord("aboveval")) op = ">";
        else if (takeWord("belowval")) op = "<";
        else if (takeWord("matchval")) op = "==";
        if (!op.empty()) expr = makeExpr(ExprKind::Binary, op, expr, parseAdd(), expr->line, expr->column);
        return expr;
    }
    ExprPtr parseAdd() {
        auto expr = parseMultiply();
        while (is(TokenKind::Symbol,"+") || is(TokenKind::Symbol,"-") ||
               is(TokenKind::Word,"plusby") || is(TokenKind::Word,"minusby")) {
            std::string op = current().value; ++index_;
            if (op == "plusby") op = "+";
            if (op == "minusby") op = "-";
            expr = makeExpr(ExprKind::Binary, op, expr, parseMultiply(), expr->line, expr->column);
        }
        return expr;
    }
    ExprPtr parseMultiply() {
        auto expr = parsePower();
        while (is(TokenKind::Symbol,"*") || is(TokenKind::Symbol,"/") || is(TokenKind::Symbol,"%") ||
               is(TokenKind::Word,"timesby") || is(TokenKind::Word,"divideby") || is(TokenKind::Word,"remainby")) {
            std::string op = current().value; ++index_;
            if (op == "timesby") op = "*";
            if (op == "divideby") op = "/";
            if (op == "remainby") op = "%";
            expr = makeExpr(ExprKind::Binary, op, expr, parsePower(), expr->line, expr->column);
        }
        return expr;
    }
    ExprPtr parsePower() {
        auto expr = parseUnary();
        if (is(TokenKind::Symbol,"^") || is(TokenKind::Word,"powerby")) {
            const auto token = current();
            ++index_;
            std::string op = "^";
            expr = makeExpr(ExprKind::Binary, op, expr, parsePower(), token.line, token.column);
        }
        return expr;
    }
    ExprPtr parseUnary() {
        if (takeWord("not") || takeWord("negational_operator")) {
            const auto token = tokens_[index_ - 1];
            return makeExpr(ExprKind::Unary, "not", parseUnary(), {}, token.line, token.column);
        }
        if (is(TokenKind::Symbol,"-")) {
            const auto token = current(); ++index_;
            return makeExpr(ExprKind::Unary, "-", parseUnary(), {}, token.line, token.column);
        }
        return parsePrimary();
    }
    ExprPtr parsePrimary() {
        if (is(TokenKind::Word,"partial_rate_operator")) {
            const auto token = current(); ++index_;
            if (!is(TokenKind::Symbol,"(")) fail("expected '(' after partial-rate operator");
            ++index_;
            auto deltaValue = parseOr();
            if (!is(TokenKind::Symbol,",")) fail("partial_rate_operator expects two values separated by ','");
            ++index_;
            auto deltaCoordinate = parseOr();
            if (!is(TokenKind::Symbol,")")) fail("expected ')' after partial-rate values");
            ++index_;
            return makeExpr(ExprKind::Binary, "partial_rate", deltaValue, deltaCoordinate, token.line, token.column);
        }
        if (is(TokenKind::Word,"unbounded_magnitude_marker")) {
            const auto token = current(); ++index_;
            return makeExpr(ExprKind::Infinity, "", {}, {}, token.line, token.column);
        }
        if (is(TokenKind::Word,"cumulative_aggregation_operator") || is(TokenKind::Word,"multiplicative_aggregation_operator") ||
            is(TokenKind::Word,"gradient_field_operator") || is(TokenKind::Word,"continuous_accumulation_operator")) {
            const auto token = current();
            const std::string aggregate = token.value == "cumulative_aggregation_operator" ? "sum" :
                token.value == "multiplicative_aggregation_operator" ? "product" :
                token.value == "gradient_field_operator" ? "gradient" : "integral";
            ++index_;
            if (!is(TokenKind::Symbol,"(")) fail("expected '(' after aggregation operator");
            ++index_;
            auto value = parseOr();
            if (!is(TokenKind::Symbol,")")) fail("expected ')' after aggregation value");
            ++index_;
            return makeExpr(ExprKind::Unary, aggregate, value, {}, token.line, token.column);
        }
        if (is(TokenKind::Number)) {
            const auto token = current(); ++index_;
            const bool decimal = token.value.find('.') != std::string::npos;
            return makeExpr(decimal ? ExprKind::Decimal : ExprKind::Number, token.value, {}, {}, token.line, token.column);
        }
        if (is(TokenKind::Text)) {
            const auto token = current(); ++index_;
            return makeExpr(ExprKind::Text, token.value, {}, {}, token.line, token.column);
        }
        if (is(TokenKind::Name) || is(TokenKind::Word)) {
            const auto token = current(); ++index_;
            if (token.value == "enabled") return makeExpr(ExprKind::Flag, "1", {}, {}, token.line, token.column);
            if (token.value == "disabled") return makeExpr(ExprKind::Flag, "0", {}, {}, token.line, token.column);
            if (token.value == "empty") return makeExpr(ExprKind::Empty, "", {}, {}, token.line, token.column);
            if (token.value == "failureval") return makeExpr(ExprKind::FailureMessage, "", {}, {}, token.line, token.column);
            if (token.value == "taskcancelled") return makeExpr(ExprKind::TaskCancelled, "", {}, {}, token.line, token.column);
            return makeExpr(ExprKind::Variable, token.value, {}, {}, token.line, token.column);
        }
        if (is(TokenKind::Symbol,"(")) {
            ++index_;
            auto expr = parseOr();
            if (!is(TokenKind::Symbol,")")) fail("expected ')' after expression");
            ++index_;
            return expr;
        }
        fail("expected a value or expression");
    }
};

class LineParser {
public:
    explicit LineParser(const std::vector<Token>& tokens) : tokens_(tokens) {}
    Statement parse() {
        requireWord("when"); requireWord("local"); requireWord("entity");
        if (phrase({"start","action"})) return parseAction();
        if (takeWord("packvals")) {
            Statement s = base(StmtKind::ListCreate); requireWord("values"); s.arguments = readList();
            requireWord("into"); s.name = readName(); ensureEnd(); return s;
        }
        if (takeWord("addval")) {
            Statement s = base(StmtKind::ListAdd); s.expression = readGroup(); requireWord("into");
            s.name = readName(); ensureEnd(); return s;
        }
        if (takeWord("takeval")) {
            Statement s = base(StmtKind::ListGet); requireWord("from"); s.name = readName();
            requireWord("at"); s.expression = readGroup(); requireWord("result"); requireWord("stores");
            requireWord("into"); s.action = readName(); ensureEnd(); return s;
        }
        if (takeWord("dropval")) {
            Statement s = base(StmtKind::ListDrop); requireWord("from"); s.name = readName();
            requireWord("at"); s.expression = readGroup(); ensureEnd(); return s;
        }
        if (takeWord("sortvals")) {
            Statement s = base(StmtKind::ListSort); s.name = readName(); ensureEnd(); return s;
        }
        if (takeWord("findval")) {
            Statement s = base(StmtKind::ListFind); s.expression = readGroup(); requireWord("among");
            s.name = readName(); requireWord("result"); requireWord("stores"); requireWord("into");
            s.action = readName(); ensureEnd(); return s;
        }
        if (takeWord("countvals")) {
            Statement s = base(StmtKind::ListCount); s.name = readName(); requireWord("result");
            requireWord("stores"); requireWord("into"); s.action = readName(); ensureEnd(); return s;
        }
        if (takeWord("countbuf")) {
            Statement s = base(StmtKind::BufferCount);
            s.name = readName(); requireWord("result"); requireWord("stores"); requireWord("into");
            s.action = readName(); ensureEnd(); return s;
        }
        if (takeWord("readf32") || takeWord("readf64") || takeWord("readu32") || takeWord("readi64")) {
            Statement s = base(StmtKind::BufferRead);
            s.module = tokens_[index_ - 1].value.substr(4);
            s.name = readName(); requireWord("at"); s.expression = readGroup();
            requireWord("result"); requireWord("stores"); requireWord("into"); s.action = readName();
            ensureEnd(); return s;
        }
        if (takeWord("writef32") || takeWord("writef64") || takeWord("writeu32") || takeWord("writei64")) {
            Statement s = base(StmtKind::BufferWrite);
            s.module = tokens_[index_ - 1].value.substr(5);
            s.name = readName(); requireWord("at"); s.expression = readGroup();
            requireWord("value"); s.arguments.push_back(readGroup());
            ensureEnd(); return s;
        }
        if (takeWord("allocmem")) {
            Statement s = base(StmtKind::MemoryAllocate); s.expression = readGroup(); requireWord("result");
            requireWord("stores"); requireWord("into"); s.action = readName(); ensureEnd(); return s;
        }
        if (takeWord("writemem")) {
            Statement s = base(StmtKind::MemoryWrite); s.name = readName(); requireWord("at");
            s.expression = readGroup(); requireWord("value"); s.arguments.push_back(readGroup()); ensureEnd(); return s;
        }
        if (takeWord("readmem")) {
            Statement s = base(StmtKind::MemoryRead); s.name = readName(); requireWord("at");
            s.expression = readGroup(); requireWord("result"); requireWord("stores"); requireWord("into");
            s.action = readName(); ensureEnd(); return s;
        }
        if (takeWord("releasemem")) {
            Statement s = base(StmtKind::MemoryRelease); s.name = readName(); ensureEnd(); return s;
        }
        if (takeWord("countmem")) {
            Statement s = base(StmtKind::MemoryCount); s.name = readName(); requireWord("result");
            requireWord("stores"); requireWord("into"); s.action = readName(); ensureEnd(); return s;
        }
        if (takeWord("shiftfield")) {
            Statement s = base(StmtKind::FieldSet); s.name = readName(); requireWord("field");
            s.action = readName(); requireWord("value"); s.expression = readGroup(); ensureEnd(); return s;
        }
        if (takeWord("peekfield")) {
            Statement s = base(StmtKind::FieldGet); s.name = readName(); requireWord("field");
            s.action = readName(); requireWord("result"); requireWord("stores"); requireWord("into");
            s.module = readName(); ensureEnd(); return s;
        }
        if (takeWord("wipefield")) {
            Statement s = base(StmtKind::FieldDrop); s.name = readName(); requireWord("field");
            s.action = readName(); ensureEnd(); return s;
        }
        if (takeWord("countfields")) {
            Statement s = base(StmtKind::FieldCount); s.name = readName(); requireWord("result");
            requireWord("stores"); requireWord("into"); s.action = readName(); ensureEnd(); return s;
        }
        if (takeWord("openpath")) {
            Statement s = base(StmtKind::OpenPath); s.expression = readGroup(); requireWord("result");
            requireWord("stores"); requireWord("into"); s.action = readName(); ensureEnd(); return s;
        }
        if (takeWord("runprocess")) {
            Statement s = base(StmtKind::RunProcess); s.expression = readGroup(); requireWord("result");
            requireWord("stores"); requireWord("into"); s.action = readName(); ensureEnd(); return s;
        }
        if (takeWord("endprocess")) { Statement s = base(StmtKind::EndProcess); s.expression = readGroup(); ensureEnd(); return s; }
        if (takeWord("askaccess")) {
            Statement s = base(StmtKind::AskAccess); requireWord("values"); s.arguments = readList();
            if (s.arguments.size() != 2) fail("askaccess expects a path and an access mode");
            requireWord("result"); requireWord("stores"); requireWord("into"); s.action = readName(); ensureEnd(); return s;
        }
        if (takeWord("inspectsys")) {
            Statement s = base(StmtKind::InspectSystem); s.expression = readGroup(); requireWord("result");
            requireWord("stores"); requireWord("into"); s.action = readName(); ensureEnd(); return s;
        }
        if (takeWord("starttask")) {
            Statement s = base(StmtKind::StartTask); s.name = readName(); requireWord("result");
            requireWord("stores"); requireWord("into"); s.action = readName(); ensureEnd(); return s;
        }
        if (takeWord("waittask")) { Statement s = base(StmtKind::WaitTask); s.name = readName(); ensureEnd(); return s; }
        if (takeWord("jointask")) {
            Statement s = base(StmtKind::JoinTask); s.name = readName(); requireWord("result");
            requireWord("stores"); requireWord("into"); s.action = readName(); ensureEnd(); return s;
        }
        if (takeWord("canceltask")) { Statement s = base(StmtKind::CancelTask); s.name = readName(); ensureEnd(); return s; }
        if (takeWord("linkup")) {
            Statement s = base(StmtKind::LinkUp); requireWord("values"); s.arguments = readList();
            if (s.arguments.size() != 2) fail("linkup expects a host and a port");
            requireWord("result"); requireWord("stores"); requireWord("into"); s.action = readName(); ensureEnd(); return s;
        }
        if (takeWord("sendpacket") || takeWord("askserver")) {
            Statement s = base(StmtKind::SendPacket); s.name = readName(); requireWord("value");
            s.expression = readGroup(); ensureEnd(); return s;
        }
        if (takeWord("catchpacket") || takeWord("answerback")) {
            Statement s = base(StmtKind::CatchPacket); s.name = readName(); requireWord("result");
            requireWord("stores"); requireWord("into"); s.action = readName(); ensureEnd(); return s;
        }
        if (takeWord("linkdown")) { Statement s = base(StmtKind::LinkDown); s.name = readName(); ensureEnd(); return s; }
        if (takeWord("checklink")) {
            Statement s = base(StmtKind::CheckLink); s.name = readName(); requireWord("result");
            requireWord("stores"); requireWord("into"); s.action = readName(); ensureEnd(); return s;
        }
        if (takeWord("openfile")) {
            Statement s = base(StmtKind::FileOpen); s.expression = readGroup(); requireWord("result");
            requireWord("stores"); requireWord("into"); s.action = readName(); ensureEnd(); return s;
        }
        if (takeWord("forgefile")) {
            Statement s = base(StmtKind::FileCreate); s.expression = readGroup(); requireWord("result");
            requireWord("stores"); requireWord("into"); s.action = readName(); ensureEnd(); return s;
        }
        if (takeWord("readfile")) {
            Statement s = base(StmtKind::FileRead); s.name = readName(); requireWord("result");
            requireWord("stores"); requireWord("into"); s.action = readName(); ensureEnd(); return s;
        }
        if (takeWord("writefile")) {
            Statement s = base(StmtKind::FileWrite); s.name = readName(); requireWord("value");
            s.expression = readGroup(); ensureEnd(); return s;
        }
        if (takeWord("closefile")) {
            Statement s = base(StmtKind::FileClose); s.name = readName(); ensureEnd(); return s;
        }
        if (takeWord("erasefile")) {
            Statement s = base(StmtKind::FileErase); s.expression = readGroup(); ensureEnd(); return s;
        }
        if (takeWord("sayforth")) {
            Statement s = base(StmtKind::Print); s.expression = readGroup(); ensureEnd(); return s;
        }
        if (takeWord("doarith")) {
            Statement s = base(StmtKind::Calculate); s.expression = readGroup();
            requireWord("into"); s.name = readName(); ensureEnd(); return s;
        }
        if (takeWord("gatherin")) {
            Statement s = base(StmtKind::Input); requireWord("result"); requireWord("stores");
            requireWord("into"); s.name = readName(); ensureEnd(); return s;
        }
        if (takeWord("stopcycle")) { Statement s = base(StmtKind::StopCycle); ensureEnd(); return s; }
        if (takeWord("skipcycle")) { Statement s = base(StmtKind::SkipCycle); ensureEnd(); return s; }
        if (takeWord("attemptdo")) { Statement s = base(StmtKind::Attempt); ensureEnd(); return s; }
        if (takeWord("raisefail")) { Statement s = base(StmtKind::RaiseFailure); s.expression = readGroup(); ensureEnd(); return s; }
        if (takeWord("clearfail")) { Statement s = base(StmtKind::ClearFailure); ensureEnd(); return s; }
        if (phrase({"create","storage"}) || takeWord("forgeval")) {
            Statement s = base(StmtKind::StorageCreate);
            s.name = readName(); requireWord("kind"); s.declaredType = readType();
            requireWord("value"); s.expression = readGroup(); ensureEnd(); return s;
        }
        if (phrase({"change","storage"}) || takeWord("shiftval")) {
            Statement s = base(StmtKind::StorageSet);
            s.name = readName(); requireWord("value"); s.expression = readGroup(); ensureEnd(); return s;
        }
        if (phrase({"read","storage"}) || takeWord("peekval")) {
            Statement s = base(StmtKind::StorageRead);
            s.name = readName(); requireWord("result"); requireWord("stores"); requireWord("into");
            s.action = readName(); ensureEnd(); return s;
        }
        if (phrase({"delete","storage"}) || takeWord("wipeval")) {
            Statement s = base(StmtKind::StorageDelete); s.name = readName(); ensureEnd(); return s;
        }
        if (phrase({"check","value"}) || takeWord("judgeval") || takeWord("chooseway")) {
            Statement s = base(StmtKind::Condition);
            auto left = makeExpr(ExprKind::Variable, readName(), {}, {}, currentLine_, currentColumn_);
            const auto op = readComparison();
            auto right = readExpression();
            s.expression = makeExpr(ExprKind::Binary, op, left, right, left->line, left->column);
            requireWord("then"); ensureEnd(); return s;
        }
        if (phrase({"repeat","action"}) || takeWord("cycleway")) {
            Statement s;
            s.action = readName();
            if (takeWord("count")) {
                s = base(StmtKind::RepeatCount);
                s.action = lastName_;
                if (!is(TokenKind::Number)) fail("expected a numeric repetition count");
                const auto token = current(); ++index_;
                s.expression = makeExpr(ExprKind::Number, token.value, {}, {}, token.line, token.column);
                requireWord("times"); ensureEnd(); return s;
            }
            if (takeWord("during")) {
                s = base(StmtKind::RepeatDuring); s.action = lastName_;
                requireWord("value");
                auto left = makeExpr(ExprKind::Variable, readName(), {}, {}, currentLine_, currentColumn_);
                const auto op = readComparison();
                auto right = readExpression();
                s.expression = makeExpr(ExprKind::Binary, op, left, right, left->line, left->column);
                ensureEnd(); return s;
            }
            fail("expected count ... times or during value ...");
        }
        if (takeWord("export")) {
            requireWord("function");
            Statement s = base(StmtKind::Function);
            s.exported = true;
            s.name = readName();
            if (s.name.empty() || !(std::isalpha(static_cast<unsigned char>(s.name[0])) || s.name[0] == '_') ||
                !std::all_of(s.name.begin(), s.name.end(), [](unsigned char ch) { return std::isalnum(ch) || ch == '_'; }))
                fail("exported function name must be a C identifier");
            requireWord("inputs"); s.parameters = readParameters();
            requireWord("returns"); s.declaredType = readType(); ensureEnd(); return s;
        }
        if (phrase({"create","function"}) || takeWord("craftproc")) {
            Statement s = base(StmtKind::Function);
            s.name = readName(); requireWord("inputs"); s.parameters = readParameters();
            requireWord("returns"); s.declaredType = readType(); ensureEnd(); return s;
        }
        if (phrase({"result","returns"}) || takeWord("sendback")) {
            Statement s = base(StmtKind::Return);
            if (takeWord("empty")) s.expression = makeExpr(ExprKind::Empty, "");
            else s.expression = readGroup();
            ensureEnd(); return s;
        }
        if (phrase({"start","function"}) || takeWord("runproc")) {
            Statement s = base(StmtKind::FunctionCall);
            s.name = readName(); requireWord("with"); requireWord("values"); s.arguments = readList();
            if (takeWord("result")) {
                requireWord("stores"); requireWord("into"); s.action = readName();
            }
            ensureEnd(); return s;
        }
        if (phrase({"import","module"})) {
            Statement s = base(StmtKind::Import); s.module = readName(); ensureEnd(); return s;
        }
        fail("unsupported NexLang statement; expected a defined when local entity command");
    }
private:
    const std::vector<Token>& tokens_;
    std::size_t index_ = 0;
    std::size_t currentLine_ = 1, currentColumn_ = 1;
    std::string lastName_;
    Statement base(StmtKind kind) const {
        Statement s; s.kind = kind;
        if (!tokens_.empty()) { s.line = tokens_[0].line; s.column = tokens_[0].column; }
        return s;
    }
    const Token& current() const { return tokens_[index_ < tokens_.size() ? index_ : tokens_.size() - 1]; }
    bool is(TokenKind kind, const std::string& value = "") const {
        return index_ < tokens_.size() && current().kind == kind && (value.empty() || current().value == value);
    }
    bool takeWord(const std::string& value) {
        if (is(TokenKind::Word,value)) { ++index_; return true; }
        return false;
    }
    void requireWord(const std::string& value) { if (!takeWord(value)) fail("expected '" + value + "'"); }
    bool phrase(std::initializer_list<const char*> words) {
        std::size_t p = index_;
        for (auto word : words) {
            if (p >= tokens_.size() || tokens_[p].kind != TokenKind::Word || tokens_[p].value != word) return false;
            ++p;
        }
        index_ = p; return true;
    }
    [[noreturn]] void fail(const std::string& message) const {
        const Token& token = current();
        throw Error(message + " (found '" + token.value + "')", token.line, token.column);
    }
    void ensureEnd() const { if (index_ != tokens_.size()) fail("unexpected tokens at end of statement"); }
    std::string readName() {
        if (!is(TokenKind::Name)) fail("expected a quoted name");
        const auto value = current().value; lastName_ = value; ++index_; return value;
    }
    Type readType() { if (index_ >= tokens_.size()) fail("expected a NexLang kind"); const auto token = current(); ++index_; return parseType(token); }
    ExprPtr readExpression() {
        auto end = tokens_.end();
        if (end != tokens_.begin() && (end - 1)->kind == TokenKind::Word && (end - 1)->value == "then") --end;
        std::vector<Token> rest(tokens_.begin() + static_cast<std::ptrdiff_t>(index_), end);
        if (rest.empty()) fail("expected an expression");
        ExpressionParser parser(rest);
        auto expr = parser.parse();
        if (!parser.done()) throw Error("unexpected token in expression", rest.back().line, rest.back().column);
        index_ = static_cast<std::size_t>(end - tokens_.begin()); return expr;
    }
    ExprPtr readGroup() {
        if (!is(TokenKind::Symbol,"(")) fail("expected '(' before expression");
        ++index_;
        const auto start = index_;
        int depth = 0;
        while (index_ < tokens_.size()) {
            if (is(TokenKind::Symbol,"(")) ++depth;
            else if (is(TokenKind::Symbol,")")) {
                if (depth == 0) break;
                --depth;
            }
            ++index_;
        }
        if (!is(TokenKind::Symbol,")")) fail("expected ')' after expression");
        std::vector<Token> inner(tokens_.begin() + static_cast<std::ptrdiff_t>(start),
                                 tokens_.begin() + static_cast<std::ptrdiff_t>(index_));
        ++index_;
        if (inner.empty()) fail("expression cannot be empty");
        ExpressionParser parser(inner);
        auto expr = parser.parse();
        if (!parser.done()) throw Error("unexpected token in expression: '" + inner[0].value + "'", inner[0].line, inner[0].column);
        return expr;
    }
    std::vector<ExprPtr> readList() {
        if (!is(TokenKind::Symbol,"(")) fail("expected '(' before values");
        ++index_;
        std::vector<ExprPtr> values;
        if (is(TokenKind::Symbol,")")) { ++index_; return values; }
        for (;;) {
            const auto start = index_;
            int depth = 0;
            while (index_ < tokens_.size()) {
                if (is(TokenKind::Symbol,"(")) ++depth;
                else if (is(TokenKind::Symbol,")")) { if (depth == 0) break; --depth; }
                else if (is(TokenKind::Symbol,",") && depth == 0) break;
                ++index_;
            }
            if (start == index_) fail("missing value in function call");
            std::vector<Token> part(tokens_.begin() + static_cast<std::ptrdiff_t>(start),
                                    tokens_.begin() + static_cast<std::ptrdiff_t>(index_));
            ExpressionParser parser(part); auto expr = parser.parse();
            if (!parser.done()) throw Error("invalid function argument", part[0].line, part[0].column);
            values.push_back(expr);
            if (is(TokenKind::Symbol,",")) { ++index_; continue; }
            if (is(TokenKind::Symbol,")")) { ++index_; break; }
            fail("expected ',' or ')' in function values");
        }
        return values;
    }
    std::vector<Parameter> readParameters() {
        if (!is(TokenKind::Symbol,"(")) fail("expected '(' before function inputs");
        ++index_;
        std::vector<Parameter> parameters;
        if (is(TokenKind::Symbol,")")) { ++index_; return parameters; }
        for (;;) {
            Parameter p; p.name = readName();
            if (!is(TokenKind::Symbol,":")) fail("expected ':' after parameter name");
            ++index_; p.type = readType(); parameters.push_back(p);
            if (is(TokenKind::Symbol,",")) { ++index_; continue; }
            if (is(TokenKind::Symbol,")")) { ++index_; break; }
            fail("expected ',' or ')' after function input");
        }
        return parameters;
    }
    std::string readComparison() {
        auto tryPhrase = [&](std::initializer_list<const char*> words, const std::string& op) -> bool {
            std::size_t p = index_;
            for (auto word : words) {
                if (p >= tokens_.size() || tokens_[p].kind != TokenKind::Word || tokens_[p].value != word) return false;
                ++p;
            }
            index_ = p; lastName_ = op; return true;
        };
        if (tryPhrase({"greater","than","or","equal","to"},">=")) return lastName_;
        if (tryPhrase({"less","than","or","equal","to"},"<=")) return lastName_;
        if (tryPhrase({"greater","than"},">")) return lastName_;
        if (tryPhrase({"less","than"},"<")) return lastName_;
        if (tryPhrase({"not","equal","to"},"!=")) return lastName_;
        if (takeWord("inequivalence_operator") || takeWord("differval")) return "!=";
        if (takeWord("upperinclusive_operator") || takeWord("atleastval")) return ">=";
        if (takeWord("lowerinclusive_operator") || takeWord("atmostval")) return "<=";
        if (takeWord("aboveval")) return ">";
        if (takeWord("belowval")) return "<";
        if (takeWord("matchval")) return "==";
        if (tryPhrase({"equal","to"},"==")) return lastName_;
        if (takeWord("equals")) return "==";
        fail("expected a comparison phrase");
    }
    Statement parseAction() {
        Statement s = base(StmtKind::Print);
        const auto action = readName();
        if (action == "print") {
            s.kind = StmtKind::Print;
            requireWord("active"); requireWord("text"); requireWord("result"); requireWord("prints");
            s.expression = readGroup(); ensureEnd(); return s;
        }
        if (action == "calculate") {
            s.kind = StmtKind::Calculate;
            requireWord("active"); requireWord("math"); requireWord("result"); requireWord("stores");
            s.expression = readGroup(); requireWord("into"); s.name = readName(); ensureEnd(); return s;
        }
        throw Error("action '" + action + "' is not implemented by this compiler subset", s.line, s.column);
    }
};

class Parser {
public:
    explicit Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {}
    Program parse() {
        Program p;
        p.statements = parseStatements("", false, nullptr);
        return p;
    }
private:
    std::vector<Token> tokens_;
    std::size_t index_ = 0;
    bool atEnd() const { return tokens_[index_].kind == TokenKind::End; }
    void skipNewlines() { while (tokens_[index_].kind == TokenKind::Newline) ++index_; }
    std::vector<Token> readLine() {
        std::vector<Token> line;
        while (tokens_[index_].kind != TokenKind::Newline && tokens_[index_].kind != TokenKind::End) line.push_back(tokens_[index_++]);
        if (tokens_[index_].kind == TokenKind::Newline) ++index_;
        return line;
    }
    bool head(const std::vector<Token>& line, const std::string& first, const std::string& second = "") const {
        return !line.empty() && line[0].kind == TokenKind::Word && line[0].value == first &&
            (second.empty() || (line.size() > 1 && line[1].kind == TokenKind::Word && line[1].value == second));
    }
    std::vector<Statement> parseStatements(const std::string& terminator, bool allowOtherwise,
                                           std::vector<Statement>* otherwiseOut) {
        std::vector<Statement> primary, alternative;
        bool inAlternative = false;
        for (;;) {
            skipNewlines();
            if (atEnd()) {
                if (!terminator.empty()) throw Error("missing end " + terminator, tokens_[index_].line, tokens_[index_].column);
                break;
            }
            auto line = readLine();
            if (line.empty()) continue;
            if (head(line,"end")) {
                const bool aliasEnd = line.size() == 2 &&
                    ((terminator == "repetition" && line[1].value == "cycleway") ||
                     (terminator == "function" && line[1].value == "craftproc"));
                if (line.size() != 2 || (line[1].value != terminator && !aliasEnd) || terminator.empty())
                    throw Error("unexpected or mismatched block terminator", line[0].line, line[0].column);
                break;
            }
            if (head(line,"otherwise") || head(line,"catchfail")) {
                const bool catchMarker = head(line,"catchfail");
                if (!allowOtherwise || inAlternative || line.size() != 1 || (catchMarker && terminator != "attemptdo"))
                    throw Error("unexpected alternative block marker", line[0].line, line[0].column);
                inAlternative = true; continue;
            }
            LineParser lineParser(line);
            Statement statement = lineParser.parse();
            if (statement.kind == StmtKind::Condition) {
                statement.body = parseStatements("condition", true, &statement.otherwiseBody);
            } else if (statement.kind == StmtKind::RepeatCount || statement.kind == StmtKind::RepeatDuring) {
                statement.body = parseStatements("repetition", false, nullptr);
            } else if (statement.kind == StmtKind::Function) {
                statement.body = parseStatements("function", false, nullptr);
            } else if (statement.kind == StmtKind::Attempt) {
                statement.body = parseStatements("attemptdo", true, &statement.otherwiseBody);
            }
            (inAlternative ? alternative : primary).push_back(std::move(statement));
        }
        if (otherwiseOut) *otherwiseOut = std::move(alternative);
        return primary;
    }
};

struct FunctionInfo {
    Type returnType = Type::Empty;
    std::vector<Parameter> parameters;
    std::map<std::string, Type> variables;
    std::set<std::string> declarations;
};

struct SemanticResult {
    std::map<std::string, Type> globals;
    std::set<std::string> globalDeclarations;
    std::map<std::string, FunctionInfo> functions;
};

struct IRExpression;
using IRExpressionPtr = std::shared_ptr<IRExpression>;
struct IRExpression {
    ExprKind kind;
    std::string value;
    Type type = Type::Invalid;
    IRExpressionPtr left, right;
};
struct IRStatement {
    StmtKind kind;
    std::string name, action, module;
    Type declaredType = Type::Empty;
    IRExpressionPtr expression;
    std::vector<IRExpressionPtr> arguments;
    std::vector<IRStatement> body, otherwiseBody;
};
struct IRFunction {
    std::string name;
    Type returnType = Type::Empty;
    std::vector<Parameter> parameters;
    std::set<std::string> declarations;
    std::vector<IRStatement> body;
    bool exported = false;
};
struct IRProgram {
    std::set<std::string> globalDeclarations;
    std::vector<IRStatement> statements;
    std::vector<IRFunction> functions;
};


class TypeChecker {
public:
    SemanticResult check(const Program& program) {
        for (const auto& statement : program.statements) {
            if (statement.kind == StmtKind::Function) {
                if (result_.functions.count(statement.name)) fail(statement, "function '" + statement.name + "' is already declared");
                if (statement.exported) {
                    const auto nativeType = [](Type type) {
                        return type == Type::Number || type == Type::Decimal || type == Type::Flag ||
                               type == Type::Buffer || type == Type::Empty;
                    };
                    if (!nativeType(statement.declaredType)) fail(statement, "exported return kind must be number, decimal, flag, bufferval or empty");
                    for (const auto& parameter : statement.parameters)
                        if (!nativeType(parameter.type) || parameter.type == Type::Empty)
                            fail(statement, "exported inputs must be number, decimal, flag or bufferval");
                }
                FunctionInfo info; info.returnType = statement.declaredType; info.parameters = statement.parameters;
                std::set<std::string> seen;
                for (const auto& parameter : statement.parameters) {
                    if (!seen.insert(parameter.name).second) fail(statement, "duplicate parameter '" + parameter.name + "'");
                }
                result_.functions.emplace(statement.name, std::move(info));
            }
        }
        for (const auto& statement : program.statements) {
            if (statement.kind == StmtKind::Function) {
                auto& info = result_.functions.at(statement.name);
                for (const auto& parameter : statement.parameters) {
                    info.variables[parameter.name] = parameter.type;
                    info.declarations.insert(parameter.name);
                }
                analyzeBlock(statement.body, info.variables, info.declarations, info.returnType, true);
                if (info.returnType != Type::Empty && !returnsOnEveryPath(statement.body))
                    fail(statement, "function '" + statement.name + "' must return " + typeName(info.returnType) + " on every path");
            } else {
                analyzeStatement(statement, result_.globals, result_.globalDeclarations, Type::Empty, false);
            }
        }
        return result_;
    }
private:
    SemanticResult result_;
    int loopDepth_ = 0;
    static bool numeric(Type type) { return type == Type::Number || type == Type::Byte || type == Type::Decimal || type == Type::Dynamic; }
    static bool textual(Type type) { return type == Type::Text || type == Type::Letter || type == Type::Dynamic; }
    static bool compatible(Type actual, Type expected) {
        return actual == expected || actual == Type::Dynamic || expected == Type::Dynamic ||
            (actual == Type::Number && (expected == Type::Decimal || expected == Type::Byte)) ||
            (actual == Type::Byte && expected == Type::Number) ||
            (actual == Type::Text && expected == Type::Letter) ||
            (actual == Type::Letter && expected == Type::Text);
    }
    [[noreturn]] static void fail(const Statement& s, const std::string& message) {
        throw Error(message, s.line, s.column);
    }
    Type infer(const ExprPtr& expr, const std::map<std::string, Type>& variables, const Statement& owner) {
        const Type result = inferImpl(expr, variables, owner);
        expr->inferredType = result;
        return result;
    }
    Type inferImpl(const ExprPtr& expr, const std::map<std::string, Type>& variables, const Statement& owner) {
        switch (expr->kind) {
            case ExprKind::Number:
                try { (void)std::stoll(expr->value); }
                catch (const std::exception&) { fail(owner, "whole-number literal exceeds the supported 64-bit range"); }
                return Type::Number;
            case ExprKind::Decimal:
                try {
                    const double value = std::stod(expr->value);
                    if (!std::isfinite(value)) fail(owner, "decimal literal is outside the supported range");
                } catch (const std::exception&) {
                    fail(owner, "decimal literal is outside the supported range");
                }
                return Type::Decimal;
            case ExprKind::Infinity: return Type::Decimal;
            case ExprKind::Text: return Type::Text;
            case ExprKind::Flag: return Type::Flag;
            case ExprKind::Empty: return Type::Empty;
            case ExprKind::FailureMessage: return Type::Text;
            case ExprKind::TaskCancelled: return Type::Flag;
            case ExprKind::Variable: {
                auto it = variables.find(expr->value);
                if (it == variables.end() || it->second == Type::Invalid)
                    fail(owner, "unknown or deleted storage '" + expr->value + "'");
                return it->second;
            }
            case ExprKind::Unary: {
                const Type inner = infer(expr->left, variables, owner);
                if (expr->value == "not") {
                    if (inner != Type::Flag) fail(owner, "'not' requires a flag value");
                    return Type::Flag;
                }
                if (expr->value == "sum" || expr->value == "product" || expr->value == "gradient" || expr->value == "integral") {
                    if (inner != Type::List) fail(owner, "calculus and aggregation operators require list storage");
                    return expr->value == "gradient" ? Type::List : Type::Dynamic;
                }
                if (!numeric(inner)) fail(owner, "unary minus requires a number or decimal");
                return inner;
            }
            case ExprKind::Binary: {
                const Type left = infer(expr->left, variables, owner);
                const Type right = infer(expr->right, variables, owner);
                const auto& op = expr->value;
                        if (op == "and" || op == "or" || op == "xor" || op == "implies" || op == "because") {
                    if (left != Type::Flag || right != Type::Flag) fail(owner, "logical operators require flag values");
                    return Type::Flag;
                }
                if (op == "==" || op == "!=") {
                    if (!(compatible(left,right) || compatible(right,left)) || left == Type::Empty || right == Type::Empty)
                        fail(owner, "equality operands must have compatible types");
                    return Type::Flag;
                }
                if (op == "partial_rate") {
                    if (!numeric(left) || !numeric(right)) fail(owner, "partial_rate_operator requires numeric differences");
                    return Type::Decimal;
                }
                if (op == "<" || op == ">" || op == "<=" || op == ">=") {
                    if (!numeric(left) || !numeric(right)) fail(owner, "ordering comparisons currently require numeric values");
                    return Type::Flag;
                }
                if (op == "+" && textual(left) && textual(right)) return Type::Text;
                if (!numeric(left) || !numeric(right)) fail(owner, "math operators require numeric values");
                if (op == "/") return Type::Decimal;
                return (left == Type::Decimal || right == Type::Decimal) ? Type::Decimal : Type::Number;
            }
        }
        fail(owner, "invalid expression");
    }
    Type requireVariable(const std::string& name, const std::map<std::string, Type>& variables, const Statement& s) {
        auto it = variables.find(name);
        if (it == variables.end() || it->second == Type::Invalid) fail(s, "unknown or deleted storage '" + name + "'");
        return it->second;
    }
    void assign(const std::string& name, Type type, std::map<std::string, Type>& variables,
                std::set<std::string>& declarations, const Statement& s, bool createAllowed) {
        auto it = variables.find(name);
        if (it == variables.end() || it->second == Type::Invalid) {
            if (!createAllowed) fail(s, "storage '" + name + "' must be created before it is changed");
            variables[name] = type; declarations.insert(name); return;
        }
        if (!compatible(type, it->second)) fail(s, "cannot store " + typeName(type) + " in " + typeName(it->second) + " storage '" + name + "'");
    }
    void analyzeBlock(const std::vector<Statement>& body, std::map<std::string, Type>& variables,
                      std::set<std::string>& declarations, Type returnType, bool inFunction) {
        for (const auto& s : body) analyzeStatement(s, variables, declarations, returnType, inFunction);
    }
    void analyzeStatement(const Statement& s, std::map<std::string, Type>& variables,
                          std::set<std::string>& declarations, Type returnType, bool inFunction) {
        switch (s.kind) {
            case StmtKind::Print:
                infer(s.expression, variables, s); break;
            case StmtKind::Input:
                assign(s.name, Type::Text, variables, declarations, s, true); break;
            case StmtKind::ListCreate: {
                if (variables.count(s.name) && variables.at(s.name) != Type::Invalid)
                    fail(s, "storage '" + s.name + "' already exists");
                for (const auto& item : s.arguments) infer(item, variables, s);
                variables[s.name] = Type::List; declarations.insert(s.name); break;
            }
            case StmtKind::ListAdd: {
                if (requireVariable(s.name, variables, s) != Type::List) fail(s, "addval requires list storage");
                infer(s.expression, variables, s); break;
            }
            case StmtKind::ListGet: {
                if (requireVariable(s.name, variables, s) != Type::List) fail(s, "takeval requires list storage");
                if (!numeric(infer(s.expression, variables, s))) fail(s, "takeval index must be numeric");
                assign(s.action, Type::Dynamic, variables, declarations, s, true); break;
            }
            case StmtKind::ListDrop: {
                if (requireVariable(s.name, variables, s) != Type::List) fail(s, "dropval requires list storage");
                if (!numeric(infer(s.expression, variables, s))) fail(s, "dropval index must be numeric");
                break;
            }
            case StmtKind::ListSort:
                if (requireVariable(s.name, variables, s) != Type::List) fail(s, "sortvals requires list storage");
                break;
            case StmtKind::ListFind: {
                if (requireVariable(s.name, variables, s) != Type::List) fail(s, "findval requires list storage");
                infer(s.expression, variables, s);
                assign(s.action, Type::Number, variables, declarations, s, true); break;
            }
            case StmtKind::ListCount:
                if (requireVariable(s.name, variables, s) != Type::List) fail(s, "countvals requires list storage");
                assign(s.action, Type::Number, variables, declarations, s, true); break;
            case StmtKind::FieldSet:
                if (requireVariable(s.name, variables, s) != Type::Record) fail(s, "shiftfield requires record storage");
                infer(s.expression, variables, s); break;
            case StmtKind::FieldGet:
                if (requireVariable(s.name, variables, s) != Type::Record) fail(s, "peekfield requires record storage");
                assign(s.module, Type::Dynamic, variables, declarations, s, true); break;
            case StmtKind::FieldDrop:
                if (requireVariable(s.name, variables, s) != Type::Record) fail(s, "wipefield requires record storage");
                break;
            case StmtKind::FieldCount:
                if (requireVariable(s.name, variables, s) != Type::Record) fail(s, "countfields requires record storage");
                assign(s.action, Type::Number, variables, declarations, s, true); break;
            case StmtKind::MemoryAllocate:
                if (!numeric(infer(s.expression, variables, s))) fail(s, "allocmem requires a numeric byte count");
                assign(s.action, Type::Memory, variables, declarations, s, true); break;
            case StmtKind::MemoryRead:
                if (requireVariable(s.name, variables, s) != Type::Memory) fail(s, "readmem requires memory storage");
                if (!numeric(infer(s.expression, variables, s))) fail(s, "readmem index must be numeric");
                assign(s.action, Type::Number, variables, declarations, s, true); break;
            case StmtKind::MemoryWrite:
                if (requireVariable(s.name, variables, s) != Type::Memory) fail(s, "writemem requires memory storage");
                if (!numeric(infer(s.expression, variables, s)) || !numeric(infer(s.arguments.at(0), variables, s))) fail(s, "writemem index and byte must be numeric");
                break;
            case StmtKind::MemoryRelease:
                if (requireVariable(s.name, variables, s) != Type::Memory) fail(s, "releasemem requires memory storage");
                variables[s.name] = Type::Invalid; break;
            case StmtKind::MemoryCount:
                if (requireVariable(s.name, variables, s) != Type::Memory) fail(s, "countmem requires memory storage");
                assign(s.action, Type::Number, variables, declarations, s, true); break;
            case StmtKind::BufferCount:
                if (requireVariable(s.name, variables, s) != Type::Buffer) fail(s, "countbuf requires bufferval storage");
                assign(s.action, Type::Number, variables, declarations, s, true);
                break;
            case StmtKind::BufferRead: {
                if (requireVariable(s.name, variables, s) != Type::Buffer) fail(s, "typed buffer reads require bufferval storage");
                if (!numeric(infer(s.expression, variables, s))) fail(s, "typed buffer offset must be numeric");
                const Type resultType = (s.module == "u32" || s.module == "i64") ? Type::Number : Type::Decimal;
                assign(s.action, resultType, variables, declarations, s, true);
                break;
            }
            case StmtKind::BufferWrite:
                if (requireVariable(s.name, variables, s) != Type::Buffer) fail(s, "typed buffer writes require bufferval storage");
                if (!numeric(infer(s.expression, variables, s)) || !numeric(infer(s.arguments.at(0), variables, s)))
                    fail(s, "typed buffer writes require numeric offsets and values");
                break;
            case StmtKind::FileOpen:
            case StmtKind::FileCreate: {
                if (infer(s.expression, variables, s) != Type::Text) fail(s, "file path must be text");
                assign(s.action, Type::File, variables, declarations, s, true); break;
            }
            case StmtKind::FileRead:
                if (requireVariable(s.name, variables, s) != Type::File) fail(s, "readfile requires a file handle");
                assign(s.action, Type::Text, variables, declarations, s, true); break;
            case StmtKind::FileWrite:
                if (requireVariable(s.name, variables, s) != Type::File) fail(s, "writefile requires a file handle");
                if (infer(s.expression, variables, s) != Type::Text) fail(s, "writefile currently writes text values");
                break;
            case StmtKind::FileClose:
                if (requireVariable(s.name, variables, s) != Type::File) fail(s, "closefile requires a file handle");
                variables[s.name] = Type::Invalid; break;
            case StmtKind::FileErase:
                if (infer(s.expression, variables, s) != Type::Text) fail(s, "erasefile path must be text");
                break;
            case StmtKind::OpenPath:
                if (infer(s.expression, variables, s) != Type::Text) fail(s, "openpath requires a text directory path");
                assign(s.action, Type::Text, variables, declarations, s, true); break;
            case StmtKind::RunProcess:
                if (infer(s.expression, variables, s) != Type::Text) fail(s, "runprocess requires a text command");
                assign(s.action, Type::Number, variables, declarations, s, true); break;
            case StmtKind::EndProcess:
                if (!numeric(infer(s.expression, variables, s))) fail(s, "endprocess requires a numeric exit status");
                break;
            case StmtKind::AskAccess:
                if (s.arguments.size() != 2 || infer(s.arguments[0], variables, s) != Type::Text ||
                    infer(s.arguments[1], variables, s) != Type::Text) fail(s, "askaccess requires a text path and text mode");
                assign(s.action, Type::Flag, variables, declarations, s, true); break;
            case StmtKind::InspectSystem:
                if (infer(s.expression, variables, s) != Type::Text) fail(s, "inspectsys requires a text information key");
                assign(s.action, Type::Text, variables, declarations, s, true); break;
            case StmtKind::LinkUp:
                if (s.arguments.size() != 2 || infer(s.arguments[0], variables, s) != Type::Text ||
                    !numeric(infer(s.arguments[1], variables, s))) fail(s, "linkup requires a text host and numeric port");
                assign(s.action, Type::Connection, variables, declarations, s, true); break;
            case StmtKind::SendPacket:
                if (requireVariable(s.name, variables, s) != Type::Connection) fail(s, "sendpacket requires a connection handle");
                if (infer(s.expression, variables, s) != Type::Text) fail(s, "sendpacket requires text payload");
                break;
            case StmtKind::CatchPacket:
                if (requireVariable(s.name, variables, s) != Type::Connection) fail(s, "catchpacket requires a connection handle");
                assign(s.action, Type::Text, variables, declarations, s, true); break;
            case StmtKind::LinkDown:
                if (requireVariable(s.name, variables, s) != Type::Connection) fail(s, "linkdown requires a connection handle");
                variables[s.name] = Type::Invalid; break;
            case StmtKind::CheckLink:
                if (requireVariable(s.name, variables, s) != Type::Connection) fail(s, "checklink requires a connection handle");
                assign(s.action, Type::Flag, variables, declarations, s, true); break;
            case StmtKind::StartTask: {
                auto function = result_.functions.find(s.name);
                if (function == result_.functions.end()) fail(s, "starttask references unknown function '" + s.name + "'");
                if (!function->second.parameters.empty()) fail(s, "starttask currently requires a function with no inputs");
                assign(s.action, Type::Task, variables, declarations, s, true); break;
            }
            case StmtKind::WaitTask:
            case StmtKind::CancelTask:
                if (requireVariable(s.name, variables, s) != Type::Task) fail(s, "task command requires a task handle");
                break;
            case StmtKind::JoinTask:
                if (requireVariable(s.name, variables, s) != Type::Task) fail(s, "jointask requires a task handle");
                assign(s.action, Type::Dynamic, variables, declarations, s, true); break;
            case StmtKind::Attempt: {
                const auto before = variables;
                auto attemptVariables = variables;
                auto catchVariables = variables;
                auto attemptDeclarations = declarations;
                auto catchDeclarations = declarations;
                analyzeBlock(s.body, attemptVariables, attemptDeclarations, returnType, inFunction);
                analyzeBlock(s.otherwiseBody, catchVariables, catchDeclarations, returnType, inFunction);
                for (const auto& entry : before) {
                    const auto attemptIt = attemptVariables.find(entry.first);
                    const auto catchIt = catchVariables.find(entry.first);
                    if (attemptIt == attemptVariables.end() || catchIt == catchVariables.end() ||
                        attemptIt->second == Type::Invalid || catchIt->second == Type::Invalid)
                        variables[entry.first] = Type::Invalid;
                }
                declarations.insert(attemptDeclarations.begin(), attemptDeclarations.end());
                declarations.insert(catchDeclarations.begin(), catchDeclarations.end());
                break;
            }
            case StmtKind::RaiseFailure:
                if (infer(s.expression, variables, s) != Type::Text) fail(s, "raisefail requires a text message");
                break;
            case StmtKind::ClearFailure:
                break;
            case StmtKind::StopCycle:
            case StmtKind::SkipCycle:
                if (loopDepth_ == 0) fail(s, "loop-control commands can only be used inside a repetition");
                break;
            case StmtKind::StorageCreate: {
                if (variables.count(s.name) && variables.at(s.name) != Type::Invalid) fail(s, "storage '" + s.name + "' already exists");
                const auto actual = infer(s.expression, variables, s);
                if (!((s.declaredType == Type::Record || s.declaredType == Type::Task) && actual == Type::Empty) && !compatible(actual, s.declaredType)) fail(s, "initial value kind does not match storage kind");
                variables[s.name] = s.declaredType; declarations.insert(s.name); break;
            }
            case StmtKind::StorageSet: {
                const auto target = requireVariable(s.name, variables, s);
                const auto actual = infer(s.expression, variables, s);
                if (!compatible(actual, target)) fail(s, "assigned value kind does not match storage '" + s.name + "'");
                s.expression->inferredType = target;
                break;
            }
            case StmtKind::StorageRead: {
                const auto source = requireVariable(s.name, variables, s);
                assign(s.action, source, variables, declarations, s, true); break;
            }
            case StmtKind::StorageDelete:
                requireVariable(s.name, variables, s); variables[s.name] = Type::Invalid; break;
            case StmtKind::Calculate: {
                const auto actual = infer(s.expression, variables, s);
                if (actual == Type::Empty || actual == Type::Flag) fail(s, "calculate requires a numeric or text result");
                assign(s.name, actual, variables, declarations, s, true); break;
            }
            case StmtKind::Condition: {
                if (infer(s.expression, variables, s) != Type::Flag) fail(s, "condition must evaluate to a flag");
                const auto before = variables;
                auto thenVariables = variables;
                auto elseVariables = variables;
                auto thenDeclarations = declarations;
                auto elseDeclarations = declarations;
                analyzeBlock(s.body, thenVariables, thenDeclarations, returnType, inFunction);
                analyzeBlock(s.otherwiseBody, elseVariables, elseDeclarations, returnType, inFunction);
                // Only names that existed before the branch can remain visible afterward.
                // A deletion on either possible path makes that storage unsafe to use.
                for (const auto& entry : before) {
                    const auto thenIt = thenVariables.find(entry.first);
                    const auto elseIt = elseVariables.find(entry.first);
                    if (thenIt == thenVariables.end() || elseIt == elseVariables.end() ||
                        thenIt->second == Type::Invalid || elseIt->second == Type::Invalid)
                        variables[entry.first] = Type::Invalid;
                }
                declarations.insert(thenDeclarations.begin(), thenDeclarations.end());
                declarations.insert(elseDeclarations.begin(), elseDeclarations.end());
                break;
            }
            case StmtKind::RepeatCount:
                if (infer(s.expression, variables, s) != Type::Number) fail(s, "repetition count must be a whole number");
                {
                    auto loopVariables = variables;
                    auto loopDeclarations = declarations;
                    ++loopDepth_;
                    analyzeBlock(s.body, loopVariables, loopDeclarations, returnType, inFunction);
                    --loopDepth_;
                    for (const auto& entry : variables) {
                        auto it = loopVariables.find(entry.first);
                        if (it == loopVariables.end() || it->second == Type::Invalid) variables[entry.first] = Type::Invalid;
                    }
                    declarations.insert(loopDeclarations.begin(), loopDeclarations.end());
                }
                break;
            case StmtKind::RepeatDuring:
                if (infer(s.expression, variables, s) != Type::Flag) fail(s, "during condition must evaluate to a flag");
                {
                    auto loopVariables = variables;
                    auto loopDeclarations = declarations;
                    ++loopDepth_;
                    analyzeBlock(s.body, loopVariables, loopDeclarations, returnType, inFunction);
                    --loopDepth_;
                    for (const auto& entry : variables) {
                        auto it = loopVariables.find(entry.first);
                        if (it == loopVariables.end() || it->second == Type::Invalid) variables[entry.first] = Type::Invalid;
                    }
                    declarations.insert(loopDeclarations.begin(), loopDeclarations.end());
                }
                break;
            case StmtKind::Function:
                fail(s, "function declarations must be at the top level");
            case StmtKind::Return: {
                if (!inFunction) fail(s, "result returns can only appear inside a function");
                const auto actual = s.expression->kind == ExprKind::Empty ? Type::Empty : infer(s.expression, variables, s);
                if (s.expression->kind == ExprKind::Empty) s.expression->inferredType = Type::Empty;
                if (!compatible(actual, returnType)) fail(s, "function must return " + typeName(returnType) + ", not " + typeName(actual));
                s.expression->inferredType = returnType;
                break;
            }
            case StmtKind::FunctionCall: {
                auto it = result_.functions.find(s.name);
                if (it == result_.functions.end()) fail(s, "unknown function '" + s.name + "'");
                const auto& function = it->second;
                if (s.arguments.size() != function.parameters.size()) fail(s, "function '" + s.name + "' expects " + std::to_string(function.parameters.size()) + " input(s)");
                for (std::size_t i = 0; i < s.arguments.size(); ++i) {
                    const auto actual = infer(s.arguments[i], variables, s);
                    if (!compatible(actual, function.parameters[i].type))
                        fail(s, "input " + std::to_string(i + 1) + " to '" + s.name + "' must be " + typeName(function.parameters[i].type));
                }
                if (function.returnType == Type::Empty) {
                    if (!s.action.empty()) fail(s, "empty functions must be started without a result destination");
                } else {
                    if (s.action.empty()) fail(s, "non-empty functions require a result destination");
                    assign(s.action, function.returnType, variables, declarations, s, true);
                }
                break;
            }
            case StmtKind::Import:
                if (s.module != "math") fail(s, "module '" + s.module + "' is not implemented by this compiler subset");
                break;
        }
    }
    bool returnsOnEveryPath(const std::vector<Statement>& body) const {
        if (body.empty()) return false;
        const auto& last = body.back();
        if (last.kind == StmtKind::Return) return true;
        if (last.kind == StmtKind::Condition)
            return !last.otherwiseBody.empty() && returnsOnEveryPath(last.body) && returnsOnEveryPath(last.otherwiseBody);
        return false;
    }
};


class IRLowerer {
public:
    IRProgram lower(const Program& source, const SemanticResult& semantic) {
        IRProgram result;
        result.globalDeclarations = semantic.globalDeclarations;
        for (const auto& statement : source.statements) {
            if (statement.kind == StmtKind::Function) {
                const auto& info = semantic.functions.at(statement.name);
                IRFunction function;
                function.name = statement.name;
                function.exported = statement.exported;
                function.returnType = info.returnType;
                function.parameters = info.parameters;
                function.declarations = info.declarations;
                function.body = lowerBlock(statement.body);
                result.functions.push_back(std::move(function));
            } else {
                result.statements.push_back(lowerStatement(statement));
            }
        }
        return result;
    }
private:
    IRExpressionPtr lowerExpression(const ExprPtr& source) {
        if (!source) return {};
        if (source->inferredType == Type::Invalid)
            throw Error("internal IR error: expression reached lowering without a checked type");
        auto result = std::make_shared<IRExpression>();
        result->kind = source->kind;
        result->value = source->value;
        result->type = source->inferredType;
        result->left = lowerExpression(source->left);
        result->right = lowerExpression(source->right);
        return result;
    }
    IRStatement lowerStatement(const Statement& source) {
        IRStatement result;
        result.kind = source.kind;
        result.name = source.name;
        result.action = source.action;
        result.module = source.module;
        result.declaredType = source.declaredType;
        result.expression = lowerExpression(source.expression);
        for (const auto& argument : source.arguments) result.arguments.push_back(lowerExpression(argument));
        result.body = lowerBlock(source.body);
        result.otherwiseBody = lowerBlock(source.otherwiseBody);
        return result;
    }
    std::vector<IRStatement> lowerBlock(const std::vector<Statement>& source) {
        std::vector<IRStatement> result;
        for (const auto& statement : source) result.push_back(lowerStatement(statement));
        return result;
    }
};


std::string cString(const std::string& value) {
    std::ostringstream out;
    for (unsigned char ch : value) {
        switch (ch) {
            case '\\': out << "\\\\"; break;
            case '"': out << "\\\""; break;
            case '\n': out << "\\n"; break;
            case '\r': out << "\\r"; break;
            case '\t': out << "\\t"; break;
            default:
                if (ch < 32 || ch >= 127) {
                    out << "\\" << std::oct << std::setw(3) << std::setfill('0') << static_cast<int>(ch) << std::dec;
                } else out << static_cast<char>(ch);
        }
    }
    return out.str();
}
std::string hexName(const std::string& value) {
    std::ostringstream out;
    out << std::hex << std::setfill('0');
    for (unsigned char ch : value) out << std::setw(2) << static_cast<unsigned int>(ch);
    return out.str().empty() ? "empty" : out.str();
}
std::string variableName(const std::string& name, const std::set<std::string>& parameters) {
    return (parameters.count(name) ? "p_" : "v_") + hexName(name);
}

class CBackend {
public:
    explicit CBackend(const IRProgram& program) : program_(program) {}
    std::string generate() {
        std::ostringstream out;
        out << runtime();
        for (const auto& function : program_.functions) {
            if (function.exported) {
                (void)cAbiType(function.returnType);
                for (const auto& parameter : function.parameters) (void)cAbiType(parameter.type);
            }
        }
        for (const auto& function : program_.functions) {
            out << "static NexValue fn_" << hexName(function.name) << "(" << parameterList(function) << ");\n";
        }
        for (const auto& function : program_.functions) {
            if (function.parameters.empty()) {
                out << "static NexValue _nex_task_body_" << hexName(function.name) << "(void) { return fn_" << hexName(function.name) << "(); }\n";
            }
        }
        out << "\nint main(void) {\n    atexit(nv_release_allocations);\n";
        for (const auto& name : program_.globalDeclarations) out << "    NexValue v_" << hexName(name) << " = nv_empty();\n";
        for (const auto& statement : program_.statements) emitStatement(out, statement, 1, {});
        out << "    return 0;\n}\n";
        for (const auto& function : program_.functions) {
            std::set<std::string> parameters;
            for (const auto& parameter : function.parameters) parameters.insert(parameter.name);
            out << "\nstatic NexValue fn_" << hexName(function.name) << "(" << parameterList(function) << ") {\n";
            for (const auto& name : function.declarations) {
                if (!parameters.count(name)) out << "    NexValue v_" << hexName(name) << " = nv_empty();\n";
            }
            for (const auto& parameter : function.parameters) {
                if (parameter.type == Type::Byte) out << "    p_" << hexName(parameter.name) << " = nv_byte(p_" << hexName(parameter.name) << ");\n";
                else if (parameter.type == Type::Letter) out << "    p_" << hexName(parameter.name) << " = nv_letter(p_" << hexName(parameter.name) << ");\n";
            }
            currentFunctionReturnType_ = function.returnType;
            for (const auto& child : function.body) emitStatement(out, child, 1, parameters);
            currentFunctionReturnType_ = Type::Invalid;
            if (function.returnType == Type::Empty) out << "    return nv_empty();\n";
            out << "}\n";
        }
        for (const auto& function : program_.functions) {
            if (!function.exported) continue;
            out << "\nNEX_EXPORT " << cAbiType(function.returnType) << " " << function.name << "(";
            for (std::size_t i = 0; i < function.parameters.size(); ++i) {
                if (i) out << ", ";
                out << cAbiType(function.parameters[i].type) << " a" << i;
            }
            if (function.parameters.empty()) out << "void";
            out << ") {\n";
            out << "    NexErrorFrame error_frame;\n"
                << "    error_frame.previous = nv_active_error_frame;\n"
                << "    nv_active_error_frame = &error_frame;\n"
                << "    if (setjmp(error_frame.environment) != 0) {\n"
                << "        nv_active_error_frame = error_frame.previous;\n";
            if (function.returnType == Type::Number) out << "        return -127;\n";
            else if (function.returnType == Type::Decimal) out << "        return NAN;\n";
            else if (function.returnType == Type::Flag) out << "        return 0;\n";
            else if (function.returnType == Type::Buffer) out << "        return NULL;\n";
            else out << "        return;\n";
            out << "    }\n";
            std::ostringstream call;
            call << "fn_" << hexName(function.name) << "(";
            for (std::size_t i = 0; i < function.parameters.size(); ++i) {
                if (i) call << ", ";
                const auto type = function.parameters[i].type;
                if (type == Type::Number) call << "nv_number((long long)a" << i << ")";
                else if (type == Type::Decimal) call << "nv_decimal(a" << i << ")";
                else if (type == Type::Flag) call << "nv_flag(a" << i << ")";
                else if (type == Type::Buffer) call << "nv_buffer(a" << i << ")";
            }
            call << ")";
            if (function.returnType == Type::Empty) {
                out << "    (void)" << call.str() << ";\n";
                out << "    nv_active_error_frame = error_frame.previous;\n    return;\n";
            } else {
                out << "    NexValue result = " << call.str() << ";\n";
                out << "    nv_active_error_frame = error_frame.previous;\n";
                if (function.returnType == Type::Number) out << "    return (int64_t)nv_count(result);\n";
                else if (function.returnType == Type::Decimal) out << "    return nv_as_decimal(result);\n";
                else if (function.returnType == Type::Flag) out << "    return (int32_t)nv_truth(result);\n";
                else if (function.returnType == Type::Buffer) out << "    return result.buffer;\n";
            }
            out << "}\n";
        }
        return out.str();
    }
private:
    static std::string cAbiType(Type type) {
        switch (type) {
            case Type::Number: return "int64_t";
            case Type::Decimal: return "double";
            case Type::Flag: return "int32_t";
            case Type::Buffer: return "nexlang_buffer *";
            case Type::Empty: return "void";
            default: throw Error("exported native functions support only number, decimal, flag, bufferval and empty kinds");
        }
    }
    const IRProgram& program_;
    std::size_t loopId_ = 0;
    std::size_t errorScopeId_ = 0;
    Type currentFunctionReturnType_ = Type::Invalid;
    static std::string runtime() {
        return R"C(
#define _POSIX_C_SOURCE 200112L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <limits.h>
#include <setjmp.h>
#include <stdint.h>
#include <stdatomic.h>
#ifdef _WIN32
#define NEX_EXPORT __declspec(dllexport)
#else
#define NEX_EXPORT __attribute__((visibility("default")))
#endif
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <io.h>
#include <direct.h>
typedef SOCKET NexSocket;
#define NV_INVALID_SOCKET INVALID_SOCKET
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
#include <dirent.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>
#include <threads.h>
typedef int NexSocket;
#define NV_INVALID_SOCKET (-1)
#endif

typedef struct NexList NexList;
typedef struct NexRecord NexRecord;
typedef struct NexMemory NexMemory;
typedef struct NexTask NexTask;
typedef struct nexlang_buffer { void *data; uint64_t byte_length; } nexlang_buffer;
typedef struct NexValue { int kind; long long integer; double decimal; int flag; const char *text; NexList *list; NexRecord *record; FILE *file; NexSocket socket_handle; NexTask *task; NexMemory *memory; nexlang_buffer *buffer; } NexValue;
struct NexList { size_t length; size_t capacity; NexValue *items; };
struct NexRecord { size_t length; size_t capacity; char **keys; NexValue *values; };
struct NexMemory { size_t length; unsigned char *data; };
struct NexTask {
#ifdef _WIN32
    HANDLE thread;
#else
    thrd_t thread;
#endif
    NexValue (*body)(void);
    NexValue result;
    atomic_int cancel_requested;
    int joined;
};
static _Thread_local NexTask *nv_current_task = NULL;
enum { NV_EMPTY = 0, NV_NUMBER = 1, NV_DECIMAL = 2, NV_FLAG = 3, NV_TEXT = 4, NV_LIST = 5, NV_FILE = 6, NV_CONNECTION = 7, NV_TASK = 8, NV_RECORD = 9, NV_MEMORY = 10, NV_BUFFER = 11 };
typedef struct NexErrorFrame { jmp_buf environment; struct NexErrorFrame *previous; } NexErrorFrame;
static _Thread_local NexErrorFrame *nv_active_error_frame = NULL;
static _Thread_local char nv_last_error[1024] = "";

typedef struct NexAllocation {
    void *memory;
    struct NexAllocation *next;
} NexAllocation;
static NexAllocation *nv_allocations = NULL;
static void nv_arithmetic_error(const char *message) {
    snprintf(nv_last_error, sizeof(nv_last_error), "%s", message ? message : "unknown failure");
    if (nv_active_error_frame) longjmp(nv_active_error_frame->environment, 1);
    fprintf(stderr, "NexLang runtime: %s\n", nv_last_error);
    exit(1);
}
static void *nv_allocate(size_t size);
static void nv_release_allocation(void *memory);
static NexValue nv_flag(int x);
static NexValue nv_text(const char *x);
static double nv_as_decimal(NexValue x);
static NexValue nv_task_start(NexValue (*body)(void));
static NexValue nv_task_join(NexValue value);
static void nv_task_cancel(NexValue value);
static int nv_task_cancelled(void);
static void nv_release_allocation(void *memory) {
    NexAllocation **cursor = &nv_allocations;
    while (*cursor) {
        if ((*cursor)->memory == memory) {
            NexAllocation *entry = *cursor;
            *cursor = entry->next;
            free(entry->memory); free(entry); return;
        }
        cursor = &(*cursor)->next;
    }
}
static void nv_release_allocations(void) {
    NexAllocation *entry = nv_allocations;
    while (entry) {
        NexAllocation *next = entry->next;
        free(entry->memory);
        free(entry);
        entry = next;
    }
    nv_allocations = NULL;
}
static void *nv_allocate(size_t size) {
    void *memory = malloc(size);
    if (!memory) nv_arithmetic_error("out of memory");
    NexAllocation *entry = (NexAllocation *)malloc(sizeof(NexAllocation));
    if (!entry) {
        free(memory);
        nv_arithmetic_error("out of memory");
    }
    entry->memory = memory;
    entry->next = nv_allocations;
    nv_allocations = entry;
    return memory;
}
static long long nv_checked_add(long long a, long long b) {
    if ((b > 0 && a > LLONG_MAX - b) || (b < 0 && a < LLONG_MIN - b))
        nv_arithmetic_error("whole-number addition overflow");
    return a + b;
}
static long long nv_checked_sub(long long a, long long b) {
    if ((b < 0 && a > LLONG_MAX + b) || (b > 0 && a < LLONG_MIN + b))
        nv_arithmetic_error("whole-number subtraction overflow");
    return a - b;
}
static long long nv_checked_mul(long long a, long long b) {
    if (a == 0 || b == 0) return 0;
    if ((a == -1 && b == LLONG_MIN) || (b == -1 && a == LLONG_MIN))
        nv_arithmetic_error("whole-number multiplication overflow");
    if (a > 0) {
        if ((b > 0 && a > LLONG_MAX / b) || (b < 0 && b < LLONG_MIN / a))
            nv_arithmetic_error("whole-number multiplication overflow");
    } else {
        if ((b > 0 && a < LLONG_MIN / b) || (b < 0 && a < LLONG_MAX / b))
            nv_arithmetic_error("whole-number multiplication overflow");
    }
    return a * b;
}
static NexValue nv_empty(void) { NexValue v = {NV_EMPTY,0,0.0,0,NULL,NULL,NULL,NULL,NV_INVALID_SOCKET,NULL}; return v; }
static NexValue nv_number(long long x) { NexValue v = {NV_NUMBER,x,(double)x,0,NULL,NULL,NULL,NULL,NV_INVALID_SOCKET,NULL}; return v; }
static NexValue nv_decimal(double x) { NexValue v = {NV_DECIMAL,0,x,0,NULL,NULL,NULL,NULL,NV_INVALID_SOCKET,NULL}; return v; }
static NexValue nv_checked_decimal(double x) {
    if (!isfinite(x)) nv_arithmetic_error("decimal operation produced a non-finite value");
    return nv_decimal(x);
}
static NexValue nv_flag(int x) { NexValue v = {NV_FLAG,0,0.0,x ? 1 : 0,NULL,NULL,NULL,NULL,NV_INVALID_SOCKET,NULL}; return v; }
static NexValue nv_text(const char *x) { NexValue v = {NV_TEXT,0,0.0,0,x ? x : "",NULL,NULL,NULL,NV_INVALID_SOCKET,NULL}; return v; }
static void nv_raise_failure(NexValue message) {
    if (message.kind != NV_TEXT) nv_arithmetic_error("raisefail requires a text message");
    nv_arithmetic_error(message.text);
}
static NexValue nv_byte(NexValue value) {
    if (value.kind != NV_NUMBER && value.kind != NV_DECIMAL) nv_arithmetic_error("byteval requires a numeric value");
    const double n = nv_as_decimal(value);
    if (!isfinite(n) || n < 0 || n > 255 || floor(n) != n) nv_arithmetic_error("byteval must be a whole number from 0 to 255");
    return nv_number((long long)n);
}
static NexValue nv_letter(NexValue value) {
    if (value.kind != NV_TEXT || !value.text) nv_arithmetic_error("letterval requires a text value");
    const unsigned char *p = (const unsigned char *)value.text;
    const size_t length = strlen(value.text);
    size_t expected = 0;
    if (length == 0) nv_arithmetic_error("letterval cannot be empty");
    if (p[0] < 0x80) expected = 1;
    else if (p[0] >= 0xC2 && p[0] <= 0xDF) expected = 2;
    else if (p[0] >= 0xE0 && p[0] <= 0xEF) expected = 3;
    else if (p[0] >= 0xF0 && p[0] <= 0xF4) expected = 4;
    else nv_arithmetic_error("letterval must contain one valid UTF-8 character");
    if (length != expected) nv_arithmetic_error("letterval must contain exactly one character");
    for (size_t i = 1; i < expected; ++i) if ((p[i] & 0xC0) != 0x80) nv_arithmetic_error("letterval contains invalid UTF-8");
    if (expected >= 3 && ((p[0] == 0xE0 && p[1] < 0xA0) || (p[0] == 0xED && p[1] >= 0xA0))) nv_arithmetic_error("letterval contains invalid UTF-8");
    if (expected == 4 && ((p[0] == 0xF0 && p[1] < 0x90) || (p[0] == 0xF4 && p[1] >= 0x90))) nv_arithmetic_error("letterval contains invalid UTF-8");
    return nv_text(value.text);
}
static NexValue nv_list(void) {
    NexValue value = {NV_LIST,0,0.0,0,NULL,NULL,NULL,NULL,NV_INVALID_SOCKET,NULL};
    value.list = (NexList *)nv_allocate(sizeof(NexList));
    value.list->length = 0; value.list->capacity = 4;
    value.list->items = (NexValue *)nv_allocate(value.list->capacity * sizeof(NexValue));
    return value;
}
static NexValue nv_record(void) {
    NexValue value = {NV_RECORD,0,0.0,0,NULL,NULL,NULL,NULL,NV_INVALID_SOCKET,NULL};
    value.record = (NexRecord *)nv_allocate(sizeof(NexRecord));
    value.record->length = 0; value.record->capacity = 4;
    value.record->keys = (char **)nv_allocate(value.record->capacity * sizeof(char *));
    value.record->values = (NexValue *)nv_allocate(value.record->capacity * sizeof(NexValue));
    return value;
}
static long long nv_record_count(NexValue record) {
    if (record.kind != NV_RECORD || !record.record) nv_arithmetic_error("countfields requires record storage");
    if (record.record->length > (size_t)LLONG_MAX) nv_arithmetic_error("record is too large to count");
    return (long long)record.record->length;
}
static void nv_record_set(NexValue record, const char *key, NexValue value) {
    if (record.kind != NV_RECORD || !record.record) nv_arithmetic_error("shiftfield requires record storage");
    for (size_t i = 0; i < record.record->length; ++i) if (strcmp(record.record->keys[i], key) == 0) { record.record->values[i] = value; return; }
    if (record.record->length == record.record->capacity) {
        size_t next = record.record->capacity * 2;
        if (next < record.record->capacity || next > ((size_t)-1) / sizeof(NexValue)) nv_arithmetic_error("record capacity overflow");
        char **keys = (char **)nv_allocate(next * sizeof(char *));
        NexValue *values = (NexValue *)nv_allocate(next * sizeof(NexValue));
        memcpy(keys, record.record->keys, record.record->length * sizeof(char *));
        memcpy(values, record.record->values, record.record->length * sizeof(NexValue));
        record.record->keys = keys; record.record->values = values; record.record->capacity = next;
    }
    const size_t length = strlen(key);
    char *copy = (char *)nv_allocate(length + 1); memcpy(copy, key, length + 1);
    const size_t index = record.record->length++;
    record.record->keys[index] = copy; record.record->values[index] = value;
}
static NexValue nv_record_get(NexValue record, const char *key) {
    if (record.kind != NV_RECORD || !record.record) nv_arithmetic_error("peekfield requires record storage");
    for (size_t i = 0; i < record.record->length; ++i) if (strcmp(record.record->keys[i], key) == 0) return record.record->values[i];
    nv_arithmetic_error("peekfield requested a field that does not exist");
    return nv_empty();
}
static void nv_record_drop(NexValue record, const char *key) {
    if (record.kind != NV_RECORD || !record.record) nv_arithmetic_error("wipefield requires record storage");
    for (size_t i = 0; i < record.record->length; ++i) if (strcmp(record.record->keys[i], key) == 0) {
        memmove(&record.record->keys[i], &record.record->keys[i + 1], (record.record->length - i - 1) * sizeof(char *));
        memmove(&record.record->values[i], &record.record->values[i + 1], (record.record->length - i - 1) * sizeof(NexValue));
        --record.record->length; return;
    }
    nv_arithmetic_error("wipefield requested a field that does not exist");
}
static NexValue nv_inspectsys(NexValue key) {
    if (key.kind != NV_TEXT) nv_arithmetic_error("inspectsys requires a text key");
#ifdef _WIN32
    if (strcmp(key.text, "platform") == 0) return nv_text("Windows");
#else
    if (strcmp(key.text, "platform") == 0) return nv_text("Unix-like");
#endif
#if defined(__x86_64__) || defined(_M_X64)
    if (strcmp(key.text, "architecture") == 0) return nv_text("x86_64");
#elif defined(__aarch64__) || defined(_M_ARM64)
    if (strcmp(key.text, "architecture") == 0) return nv_text("arm64");
#elif defined(__i386__) || defined(_M_IX86)
    if (strcmp(key.text, "architecture") == 0) return nv_text("x86");
#else
    if (strcmp(key.text, "architecture") == 0) return nv_text("unknown");
#endif
    if (strcmp(key.text, "compiler") == 0) return nv_text("NexLang C backend");
    nv_arithmetic_error("inspectsys key must be platform, architecture, or compiler");
    return nv_text("");
}
static NexValue nv_askaccess(NexValue path, NexValue mode) {
    if (path.kind != NV_TEXT || mode.kind != NV_TEXT) nv_arithmetic_error("askaccess requires text path and mode");
    int requested = 0;
    if (strcmp(mode.text, "read") == 0) requested = 4;
    else if (strcmp(mode.text, "write") == 0) requested = 2;
    else if (strcmp(mode.text, "execute") == 0) requested = 1;
    else nv_arithmetic_error("askaccess mode must be read, write, or execute");
#ifdef _WIN32
    int modeFlag = requested == 4 ? 4 : requested == 2 ? 2 : 0;
    return nv_flag(_access(path.text, modeFlag) == 0);
#else
    return nv_flag(access(path.text, requested) == 0);
#endif
}
static NexValue nv_openpath(NexValue path) {
    if (path.kind != NV_TEXT) nv_arithmetic_error("openpath requires text path");
    size_t capacity = 1024, length = 0;
    char *result = (char *)nv_allocate(capacity);
    result[0] = '\0';
#ifdef _WIN32
    char pattern[4096];
    if (snprintf(pattern, sizeof(pattern), "%s\\\\*", path.text) >= (int)sizeof(pattern)) nv_arithmetic_error("openpath path is too long");
    WIN32_FIND_DATAA entry;
    HANDLE search = FindFirstFileA(pattern, &entry);
    if (search == INVALID_HANDLE_VALUE) nv_arithmetic_error("openpath could not open directory");
    do {
        const char *name = entry.cFileName;
        if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) continue;
        size_t n = strlen(name);
        while (capacity < length + n + 2) { capacity *= 2; char *larger = (char *)nv_allocate(capacity); memcpy(larger, result, length + 1); result = larger; }
        memcpy(result + length, name, n); length += n; result[length++] = '\n'; result[length] = '\0';
    } while (FindNextFileA(search, &entry));
    FindClose(search);
#else
    DIR *directory = opendir(path.text);
    if (!directory) nv_arithmetic_error("openpath could not open directory");
    struct dirent *entry;
    while ((entry = readdir(directory)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;
        size_t n = strlen(entry->d_name);
        while (capacity < length + n + 2) { if (capacity > ((size_t)-1) / 2) nv_arithmetic_error("directory listing is too large"); capacity *= 2; char *larger = (char *)nv_allocate(capacity); memcpy(larger, result, length + 1); result = larger; }
        memcpy(result + length, entry->d_name, n); length += n; result[length++] = '\n'; result[length] = '\0';
    }
    closedir(directory);
#endif
    return nv_text(result);
}
static int nv_runprocess(NexValue command) {
    if (command.kind != NV_TEXT) nv_arithmetic_error("runprocess requires a text command");
    return system(command.text);
}
static void nv_socket_startup(void) {
#ifdef _WIN32
    static int started = 0;
    if (!started) { WSADATA data; if (WSAStartup(MAKEWORD(2,2), &data) != 0) nv_arithmetic_error("network startup failed"); started = 1; }
#endif
}
static NexValue nv_linkup(NexValue host, NexValue port) {
    if (host.kind != NV_TEXT || (port.kind != NV_NUMBER && port.kind != NV_DECIMAL)) nv_arithmetic_error("linkup requires text host and numeric port");
    const double port_value = nv_as_decimal(port);
    if (!isfinite(port_value) || port_value < 1 || port_value > 65535 || floor(port_value) != port_value) nv_arithmetic_error("linkup port must be a whole number from 1 to 65535");
    nv_socket_startup();
    char service[16]; snprintf(service, sizeof(service), "%u", (unsigned int)port_value);
    struct addrinfo hints; memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC; hints.ai_socktype = SOCK_STREAM;
    struct addrinfo *addresses = NULL;
    if (getaddrinfo(host.text, service, &hints, &addresses) != 0) nv_arithmetic_error("linkup could not resolve host");
    NexSocket connected = NV_INVALID_SOCKET;
    for (struct addrinfo *entry = addresses; entry; entry = entry->ai_next) {
        NexSocket candidate = socket(entry->ai_family, entry->ai_socktype, entry->ai_protocol);
        if (candidate == NV_INVALID_SOCKET) continue;
        if (connect(candidate, entry->ai_addr, (int)entry->ai_addrlen) == 0) { connected = candidate; break; }
#ifdef _WIN32
        closesocket(candidate);
#else
        close(candidate);
#endif
    }
    freeaddrinfo(addresses);
    if (connected == NV_INVALID_SOCKET) nv_arithmetic_error("linkup could not establish connection");
    NexValue value = {NV_CONNECTION,0,0.0,0,NULL,NULL,NULL,NULL,connected,NULL};
    return value;
}
static void nv_sendpacket(NexValue connection, NexValue payload) {
    if (connection.kind != NV_CONNECTION || connection.socket_handle == NV_INVALID_SOCKET) nv_arithmetic_error("sendpacket received an invalid connection");
    if (payload.kind != NV_TEXT) nv_arithmetic_error("sendpacket requires text payload");
    const char *data = payload.text ? payload.text : "";
    size_t left = strlen(data);
    while (left) {
#ifdef _WIN32
        int sent = send(connection.socket_handle, data, (int)(left > INT_MAX ? INT_MAX : left), 0);
#else
        ssize_t sent = send(connection.socket_handle, data, left, 0);
#endif
        if (sent <= 0) nv_arithmetic_error("sendpacket failed");
        data += sent; left -= (size_t)sent;
    }
}
static NexValue nv_catchpacket(NexValue connection) {
    if (connection.kind != NV_CONNECTION || connection.socket_handle == NV_INVALID_SOCKET) nv_arithmetic_error("catchpacket received an invalid connection");
    char buffer[4096];
#ifdef _WIN32
    int received = recv(connection.socket_handle, buffer, (int)sizeof(buffer) - 1, 0);
#else
    ssize_t received = recv(connection.socket_handle, buffer, sizeof(buffer) - 1, 0);
#endif
    if (received < 0) nv_arithmetic_error("catchpacket failed");
    if (received == 0) return nv_text("");
    char *copy = (char *)nv_allocate((size_t)received + 1);
    memcpy(copy, buffer, (size_t)received); copy[received] = '\0';
    return nv_text(copy);
}
static void nv_linkdown(NexValue connection) {
    if (connection.kind != NV_CONNECTION || connection.socket_handle == NV_INVALID_SOCKET) nv_arithmetic_error("linkdown received an invalid connection");
#ifdef _WIN32
    if (closesocket(connection.socket_handle) != 0) nv_arithmetic_error("linkdown failed");
#else
    if (close(connection.socket_handle) != 0) nv_arithmetic_error("linkdown failed");
#endif
}
static NexValue nv_checklink(NexValue connection) {
    if (connection.kind != NV_CONNECTION || connection.socket_handle == NV_INVALID_SOCKET) return nv_flag(0);
    struct sockaddr_storage peer;
#ifdef _WIN32
    int length = (int)sizeof(peer);
#else
    socklen_t length = (socklen_t)sizeof(peer);
#endif
    return nv_flag(getpeername(connection.socket_handle, (struct sockaddr *)&peer, &length) == 0);
}
static NexValue nv_file_open(NexValue path, const char *mode) {
    if (path.kind != NV_TEXT) nv_arithmetic_error("file path must be text");
    FILE *stream = fopen(path.text, mode);
    if (!stream) nv_arithmetic_error("could not open requested file");
    NexValue value = {NV_FILE,0,0.0,0,NULL,NULL,NULL,stream,NV_INVALID_SOCKET,NULL};
    return value;
}
static void nv_file_write(NexValue handle, NexValue content) {
    if (handle.kind != NV_FILE || !handle.file) nv_arithmetic_error("writefile received a closed or invalid handle");
    if (content.kind != NV_TEXT) nv_arithmetic_error("writefile currently accepts text values only");
    const size_t length = strlen(content.text ? content.text : "");
    if (fwrite(content.text ? content.text : "", 1, length, handle.file) != length) nv_arithmetic_error("file write failed");
}
static NexValue nv_file_read(NexValue handle) {
    if (handle.kind != NV_FILE || !handle.file) nv_arithmetic_error("readfile received a closed or invalid handle");
    size_t capacity = 1024, length = 0;
    char *buffer = (char *)nv_allocate(capacity);
    for (;;) {
        if (capacity - length < 512) {
            if (capacity > ((size_t)-1) / 2) nv_arithmetic_error("file is too large to read");
            capacity *= 2;
            char *larger = (char *)nv_allocate(capacity);
            memcpy(larger, buffer, length); buffer = larger;
        }
        const size_t count = fread(buffer + length, 1, capacity - length - 1, handle.file);
        length += count;
        if (count == 0) {
            if (ferror(handle.file)) nv_arithmetic_error("file read failed");
            break;
        }
    }
    buffer[length] = '\0';
    return nv_text(buffer);
}
static void nv_file_close(NexValue handle) {
    if (handle.kind != NV_FILE || !handle.file) nv_arithmetic_error("closefile received a closed or invalid handle");
    if (fclose(handle.file) != 0) nv_arithmetic_error("file close failed");
}
static void nv_file_erase(NexValue path) {
    if (path.kind != NV_TEXT) nv_arithmetic_error("erasefile path must be text");
    if (remove(path.text) != 0) nv_arithmetic_error("erasefile could not remove the requested file");
}
static void nv_list_push(NexValue list, NexValue item) {
    if (list.kind != NV_LIST || !list.list) nv_arithmetic_error("addval target is not a list");
    if (list.list->length == list.list->capacity) {
        size_t next = list.list->capacity * 2;
        if (next < list.list->capacity || next > ((size_t)-1) / sizeof(NexValue)) nv_arithmetic_error("list capacity overflow");
        NexValue *items = (NexValue *)nv_allocate(next * sizeof(NexValue));
        memcpy(items, list.list->items, list.list->length * sizeof(NexValue));
        list.list->items = items; list.list->capacity = next;
    }
    list.list->items[list.list->length++] = item;
}
static NexValue nv_read_text(void) {
    char buffer[4096];
    if (!fgets(buffer, sizeof(buffer), stdin)) return nv_text("");
    size_t length = strlen(buffer);
    while (length > 0 && (buffer[length - 1] == '\n' || buffer[length - 1] == '\r')) buffer[--length] = '\0';
    char *copy = (char *)malloc(length + 1);
    if (!copy) nv_arithmetic_error("out of memory while reading text");
    memcpy(copy, buffer, length + 1);
    return nv_text(copy);
}
static double nv_as_decimal(NexValue x) { return x.kind == NV_NUMBER ? (double)x.integer : x.decimal; }
static NexValue nv_memory_allocate(NexValue requested) {
    if (requested.kind != NV_NUMBER && requested.kind != NV_DECIMAL) nv_arithmetic_error("allocmem byte count must be numeric");
    const double amount = nv_as_decimal(requested);
    if (!isfinite(amount) || amount < 1.0 || amount > (double)LLONG_MAX || floor(amount) != amount) nv_arithmetic_error("allocmem byte count must be a positive whole number in range");
    NexMemory *memory = (NexMemory *)nv_allocate(sizeof(NexMemory));
    memory->length = (size_t)amount;
    memory->data = (unsigned char *)nv_allocate(memory->length);
    memset(memory->data, 0, memory->length);
    NexValue value = {NV_MEMORY,0,0.0,0,NULL,NULL,NULL,NULL,NV_INVALID_SOCKET,NULL,memory};
    return value;
}
static size_t nv_memory_offset(NexValue handle, NexValue index) {
    if (handle.kind != NV_MEMORY || !handle.memory) nv_arithmetic_error("memory command received an invalid block");
    if (index.kind != NV_NUMBER && index.kind != NV_DECIMAL) nv_arithmetic_error("memory index must be numeric");
    const double offset = nv_as_decimal(index);
    if (!isfinite(offset) || offset < 0 || floor(offset) != offset || offset >= (double)handle.memory->length) nv_arithmetic_error("memory index is outside the block");
    return (size_t)offset;
}
static NexValue nv_memory_read(NexValue handle, NexValue index) {
    const size_t offset = nv_memory_offset(handle, index);
    return nv_number((long long)handle.memory->data[offset]);
}
static void nv_memory_write(NexValue handle, NexValue index, NexValue byte) {
    const size_t offset = nv_memory_offset(handle, index);
    if (byte.kind != NV_NUMBER && byte.kind != NV_DECIMAL) nv_arithmetic_error("writemem byte must be numeric");
    const double value = nv_as_decimal(byte);
    if (!isfinite(value) || value < 0 || value > 255 || floor(value) != value) nv_arithmetic_error("writemem value must be a whole byte from 0 to 255");
    handle.memory->data[offset] = (unsigned char)value;
}
static long long nv_memory_count(NexValue handle) {
    if (handle.kind != NV_MEMORY || !handle.memory) nv_arithmetic_error("countmem received an invalid block");
    if (handle.memory->length > (size_t)LLONG_MAX) nv_arithmetic_error("memory block is too large to count");
    return (long long)handle.memory->length;
}
static NexValue nv_buffer_count(NexValue handle) {
    if (handle.kind != NV_BUFFER || !handle.buffer) nv_arithmetic_error("countbuf received an invalid buffer");
    if (handle.buffer->byte_length > (uint64_t)LLONG_MAX) nv_arithmetic_error("buffer byte length exceeds the NexLang number range");
    return nv_number((long long)handle.buffer->byte_length);
}
static NexValue nv_buffer(nexlang_buffer *buffer) {
    if (!buffer || (buffer->byte_length > 0 && !buffer->data)) nv_arithmetic_error("bufferval requires a valid data pointer and length");
    NexValue value = nv_empty();
    value.kind = NV_BUFFER;
    value.buffer = buffer;
    return value;
}
static size_t nv_buffer_offset(NexValue handle, NexValue index, size_t width) {
    if (handle.kind != NV_BUFFER || !handle.buffer || (handle.buffer->byte_length > 0 && !handle.buffer->data))
        nv_arithmetic_error("typed buffer command received an invalid buffer");
    if (index.kind != NV_NUMBER && index.kind != NV_DECIMAL) nv_arithmetic_error("typed buffer offset must be numeric");
    const double offset_value = nv_as_decimal(index);
    if (!isfinite(offset_value) || offset_value < 0.0 || floor(offset_value) != offset_value ||
        offset_value >= 18446744073709551616.0) nv_arithmetic_error("typed buffer offset is out of range");
    const uint64_t offset = (uint64_t)offset_value;
    if (offset > handle.buffer->byte_length || width > handle.buffer->byte_length - offset || offset > (uint64_t)SIZE_MAX)
        nv_arithmetic_error("typed buffer access exceeds the borrowed buffer length");
    return (size_t)offset;
}
static NexValue nv_buffer_read_f32(NexValue handle, NexValue index) {
    float value; const size_t offset = nv_buffer_offset(handle,index,sizeof(value));
    memcpy(&value,(const unsigned char *)handle.buffer->data+offset,sizeof(value));
    if (!isfinite(value)) nv_arithmetic_error("readf32 encountered a non-finite value");
    return nv_decimal((double)value);
}
static NexValue nv_buffer_read_f64(NexValue handle, NexValue index) {
    double value; const size_t offset = nv_buffer_offset(handle,index,sizeof(value));
    memcpy(&value,(const unsigned char *)handle.buffer->data+offset,sizeof(value));
    if (!isfinite(value)) nv_arithmetic_error("readf64 encountered a non-finite value");
    return nv_decimal(value);
}
static NexValue nv_buffer_read_u32(NexValue handle, NexValue index) {
    uint32_t value; const size_t offset = nv_buffer_offset(handle,index,sizeof(value));
    memcpy(&value,(const unsigned char *)handle.buffer->data+offset,sizeof(value));
    return nv_number((long long)value);
}
static NexValue nv_buffer_read_i64(NexValue handle, NexValue index) {
    int64_t value; const size_t offset = nv_buffer_offset(handle,index,sizeof(value));
    memcpy(&value,(const unsigned char *)handle.buffer->data+offset,sizeof(value));
    return nv_number((long long)value);
}
static void nv_buffer_write_f32(NexValue handle, NexValue index, NexValue source) {
    if (source.kind != NV_NUMBER && source.kind != NV_DECIMAL) nv_arithmetic_error("writef32 requires a numeric value");
    const double number = nv_as_decimal(source);
    if (!isfinite(number) || fabs(number) > 3.402823466e38) nv_arithmetic_error("writef32 value is outside the finite f32 range");
    const float value = (float)number; const size_t offset = nv_buffer_offset(handle,index,sizeof(value));
    memcpy((unsigned char *)handle.buffer->data+offset,&value,sizeof(value));
}
static void nv_buffer_write_f64(NexValue handle, NexValue index, NexValue source) {
    if (source.kind != NV_NUMBER && source.kind != NV_DECIMAL) nv_arithmetic_error("writef64 requires a numeric value");
    const double value = nv_as_decimal(source);
    if (!isfinite(value)) nv_arithmetic_error("writef64 requires a finite value");
    const size_t offset = nv_buffer_offset(handle,index,sizeof(value));
    memcpy((unsigned char *)handle.buffer->data+offset,&value,sizeof(value));
}
static void nv_buffer_write_u32(NexValue handle, NexValue index, NexValue source) {
    if (source.kind != NV_NUMBER && source.kind != NV_DECIMAL) nv_arithmetic_error("writeu32 requires a numeric value");
    const double number = nv_as_decimal(source);
    if (!isfinite(number) || number < 0.0 || number > 4294967295.0 || floor(number) != number)
        nv_arithmetic_error("writeu32 requires a whole value from 0 to 4294967295");
    const uint32_t value = (uint32_t)number; const size_t offset = nv_buffer_offset(handle,index,sizeof(value));
    memcpy((unsigned char *)handle.buffer->data+offset,&value,sizeof(value));
}
static void nv_buffer_write_i64(NexValue handle, NexValue index, NexValue source) {
    if (source.kind != NV_NUMBER) nv_arithmetic_error("writei64 requires number storage");
    const int64_t value = (int64_t)source.integer; const size_t offset = nv_buffer_offset(handle,index,sizeof(value));
    memcpy((unsigned char *)handle.buffer->data+offset,&value,sizeof(value));
}
static void nv_memory_release(NexValue handle) {
    if (handle.kind != NV_MEMORY || !handle.memory) nv_arithmetic_error("releasemem received an invalid block");
    nv_release_allocation(handle.memory->data);
    nv_release_allocation(handle.memory);
}
static int nv_truth(NexValue x) { return x.kind == NV_FLAG && x.flag != 0; }
#ifdef _WIN32
static DWORD WINAPI nv_task_entry(LPVOID opaque) {
#else
static int nv_task_entry(void *opaque) {
#endif
    NexTask *task = (NexTask *)opaque;
    nv_current_task = task;
    task->result = task->body();
    nv_current_task = NULL;
#ifdef _WIN32
    return 0;
#else
    return 0;
#endif
}
static NexValue nv_task_start(NexValue (*body)(void)) {
    NexTask *task = (NexTask *)nv_allocate(sizeof(NexTask));
    task->body = body; task->result = nv_empty(); task->joined = 0;
    atomic_init(&task->cancel_requested, 0);
#ifdef _WIN32
    task->thread = CreateThread(NULL, 0, nv_task_entry, task, 0, NULL);
    if (!task->thread) nv_arithmetic_error("could not start task");
#else
    if (thrd_create(&task->thread, nv_task_entry, task) != thrd_success) nv_arithmetic_error("could not start task");
#endif
    NexValue value = {NV_TASK,0,0.0,0,NULL,NULL,NULL,NULL,NV_INVALID_SOCKET,task};
    return value;
}
static NexValue nv_task_join(NexValue value) {
    if (value.kind != NV_TASK || !value.task) nv_arithmetic_error("task join received an invalid handle");
    NexTask *task = value.task;
    if (!task->joined) {
#ifdef _WIN32
        if (WaitForSingleObject(task->thread, INFINITE) != WAIT_OBJECT_0) nv_arithmetic_error("task wait failed");
        CloseHandle(task->thread);
#else
        int thread_result = 0;
        if (thrd_join(task->thread, &thread_result) != thrd_success) nv_arithmetic_error("task wait failed");
#endif
        task->joined = 1;
    }
    return task->result;
}
static void nv_task_cancel(NexValue value) {
    if (value.kind != NV_TASK || !value.task) nv_arithmetic_error("canceltask received an invalid handle");
    atomic_store(&value.task->cancel_requested, 1);
}
static int nv_task_cancelled(void) {
    return nv_current_task ? atomic_load(&nv_current_task->cancel_requested) != 0 : 0;
}
static NexValue nv_neg(NexValue x) {
    if (x.kind == NV_NUMBER) {
        if (x.integer == LLONG_MIN) nv_arithmetic_error("whole-number negation overflow");
        return nv_number(-x.integer);
    }
    return nv_checked_decimal(-nv_as_decimal(x));
}
static NexValue nv_not(NexValue x) { return nv_flag(!nv_truth(x)); }
static NexValue nv_and(NexValue a, NexValue b) { return nv_flag(nv_truth(a) && nv_truth(b)); }
static NexValue nv_or(NexValue a, NexValue b) { return nv_flag(nv_truth(a) || nv_truth(b)); }
static NexValue nv_xor(NexValue a, NexValue b) { return nv_flag(nv_truth(a) != nv_truth(b)); }
static NexValue nv_implies(NexValue a, NexValue b) { return nv_flag(!nv_truth(a) || nv_truth(b)); }
static NexValue nv_because(NexValue a, NexValue b) { return nv_flag(!nv_truth(b) || nv_truth(a)); }
static NexValue nv_add(NexValue a, NexValue b) {
    if (a.kind == NV_TEXT && b.kind == NV_TEXT) {
        size_t al = strlen(a.text), bl = strlen(b.text);
        char *joined = (char *)malloc(al + bl + 1);
        if (!joined) { fputs("NexLang runtime: out of memory\n", stderr); exit(2); }
        memcpy(joined, a.text, al); memcpy(joined + al, b.text, bl + 1);
        return nv_text(joined);
    }
    if (a.kind == NV_NUMBER && b.kind == NV_NUMBER) return nv_number(nv_checked_add(a.integer,b.integer));
    return nv_checked_decimal(nv_as_decimal(a) + nv_as_decimal(b));
}
static NexValue nv_sub(NexValue a, NexValue b) {
    if (a.kind == NV_NUMBER && b.kind == NV_NUMBER) return nv_number(nv_checked_sub(a.integer,b.integer));
    return nv_checked_decimal(nv_as_decimal(a) - nv_as_decimal(b));
}
static NexValue nv_mul(NexValue a, NexValue b) {
    if (a.kind == NV_NUMBER && b.kind == NV_NUMBER) return nv_number(nv_checked_mul(a.integer,b.integer));
    return nv_checked_decimal(nv_as_decimal(a) * nv_as_decimal(b));
}
static NexValue nv_div(NexValue a, NexValue b) {
    const double divisor = nv_as_decimal(b);
    if (divisor == 0.0) nv_arithmetic_error("division by zero");
    return nv_checked_decimal(nv_as_decimal(a) / divisor);
}
static NexValue nv_partial_rate(NexValue delta_value, NexValue delta_coordinate) {
    if ((delta_value.kind != NV_NUMBER && delta_value.kind != NV_DECIMAL) ||
        (delta_coordinate.kind != NV_NUMBER && delta_coordinate.kind != NV_DECIMAL))
        nv_arithmetic_error("partial_rate_operator requires numeric values");
    const double divisor = nv_as_decimal(delta_coordinate);
    if (divisor == 0.0) nv_arithmetic_error("partial_rate_operator coordinate difference cannot be zero");
    return nv_checked_decimal(nv_as_decimal(delta_value) / divisor);
}
static NexValue nv_mod(NexValue a, NexValue b) {
    const double divisor = nv_as_decimal(b);
    if (divisor == 0.0) { fputs("NexLang runtime: remainder by zero\n", stderr); exit(1); }
    if (a.kind == NV_NUMBER && b.kind == NV_NUMBER) {
        if (a.integer == LLONG_MIN && b.integer == -1) return nv_number(0);
        return nv_number(a.integer % b.integer);
    }
    return nv_checked_decimal(fmod(nv_as_decimal(a), divisor));
}
static NexValue nv_pow(NexValue a, NexValue b) {
    return nv_checked_decimal(pow(nv_as_decimal(a), nv_as_decimal(b)));
}
static int nv_equal(NexValue a, NexValue b) {
    if (a.kind == NV_TEXT && b.kind == NV_TEXT) return strcmp(a.text,b.text) == 0;
    if (a.kind == NV_LIST && b.kind == NV_LIST) return a.list == b.list;
    if (a.kind == NV_RECORD && b.kind == NV_RECORD) return a.record == b.record;
    if ((a.kind == NV_NUMBER || a.kind == NV_DECIMAL) && (b.kind == NV_NUMBER || b.kind == NV_DECIMAL))
        return nv_as_decimal(a) == nv_as_decimal(b);
    if (a.kind == NV_FLAG && b.kind == NV_FLAG) return a.flag == b.flag;
    return a.kind == b.kind;
}
static NexValue nv_eq(NexValue a, NexValue b) { return nv_flag(nv_equal(a,b)); }
static NexValue nv_ne(NexValue a, NexValue b) { return nv_flag(!nv_equal(a,b)); }
static NexValue nv_lt(NexValue a, NexValue b) { return nv_flag(nv_as_decimal(a) < nv_as_decimal(b)); }
static NexValue nv_gt(NexValue a, NexValue b) { return nv_flag(nv_as_decimal(a) > nv_as_decimal(b)); }
static NexValue nv_le(NexValue a, NexValue b) { return nv_flag(nv_as_decimal(a) <= nv_as_decimal(b)); }
static NexValue nv_ge(NexValue a, NexValue b) { return nv_flag(nv_as_decimal(a) >= nv_as_decimal(b)); }
static long long nv_list_index(NexValue index) {
    if (index.kind != NV_NUMBER && index.kind != NV_DECIMAL) nv_arithmetic_error("list index must be numeric");
    double n = nv_as_decimal(index);
    if (!isfinite(n) || n < 0.0 || n > (double)LLONG_MAX) nv_arithmetic_error("list index is out of range");
    return (long long)n;
}
static NexValue nv_list_get(NexValue list, NexValue index) {
    long long i = nv_list_index(index);
    if (list.kind != NV_LIST || !list.list) nv_arithmetic_error("takeval target is not a list");
    if ((size_t)i >= list.list->length) nv_arithmetic_error("takeval index is outside the list");
    return list.list->items[i];
}
static void nv_list_drop(NexValue list, NexValue index) {
    long long i = nv_list_index(index);
    if (list.kind != NV_LIST || !list.list) nv_arithmetic_error("dropval target is not a list");
    if ((size_t)i >= list.list->length) nv_arithmetic_error("dropval index is outside the list");
    memmove(&list.list->items[i], &list.list->items[i + 1], (list.list->length - (size_t)i - 1) * sizeof(NexValue));
    --list.list->length;
}
static long long nv_list_count(NexValue list) {
    if (list.kind != NV_LIST || !list.list) nv_arithmetic_error("countvals target is not a list");
    if (list.list->length > (size_t)LLONG_MAX) nv_arithmetic_error("list is too large to count");
    return (long long)list.list->length;
}
static long long nv_list_find(NexValue list, NexValue sought) {
    if (list.kind != NV_LIST || !list.list) nv_arithmetic_error("findval target is not a list");
    for (size_t i = 0; i < list.list->length; ++i) if (nv_equal(list.list->items[i], sought)) return (long long)i;
    return -1;
}
static int nv_list_compare(const void *left, const void *right) {
    const NexValue a = *(const NexValue *)left, b = *(const NexValue *)right;
    if ((a.kind == NV_NUMBER || a.kind == NV_DECIMAL) && (b.kind == NV_NUMBER || b.kind == NV_DECIMAL)) {
        const double x = nv_as_decimal(a), y = nv_as_decimal(b);
        return (x > y) - (x < y);
    }
    if (a.kind == NV_TEXT && b.kind == NV_TEXT) return strcmp(a.text,b.text);
    nv_arithmetic_error("sortvals requires a list containing only numbers or only text values");
    return 0;
}
static void nv_list_sort(NexValue list) {
    if (list.kind != NV_LIST || !list.list) nv_arithmetic_error("sortvals target is not a list");
    qsort(list.list->items, list.list->length, sizeof(NexValue), nv_list_compare);
}
static NexValue nv_list_sum(NexValue list) {
    if (list.kind != NV_LIST || !list.list) nv_arithmetic_error("cumulative_aggregation_operator requires a list");
    NexValue result = nv_number(0);
    for (size_t i = 0; i < list.list->length; ++i) {
        NexValue item = list.list->items[i];
        if (item.kind != NV_NUMBER && item.kind != NV_DECIMAL) nv_arithmetic_error("list sum requires only numeric values");
        result = nv_add(result, item);
    }
    return result;
}
static NexValue nv_list_product(NexValue list) {
    if (list.kind != NV_LIST || !list.list) nv_arithmetic_error("multiplicative_aggregation_operator requires a list");
    NexValue result = nv_number(1);
    for (size_t i = 0; i < list.list->length; ++i) {
        NexValue item = list.list->items[i];
        if (item.kind != NV_NUMBER && item.kind != NV_DECIMAL) nv_arithmetic_error("list product requires only numeric values");
        result = nv_mul(result, item);
    }
    return result;
}
static NexValue nv_list_integral(NexValue list) {
    if (list.kind != NV_LIST || !list.list) nv_arithmetic_error("continuous_accumulation_operator requires a list");
    if (list.list->length < 2) return nv_number(0);
    NexValue total = nv_number(0);
    for (size_t i = 1; i < list.list->length; ++i) {
        NexValue left = list.list->items[i - 1], right = list.list->items[i];
        if ((left.kind != NV_NUMBER && left.kind != NV_DECIMAL) || (right.kind != NV_NUMBER && right.kind != NV_DECIMAL))
            nv_arithmetic_error("continuous_accumulation_operator requires numeric samples");
        total = nv_add(total, nv_div(nv_add(left, right), nv_number(2)));
    }
    return total;
}
static NexValue nv_list_gradient(NexValue list) {
    if (list.kind != NV_LIST || !list.list) nv_arithmetic_error("gradient_field_operator requires a list");
    NexValue result = nv_list();
    const size_t count = list.list->length;
    for (size_t i = 0; i < count; ++i) {
        NexValue derivative = nv_number(0);
        if (count > 1) {
            NexValue left, right;
            double divisor;
            if (i == 0) { left = list.list->items[0]; right = list.list->items[1]; divisor = 1.0; }
            else if (i + 1 == count) { left = list.list->items[i - 1]; right = list.list->items[i]; divisor = 1.0; }
            else { left = list.list->items[i - 1]; right = list.list->items[i + 1]; divisor = 2.0; }
            if ((left.kind != NV_NUMBER && left.kind != NV_DECIMAL) || (right.kind != NV_NUMBER && right.kind != NV_DECIMAL))
                nv_arithmetic_error("gradient_field_operator requires numeric samples");
            derivative = nv_checked_decimal((nv_as_decimal(right) - nv_as_decimal(left)) / divisor);
        }
        nv_list_push(result, derivative);
    }
    return result;
}
static long long nv_count(NexValue x) { return x.kind == NV_NUMBER ? x.integer : (long long)nv_as_decimal(x); }
static void nv_print_value(NexValue x) {
    switch (x.kind) {
        case NV_NUMBER: printf("%lld", x.integer); break;
        case NV_DECIMAL: printf("%.15g", x.decimal); break;
        case NV_FLAG: fputs(x.flag ? "enabled" : "disabled", stdout); break;
        case NV_TEXT: fputs(x.text ? x.text : "", stdout); break;
        case NV_RECORD:
            fputc('{', stdout);
            if (x.record) for (size_t i = 0; i < x.record->length; ++i) {
                if (i) fputs(", ", stdout);
                printf("%s: ", x.record->keys[i]);
                nv_print_value(x.record->values[i]);
            }
            fputc('}', stdout); break;
        case NV_LIST:
            fputc('[', stdout);
            if (x.list) for (size_t i = 0; i < x.list->length; ++i) {
                if (i) fputs(", ", stdout);
                nv_print_value(x.list->items[i]);
            }
            fputc(']', stdout); break;
        default: fputs("empty", stdout); break;
    }
}
static void nv_print(NexValue x) { nv_print_value(x); putchar('\n'); }
)C";
    }
    static std::string parameterList(const IRFunction& function) {
        if (function.parameters.empty()) return "void";
        std::ostringstream out;
        for (std::size_t i = 0; i < function.parameters.size(); ++i) {
            if (i) out << ", ";
            out << "NexValue p_" << hexName(function.parameters[i].name);
        }
        return out.str();
    }
    std::string emitExpression(const IRExpressionPtr& expr, const std::set<std::string>& parameters) const {
        switch (expr->kind) {
            case ExprKind::Number: return "nv_number(" + expr->value + "LL)";
            case ExprKind::Decimal: return "nv_decimal(" + expr->value + ")";
            case ExprKind::Infinity: return "nv_decimal(INFINITY)";
            case ExprKind::Text: return "nv_text(\"" + cString(expr->value) + "\")";
            case ExprKind::Flag: return "nv_flag(" + expr->value + ")";
            case ExprKind::Empty: return "nv_empty()";
            case ExprKind::FailureMessage: return "nv_text(nv_last_error)";
            case ExprKind::TaskCancelled: return "nv_task_cancelled()";
            case ExprKind::Variable: return variableName(expr->value, parameters);
            case ExprKind::Unary: {
                std::string helper = "nv_neg";
                if (expr->value == "not") helper = "nv_not";
                else if (expr->value == "sum") helper = "nv_list_sum";
                else if (expr->value == "product") helper = "nv_list_product";
                else if (expr->value == "gradient") helper = "nv_list_gradient";
                else if (expr->value == "integral") helper = "nv_list_integral";
                return helper + "(" + emitExpression(expr->left, parameters) + ")";
            }
            case ExprKind::Binary: {
                static const std::map<std::string,std::string> helpers = {
                    {"+","nv_add" }, {"-","nv_sub"}, {"*","nv_mul"}, {"/","nv_div"}, {"%","nv_mod"}, {"^","nv_pow"},
                    {"==","nv_eq"}, {"!=","nv_ne"}, {"<","nv_lt"}, {">","nv_gt"}, {"<=","nv_le"}, {">=","nv_ge"},
                    {"and","nv_and"}, {"or","nv_or"}, {"xor","nv_xor"}, {"implies","nv_implies"}, {"because","nv_because"}, {"partial_rate","nv_partial_rate"}
                };
                auto it = helpers.find(expr->value);
                if (it == helpers.end()) throw Error("internal code generator: unknown operator " + expr->value);
                return it->second + "(" + emitExpression(expr->left, parameters) + ", " + emitExpression(expr->right, parameters) + ")";
            }
        }
        throw Error("internal code generator: invalid expression");
    }
    void emitBlock(std::ostringstream& out, const std::vector<IRStatement>& statements, int depth,
                   const std::set<std::string>& parameters) {
        for (const auto& statement : statements) emitStatement(out, statement, depth, parameters);
    }
    void indent(std::ostringstream& out, int depth) const { for (int i = 0; i < depth; ++i) out << "    "; }
    void emitStatement(std::ostringstream& out, const IRStatement& s, int depth,
                       const std::set<std::string>& parameters) {
        const auto var = [&](const std::string& name) { return variableName(name, parameters); };
        switch (s.kind) {
            case StmtKind::Print:
                indent(out,depth); out << "nv_print(" << emitExpression(s.expression,parameters) << ");\n"; break;
            case StmtKind::Input:
                indent(out,depth); out << var(s.name) << " = nv_read_text();\n"; break;
            case StmtKind::ListCreate:
                indent(out,depth); out << var(s.name) << " = nv_list();\n";
                for (const auto& item : s.arguments) {
                    indent(out,depth); out << "nv_list_push(" << var(s.name) << ", " << emitExpression(item,parameters) << ");\n";
                }
                break;
            case StmtKind::ListAdd:
                indent(out,depth); out << "nv_list_push(" << var(s.name) << ", " << emitExpression(s.expression,parameters) << ");\n"; break;
            case StmtKind::ListGet:
                indent(out,depth); out << var(s.action) << " = nv_list_get(" << var(s.name) << ", " << emitExpression(s.expression,parameters) << ");\n"; break;
            case StmtKind::ListDrop:
                indent(out,depth); out << "nv_list_drop(" << var(s.name) << ", " << emitExpression(s.expression,parameters) << ");\n"; break;
            case StmtKind::ListSort:
                indent(out,depth); out << "nv_list_sort(" << var(s.name) << ");\n"; break;
            case StmtKind::ListFind:
                indent(out,depth); out << var(s.action) << " = nv_number(nv_list_find(" << var(s.name) << ", " << emitExpression(s.expression,parameters) << "));\n"; break;
            case StmtKind::ListCount:
                indent(out,depth); out << var(s.action) << " = nv_number(nv_list_count(" << var(s.name) << "));\n"; break;
            case StmtKind::FieldSet:
                indent(out,depth); out << "nv_record_set(" << var(s.name) << ", \"" << cString(s.action) << "\", " << emitExpression(s.expression,parameters) << ");\n"; break;
            case StmtKind::FieldGet:
                indent(out,depth); out << variableName(s.module,parameters) << " = nv_record_get(" << var(s.name) << ", \"" << cString(s.action) << "\");\n"; break;
            case StmtKind::FieldDrop:
                indent(out,depth); out << "nv_record_drop(" << var(s.name) << ", \"" << cString(s.action) << "\");\n"; break;
            case StmtKind::FieldCount:
                indent(out,depth); out << var(s.action) << " = nv_number(nv_record_count(" << var(s.name) << "));\n"; break;
            case StmtKind::MemoryAllocate:
                indent(out,depth); out << var(s.action) << " = nv_memory_allocate(" << emitExpression(s.expression,parameters) << ");\n"; break;
            case StmtKind::MemoryRead:
                indent(out,depth); out << var(s.action) << " = nv_memory_read(" << var(s.name) << ", " << emitExpression(s.expression,parameters) << ");\n"; break;
            case StmtKind::MemoryWrite:
                indent(out,depth); out << "nv_memory_write(" << var(s.name) << ", " << emitExpression(s.expression,parameters) << ", " << emitExpression(s.arguments[0],parameters) << ");\n"; break;
            case StmtKind::MemoryRelease:
                indent(out,depth); out << "nv_memory_release(" << var(s.name) << "); " << var(s.name) << " = nv_empty();\n"; break;
            case StmtKind::MemoryCount:
                indent(out,depth); out << var(s.action) << " = nv_number(nv_memory_count(" << var(s.name) << "));\n"; break;
                        case StmtKind::BufferCount:
                indent(out,depth); out << var(s.action) << " = nv_buffer_count(" << var(s.name) << ");\n"; break;
case StmtKind::BufferRead: {
                static const std::map<std::string,std::string> readers = {
                    {"f32","nv_buffer_read_f32"},{"f64","nv_buffer_read_f64"},
                    {"u32","nv_buffer_read_u32"},{"i64","nv_buffer_read_i64"}
                };
                indent(out,depth); out << var(s.action) << " = " << readers.at(s.module) << "("
                    << var(s.name) << ", " << emitExpression(s.expression,parameters) << ");\n"; break;
            }
            case StmtKind::BufferWrite: {
                static const std::map<std::string,std::string> writers = {
                    {"f32","nv_buffer_write_f32"},{"f64","nv_buffer_write_f64"},
                    {"u32","nv_buffer_write_u32"},{"i64","nv_buffer_write_i64"}
                };
                indent(out,depth); out << writers.at(s.module) << "(" << var(s.name) << ", "
                    << emitExpression(s.expression,parameters) << ", " << emitExpression(s.arguments.at(0),parameters) << ");\n"; break;
            }
            case StmtKind::FileOpen:
                indent(out,depth); out << var(s.action) << " = nv_file_open(" << emitExpression(s.expression,parameters) << ", \"r\");\n"; break;
            case StmtKind::FileCreate:
                indent(out,depth); out << var(s.action) << " = nv_file_open(" << emitExpression(s.expression,parameters) << ", \"w+\");\n"; break;
            case StmtKind::FileRead:
                indent(out,depth); out << var(s.action) << " = nv_file_read(" << var(s.name) << ");\n"; break;
            case StmtKind::FileWrite:
                indent(out,depth); out << "nv_file_write(" << var(s.name) << ", " << emitExpression(s.expression,parameters) << ");\n"; break;
            case StmtKind::FileClose:
                indent(out,depth); out << "nv_file_close(" << var(s.name) << "); " << var(s.name) << " = nv_empty();\n"; break;
            case StmtKind::FileErase:
                indent(out,depth); out << "nv_file_erase(" << emitExpression(s.expression,parameters) << ");\n"; break;
            case StmtKind::OpenPath:
                indent(out,depth); out << var(s.action) << " = nv_openpath(" << emitExpression(s.expression,parameters) << ");\n"; break;
            case StmtKind::RunProcess:
                indent(out,depth); out << var(s.action) << " = nv_number(nv_runprocess(" << emitExpression(s.expression,parameters) << "));\n"; break;
            case StmtKind::EndProcess:
                indent(out,depth); out << "exit((int)nv_count(" << emitExpression(s.expression,parameters) << "));\n"; break;
            case StmtKind::AskAccess:
                indent(out,depth); out << var(s.action) << " = nv_askaccess(" << emitExpression(s.arguments[0],parameters) << ", " << emitExpression(s.arguments[1],parameters) << ");\n"; break;
            case StmtKind::InspectSystem:
                indent(out,depth); out << var(s.action) << " = nv_inspectsys(" << emitExpression(s.expression,parameters) << ");\n"; break;
            case StmtKind::LinkUp:
                indent(out,depth); out << var(s.action) << " = nv_linkup(" << emitExpression(s.arguments[0],parameters) << ", " << emitExpression(s.arguments[1],parameters) << ");\n"; break;
            case StmtKind::SendPacket:
                indent(out,depth); out << "nv_sendpacket(" << var(s.name) << ", " << emitExpression(s.expression,parameters) << ");\n"; break;
            case StmtKind::CatchPacket:
                indent(out,depth); out << var(s.action) << " = nv_catchpacket(" << var(s.name) << ");\n"; break;
            case StmtKind::LinkDown:
                indent(out,depth); out << "nv_linkdown(" << var(s.name) << "); " << var(s.name) << " = nv_empty();\n"; break;
            case StmtKind::CheckLink:
                indent(out,depth); out << var(s.action) << " = nv_checklink(" << var(s.name) << ");\n"; break;
            case StmtKind::StartTask:
                indent(out,depth); out << var(s.action) << " = nv_task_start(&_nex_task_body_" << hexName(s.name) << ");\n"; break;
            case StmtKind::WaitTask:
                indent(out,depth); out << "(void)nv_task_join(" << var(s.name) << ");\n"; break;
            case StmtKind::JoinTask:
                indent(out,depth); out << var(s.action) << " = nv_task_join(" << var(s.name) << ");\n"; break;
            case StmtKind::CancelTask:
                indent(out,depth); out << "nv_task_cancel(" << var(s.name) << ");\n"; break;
            case StmtKind::Attempt: {
                const auto id = errorScopeId_++;
                const auto frame = "_nex_error_frame_" + std::to_string(id);
                indent(out,depth); out << "{\n";
                indent(out,depth+1); out << "NexErrorFrame " << frame << ";\n";
                indent(out,depth+1); out << frame << ".previous = nv_active_error_frame;\n";
                indent(out,depth+1); out << "nv_active_error_frame = &" << frame << ";\n";
                indent(out,depth+1); out << "if (setjmp(" << frame << ".environment) == 0) {\n";
                emitBlock(out,s.body,depth+2,parameters);
                indent(out,depth+1); out << "} else {\n";
                indent(out,depth+2); out << "nv_active_error_frame = " << frame << ".previous;\n";
                emitBlock(out,s.otherwiseBody,depth+2,parameters);
                indent(out,depth+1); out << "}\n";
                indent(out,depth+1); out << "nv_active_error_frame = " << frame << ".previous;\n";
                indent(out,depth); out << "}\n";
                break;
            }
            case StmtKind::RaiseFailure:
                indent(out,depth); out << "nv_raise_failure(" << emitExpression(s.expression,parameters) << ");\n"; break;
            case StmtKind::ClearFailure:
                indent(out,depth); out << "nv_last_error[0] = '\\0';\n"; break;
            case StmtKind::StopCycle:
                indent(out,depth); out << "break;\n"; break;
            case StmtKind::SkipCycle:
                indent(out,depth); out << "continue;\n"; break;
            case StmtKind::StorageCreate:
                indent(out,depth);
                if (s.declaredType == Type::Record) out << var(s.name) << " = nv_record();\n";
                else if (s.expression->type == Type::Byte) out << var(s.name) << " = nv_byte(" << emitExpression(s.expression,parameters) << ");\n";
                else if (s.expression->type == Type::Letter) out << var(s.name) << " = nv_letter(" << emitExpression(s.expression,parameters) << ");\n";
                else out << var(s.name) << " = " << emitExpression(s.expression,parameters) << ";\n";
                break;
            case StmtKind::StorageSet:
                indent(out,depth);
                if (s.declaredType == Type::Byte) out << var(s.name) << " = nv_byte(" << emitExpression(s.expression,parameters) << ");\n";
                else if (s.declaredType == Type::Letter) out << var(s.name) << " = nv_letter(" << emitExpression(s.expression,parameters) << ");\n";
                else out << var(s.name) << " = " << emitExpression(s.expression,parameters) << ";\n";
                break;
            case StmtKind::Calculate:
                indent(out,depth); out << var(s.name) << " = " << emitExpression(s.expression,parameters) << ";\n"; break;
            case StmtKind::StorageRead:
                indent(out,depth); out << var(s.action) << " = " << var(s.name) << ";\n"; break;
            case StmtKind::StorageDelete:
                indent(out,depth); out << var(s.name) << " = nv_empty();\n"; break;
            case StmtKind::Condition:
                indent(out,depth); out << "if (nv_truth(" << emitExpression(s.expression,parameters) << ")) {\n";
                emitBlock(out,s.body,depth+1,parameters);
                indent(out,depth); out << "}";
                if (!s.otherwiseBody.empty()) {
                    out << " else {\n"; emitBlock(out,s.otherwiseBody,depth+1,parameters); indent(out,depth); out << "}";
                }
                out << "\n"; break;
            case StmtKind::RepeatCount: {
                const auto id = loopId_++;
                indent(out,depth); out << "{ long long _nex_limit_" << id << " = nv_count(" << emitExpression(s.expression,parameters) << ");\n";
                indent(out,depth); out << "for (long long _nex_loop_" << id << " = 0; _nex_loop_" << id
                    << " < _nex_limit_" << id << "; ++_nex_loop_" << id << ") {\n";
                emitBlock(out,s.body,depth+1,parameters); indent(out,depth); out << "}\n";
                indent(out,depth); out << "}\n"; break;
            }
            case StmtKind::RepeatDuring:
                indent(out,depth); out << "while (nv_truth(" << emitExpression(s.expression,parameters) << ")) {\n";
                emitBlock(out,s.body,depth+1,parameters); indent(out,depth); out << "}\n"; break;
            case StmtKind::Function:
                break;
            case StmtKind::Return:
                indent(out,depth);
                if (s.expression->type == Type::Byte) out << "return nv_byte(" << emitExpression(s.expression,parameters) << ");\n";
                else if (s.expression->type == Type::Letter) out << "return nv_letter(" << emitExpression(s.expression,parameters) << ");\n";
                else out << "return " << emitExpression(s.expression,parameters) << ";\n";
                break;
            case StmtKind::FunctionCall: {
                indent(out,depth);
                if (!s.action.empty()) out << var(s.action) << " = ";
                out << "fn_" << hexName(s.name) << "(";
                for (std::size_t i = 0; i < s.arguments.size(); ++i) {
                    if (i) out << ", ";
                    out << emitExpression(s.arguments[i],parameters);
                }
                out << ");\n"; break;
            }
            case StmtKind::Import:
                break;
        }
    }
};

std::string shellQuote(const std::string& value) {
#ifdef _WIN32
    std::string out = "\"";
    for (char ch : value) { if (ch == '"') out += '\\'; out += ch; }
    return out + "\"";
#else
    std::string out = "'";
    for (char ch : value) { if (ch == '\'') out += "'\\''"; else out += ch; }
    return out + "'";
#endif
}
bool writeFile(const std::string& path, const std::string& data) {
    std::ofstream out(path, std::ios::binary);
    if (!out) return false;
    out << data;
    return static_cast<bool>(out);
}
std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw Error("cannot open source file '" + path + "'");
    std::ostringstream data; data << in.rdbuf(); return data.str();
}

Program readSourceProgram(const std::string& path) {
    const std::string source = readFile(path);
    Lexer lexer(source);
    Parser parser(lexer.run());
    return parser.parse();
}

Program loadProgramModules(const std::filesystem::path& sourcePath,
                           std::set<std::string>& active,
                           std::set<std::string>& loaded) {
    std::error_code error;
    const auto canonicalPath = std::filesystem::weakly_canonical(sourcePath, error);
    const auto resolvedPath = error ? std::filesystem::absolute(sourcePath) : canonicalPath;
    const std::string key = resolvedPath.string();
    if (active.count(key)) throw Error("module import cycle detected at '" + key + "'");
    if (loaded.count(key)) return {};
    active.insert(key);

    Program parsed = readSourceProgram(key);
    Program expanded;
    for (const auto& statement : parsed.statements) {
        if (statement.kind != StmtKind::Import) {
            expanded.statements.push_back(statement);
            continue;
        }
        if (statement.module == "math") continue;
        if (statement.module.empty() ||
            !std::all_of(statement.module.begin(), statement.module.end(), [](unsigned char ch) {
                return std::isalnum(ch) || ch == '_' || ch == '-';
            })) {
            throw Error("module names may contain only letters, numbers, '_' or '-'", statement.line, statement.column);
        }
        const auto modulePath = resolvedPath.parent_path() / "modules" / (statement.module + ".nexl");
        if (!std::filesystem::exists(modulePath)) {
            throw Error("cannot find module '" + statement.module + "' at '" + modulePath.string() + "'", statement.line, statement.column);
        }
        Program imported = loadProgramModules(modulePath, active, loaded);
        for (const auto& importedStatement : imported.statements) {
            if (importedStatement.kind != StmtKind::Function) {
                throw Error("imported modules may contain function declarations only", importedStatement.line, importedStatement.column);
            }
            expanded.statements.push_back(importedStatement);
        }
    }

    active.erase(key);
    loaded.insert(key);
    return expanded;
}

} // namespace nex

int main(int argc, char** argv) {
    using namespace nex;
    if (argc == 2 && std::string(argv[1]) == "--version") {
        std::cout << "NexLang compiler 0.2 (C++ frontend, C native backend)\n"; return 0;
    }
    if (argc == 2 && (std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h")) {
        std::cout << "NexLang compiler 0.2\n"
                  << "Usage: nexlangc [--check | --emit-c] source.nexl [-o output] [--cc compiler]\n"
                  << "  --check     Parse and type-check the source file\n"
                  << "  --emit-c    Write generated C backend source to -o\n"
                  << "  --shared    Build a native shared library with exported NexLang functions\n"
                  << "  -o PATH     Output executable or generated C file\n"
                  << "  --cc PATH   Select the C compiler (default: CC environment variable or cc)\n"
                  << "  --version   Show compiler version\n";
        return 0;
    }
    bool checkOnly = false, emitC = false, sharedLibrary = false;
    std::string sourcePath, outputPath, cCompiler = "cc";
    if (const char* configuredCompiler = std::getenv("CC")) {
        if (*configuredCompiler != '\0') cCompiler = configuredCompiler;
    }
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--check") { checkOnly = true; continue; }
        if (arg == "--emit-c") { emitC = true; continue; }
        if (arg == "--shared") { sharedLibrary = true; continue; }
        if (arg == "--cc" && i + 1 < argc) { cCompiler = argv[++i]; continue; }
        if (arg == "-o" && i + 1 < argc) { outputPath = argv[++i]; continue; }
        if (!arg.empty() && arg[0] == '-') {
            std::cerr << "nexlangc: unknown option '" << arg << "'\n"; return 2;
        }
        if (!sourcePath.empty()) { std::cerr << "nexlangc: only one source file is accepted\n"; return 2; }
        sourcePath = arg;
    }
    if (sourcePath.empty()) {
        std::cerr << "Usage: nexlangc [--check | --emit-c] source.nexl [-o output] [--cc compiler]\n"; return 2;
    }
    if (!checkOnly && !emitC && outputPath.empty()) {
        std::cerr << "nexlangc: native compilation requires -o output\n"; return 2;
    }
    if (emitC && outputPath.empty()) {
        std::cerr << "nexlangc: --emit-c requires -o output.c\n"; return 2;
    }
    try {
        std::set<std::string> activeModules, loadedModules;
        const Program program = loadProgramModules(std::filesystem::path(sourcePath), activeModules, loadedModules);
        TypeChecker checker;
        const SemanticResult semantic = checker.check(program);
        IRLowerer lowerer;
        const IRProgram ir = lowerer.lower(program, semantic);
        if (sharedLibrary && (checkOnly || emitC)) throw Error("--shared cannot be combined with --check or --emit-c");
        if (checkOnly) {
            std::cout << "NexLang check passed: " << sourcePath << "\n";
            return 0;
        }
        CBackend backend(ir);
        const std::string generatedC = backend.generate();
        if (emitC) {
            if (!writeFile(outputPath,generatedC)) throw Error("cannot write generated C file '" + outputPath + "'");
            std::cout << "Generated C backend source: " << outputPath << "\n";
            return 0;
        }
        const std::string temporaryC = outputPath + ".nexlang-tmp.c";
        if (!writeFile(temporaryC,generatedC)) throw Error("cannot write temporary C file '" + temporaryC + "'");
        const std::string compileFlags = sharedLibrary ? " -fPIC -shared " : " ";
        const std::string command = shellQuote(cCompiler) + " -std=c11 -O2" + compileFlags + shellQuote(temporaryC) +
                                    " -lm -pthread -o " + shellQuote(outputPath);
        #ifdef _WIN32
        const std::string fullCommand = command + " -lws2_32";
        #else
        const std::string fullCommand = command;
        #endif
        const int status = std::system(fullCommand.c_str());
        if (status != 0) {
            std::cerr << "nexlangc: native backend failed; generated C was kept at " << temporaryC << "\n";
            return status == -1 ? 2 : 1;
        }
        std::remove(temporaryC.c_str());
        std::cout << (sharedLibrary ? "Native shared library created: " : "Native executable created: ") << outputPath << "\n";
        return 0;
    } catch (const Error& error) {
        std::cerr << sourcePath << ":" << error.line << ":" << error.column << ": NexLang error: " << error.what() << "\n";
        return 1;
    } catch (const std::exception& error) {
        std::cerr << "nexlangc: internal error: " << error.what() << "\n";
        return 2;
    }
}
