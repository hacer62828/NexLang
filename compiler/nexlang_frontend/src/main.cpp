#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace nex {
enum class Kind { Word, Name, Text, Number, Symbol, Newline, End };
struct Token { Kind kind; std::string value; std::size_t line, column; };
struct Error : std::runtime_error {
    std::size_t line, column;
    Error(const std::string& message, std::size_t l, std::size_t c)
        : std::runtime_error(message), line(l), column(c) {}
};

class Lexer {
public:
    explicit Lexer(const std::string& source) : source_(source) {}
    std::vector<Token> run() {
        std::vector<Token> out;
        while (pos_ < source_.size()) {
            char ch = peek();
            if (ch == ' ' || ch == '\t' || ch == '\r') { step(); continue; }
            if (ch == '\n') { out.push_back({Kind::Newline, "\\n", line_, col_}); step(); continue; }
            if (ch == '!' && next() == '!') { while (pos_ < source_.size() && peek() != '\n') step(); continue; }
            if (ch == '#' && next() == '#') { out.push_back(read_text()); continue; }
            if (ch == '"') { out.push_back(read_name()); continue; }
            if (std::isdigit(static_cast<unsigned char>(ch))) { out.push_back(read_number()); continue; }
            if (word_start(ch)) { out.push_back(read_word()); continue; }
            if (symbol(ch)) { out.push_back(read_symbol()); continue; }
            throw Error(std::string("unexpected character '") + ch + "'", line_, col_);
        }
        out.push_back({Kind::End, "<end>", line_, col_});
        return out;
    }
private:
    const std::string& source_; std::size_t pos_ = 0, line_ = 1, col_ = 1;
    char peek() const { return source_[pos_]; }
    char next() const { return pos_ + 1 < source_.size() ? source_[pos_ + 1] : '\0'; }
    char step() { char c = source_[pos_++]; if (c == '\n') { ++line_; col_ = 1; } else ++col_; return c; }
    static bool word_start(char c) { auto u = static_cast<unsigned char>(c); return std::isalpha(u) || c == '_' || u >= 0x80; }
    static bool word_char(char c) { auto u = static_cast<unsigned char>(c); return std::isalnum(u) || c == '_' || u >= 0x80; }
    static bool symbol(char c) { return std::string("()[]{},:+-*/%^=!<>").find(c) != std::string::npos; }
    Token read_text() {
        auto l = line_, c = col_; step(); step(); std::string value;
        while (pos_ < source_.size() && !(peek() == '#' && next() == '#')) {
            if (peek() == '\n') throw Error("text literal cannot cross a line", line_, col_);
            value += step();
        }
        if (pos_ >= source_.size()) throw Error("unterminated ## text literal", l, c);
        step(); step(); return {Kind::Text, value, l, c};
    }
    Token read_name() {
        auto l = line_, c = col_; step(); std::string value;
        while (pos_ < source_.size() && peek() != '"') {
            if (peek() == '\n') throw Error("quoted name cannot cross a line", line_, col_);
            if (peek() == '\\') {
                step(); if (pos_ >= source_.size()) throw Error("unfinished escape in quoted name", line_, col_);
                char escaped = step(); if (escaped != '"' && escaped != '\\') throw Error("only quote and backslash escapes are supported", line_, col_ - 1);
                value += escaped;
            } else value += step();
        }
        if (pos_ >= source_.size()) throw Error("unterminated quoted name", l, c);
        step(); if (value.empty()) throw Error("quoted name cannot be empty", l, c);
        return {Kind::Name, value, l, c};
    }
    Token read_number() {
        auto l = line_, c = col_; std::string value;
        while (pos_ < source_.size() && std::isdigit(static_cast<unsigned char>(peek()))) value += step();
        if (pos_ + 1 < source_.size() && peek() == '.' && std::isdigit(static_cast<unsigned char>(next()))) {
            value += step(); while (pos_ < source_.size() && std::isdigit(static_cast<unsigned char>(peek()))) value += step();
        }
        return {Kind::Number, value, l, c};
    }
    Token read_word() {
        auto l = line_, c = col_; std::string value;
        while (pos_ < source_.size() && word_char(peek())) value += step();
        static const std::unordered_set<std::string> rust = {
            "_","as","async","await","break","const","continue","crate","dyn","else","enum","extern","false","fn","for","if","impl","in","let","loop","match","mod","move","mut","pub","ref","return","self","Self","static","struct","super","trait","true","type","unsafe","use","where","while",
            "abstract","become","box","do","final","gen","macro","override","priv","try","typeof","unsized","virtual","yield","union","macro_rules","raw","safe"
        };
        if (rust.count(value)) throw Error("Rust keyword spelling '" + value + "' is not part of NexLang", l, c);
        return {Kind::Word, value, l, c};
    }
    Token read_symbol() {
        auto l = line_, c = col_; std::string v(1, step());
        if ((v == "=" || v == "!" || v == "<" || v == ">") && pos_ < source_.size() && peek() == '=') v += step();
        return {Kind::Symbol, v, l, c};
    }
};

struct Node { std::string kind; std::vector<Node> children; };
class LineParser {
public:
    explicit LineParser(const std::vector<Token>& t) : t_(t) {}
    Node statement() {
        word("when"); word("local"); word("entity");
        if (phrase({"start","action"})) return action();
        if (phrase({"create","storage"})) { name(); word("kind"); type(); word("value"); group(); end(); return {"simple",{}}; }
        if (phrase({"change","storage"})) { name(); word("value"); group(); end(); return {"simple",{}}; }
        if (phrase({"read","storage"})) { name(); word("result"); word("stores"); word("into"); name(); end(); return {"simple",{}}; }
        if (phrase({"delete","storage"})) { name(); end(); return {"simple",{}}; }
        if (phrase({"check","value"})) { name(); comparison(); expr(); word("then"); end(); return {"condition",{}}; }
        if (phrase({"repeat","action"})) {
            name();
            if (take("count")) { kind(Kind::Number,"a repetition count"); word("times"); end(); return {"repetition",{}}; }
            if (take("during")) { word("value"); name(); if (!phrase({"equal","to"}) && !take("equals")) fail("expected equals or equal to"); expr(); end(); return {"repetition",{}}; }
            fail("expected count ... times or during value ...");
        }
        if (phrase({"create","function"})) { name(); word("inputs"); parameters(); word("returns"); type(); end(); return {"function",{}}; }
        if (phrase({"result","returns"})) { group(); end(); return {"simple",{}}; }
        if (phrase({"start","function"})) { name(); word("with"); word("values"); list(); word("result"); word("stores"); word("into"); name(); end(); return {"simple",{}}; }
        if (phrase({"import","module"})) { name(); end(); return {"simple",{}}; }
        fail("unsupported NexLang statement; expected a defined when local entity command");
    }
    bool done() const { return i_ == t_.size(); }
private:
    const std::vector<Token>& t_; std::size_t i_ = 0;
    const Token& cur() const { return t_[i_ < t_.size() ? i_ : t_.size()-1]; }
    [[noreturn]] void fail(const std::string& s) const { throw Error(s + " (found '" + cur().value + "')", cur().line, cur().column); }
    bool is(Kind k, const std::string& v = "") const { return i_ < t_.size() && cur().kind == k && (v.empty() || cur().value == v); }
    bool take(const std::string& v) { if (is(Kind::Word,v)) { ++i_; return true; } return false; }
    void word(const std::string& v) { if (!take(v)) fail("expected '"+v+"'"); }
    bool phrase(std::initializer_list<const char*> words) { auto p=i_; for (auto w:words) { if (p>=t_.size() || t_[p].kind!=Kind::Word || t_[p].value!=w) return false; ++p; } i_=p; return true; }
    void kind(Kind k,const std::string& d) { if (!is(k)) fail("expected "+d); ++i_; }
    std::string name() { if (!is(Kind::Name)) fail("expected a quoted name"); auto v=cur().value; ++i_; return v; }
    void end() { if (i_ != t_.size()) fail("unexpected tokens at end of statement"); }
    void type() { if (!is(Kind::Word)) fail("expected a NexLang kind"); auto v=cur().value; ++i_; static const std::unordered_set<std::string> ok={"text","number","decimal","flag","letter","list","object","empty"}; if (!ok.count(v)) throw Error("unknown NexLang kind '"+v+"'",t_[i_-1].line,t_[i_-1].column); }
    void primary() {
        if (is(Kind::Number)||is(Kind::Text)||is(Kind::Name)) { ++i_; return; }
        if (take("enabled")||take("disabled")) return;
        if (is(Kind::Word)) { ++i_; return; }
        if (is(Kind::Symbol,"(")) { ++i_; expr(); if(!is(Kind::Symbol,")")) fail("expected ')' in expression"); ++i_; return; }
        fail("expected a value or expression");
    }
    void unary() { if(take("not")){unary();return;} if(is(Kind::Symbol,"-")){++i_;unary();return;} primary(); }
    void power() { unary(); if(is(Kind::Symbol,"^")){++i_;power();} }
    void mul() { power(); while(is(Kind::Symbol,"*")||is(Kind::Symbol,"/")||is(Kind::Symbol,"%")){++i_;power();} }
    void add() { mul(); while(is(Kind::Symbol,"+")||is(Kind::Symbol,"-")){++i_;mul();} }
    void compare() { add(); if(is(Kind::Symbol,"==")||is(Kind::Symbol,"!=")||is(Kind::Symbol,"<")||is(Kind::Symbol,">")||is(Kind::Symbol,"<=")||is(Kind::Symbol,">=")){++i_;add();} }
    void conjunction() { compare(); while(take("and")) compare(); }
    void expr() { conjunction(); while(take("or")) conjunction(); }
    void group() { if(!is(Kind::Symbol,"(")) fail("expected '(' before expression"); ++i_; expr(); if(!is(Kind::Symbol,")")) fail("expected ')' after expression"); ++i_; }
    void list() { if(!is(Kind::Symbol,"(")) fail("expected '(' before values"); ++i_; if(!is(Kind::Symbol,")")){for(;;){expr();if(!is(Kind::Symbol,","))break;++i_;}} if(!is(Kind::Symbol,")"))fail("expected ')' after values");++i_; }
    void parameters() { if(!is(Kind::Symbol,"("))fail("expected '(' before function inputs");++i_;if(!is(Kind::Symbol,")")){for(;;){name();if(!is(Kind::Symbol,":"))fail("expected ':' after parameter name");++i_;type();if(!is(Kind::Symbol,","))break;++i_;}}if(!is(Kind::Symbol,")"))fail("expected ')' after function inputs");++i_; }
    void comparison() { if(phrase({"greater","than","or","equal","to"})||phrase({"less","than","or","equal","to"})||phrase({"greater","than"})||phrase({"less","than"})||phrase({"not","equal","to"})||phrase({"equal","to"})||take("equals"))return; fail("expected a comparison phrase"); }
    Node action() { auto a=name(); if(a=="print"){word("active");word("text");word("result");word("prints");group();end();return {"simple",{}};} if(a=="calculate"){word("active");word("math");word("result");word("stores");group();word("into");name();end();return {"simple",{}};} fail("action is not implemented by this frontend yet"); }
};

class Parser {
public:
    explicit Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {}
    std::vector<Node> run() { std::vector<Node> out; while(true){skip();if(is_end())break;auto line=read_line();if(line.empty())continue;LineParser p(line);auto n=p.statement();if(!p.done())throw Error("could not parse full statement",line.back().line,line.back().column);if(n.kind=="condition")block(n,"condition",true);else if(n.kind=="repetition")block(n,"repetition",false);else if(n.kind=="function")block(n,"function",false);out.push_back(std::move(n));}return out; }
private:
    std::vector<Token> tokens_; std::size_t i_=0;
    bool is_end()const{return tokens_[i_].kind==Kind::End;}
    void skip(){while(tokens_[i_].kind==Kind::Newline)++i_;}
    std::vector<Token> read_line(){std::vector<Token> v;while(tokens_[i_].kind!=Kind::Newline&&tokens_[i_].kind!=Kind::End)v.push_back(tokens_[i_++]);if(tokens_[i_].kind==Kind::Newline)++i_;return v;}
    bool head(const std::vector<Token>& v,const std::string& a,const std::string& b="")const{return !v.empty()&&v[0].kind==Kind::Word&&v[0].value==a&&(b.empty()||(v.size()>1&&v[1].kind==Kind::Word&&v[1].value==b));}
    void block(Node& parent,const std::string& terminator,bool allow_otherwise){bool otherwise=false;for(;;){skip();if(is_end())throw Error("missing end "+terminator,tokens_[i_].line,tokens_[i_].column);auto line=read_line();if(line.empty())continue;if(head(line,"end",terminator)){if(line.size()!=2)throw Error("extra tokens after block terminator",line[2].line,line[2].column);return;}if(head(line,"otherwise")){if(!allow_otherwise||otherwise||line.size()!=1)throw Error("unexpected otherwise",line[0].line,line[0].column);otherwise=true;continue;}if(head(line,"end"))throw Error("mismatched block terminator",line[0].line,line[0].column);LineParser p(line);auto n=p.statement();if(!p.done())throw Error("could not parse full statement",line.back().line,line.back().column);if(n.kind=="condition")block(n,"condition",true);else if(n.kind=="repetition")block(n,"repetition",false);else if(n.kind=="function")block(n,"function",false);parent.children.push_back(std::move(n));}}
};
} // namespace nex

int main(int argc,char** argv){
    using namespace nex;
    if(argc==2&&std::string(argv[1])=="--version"){std::cout<<"NexLang frontend 0.1 (syntax checker)\n";return 0;}
    if(argc!=2){std::cerr<<"Usage: nexlang-check <source.nex>\n";return 2;}
    std::ifstream in(argv[1],std::ios::binary);if(!in){std::cerr<<"nexlang-check: cannot open '"<<argv[1]<<"'\n";return 2;}
    std::ostringstream data;data<<in.rdbuf();
    const std::string source = data.str();
    try{Lexer lexer(source);Parser parser(lexer.run());auto ast=parser.run();std::cout<<"Valid NexLang v0.1 syntax: "<<argv[1]<<" ("<<ast.size()<<" top-level statement(s))\n";return 0;}
    catch(const Error& e){std::cerr<<argv[1]<<":"<<e.line<<":"<<e.column<<": NexLang syntax error: "<<e.what()<<"\n";return 1;}
    catch(const std::exception& e){std::cerr<<"nexlang-check: internal error: "<<e.what()<<"\n";return 2;}
}
