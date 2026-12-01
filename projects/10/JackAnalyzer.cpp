#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
using namespace std;
namespace fs = std::filesystem;
struct Token { string value, type; };
static const vector<string> keywords = {"class","constructor","function","method","field","static","var","int","char","boolean","void","true","false","null","this","let","do","if","else","while","return"};
static const string symbols = "{}()[].,;+-*/&|<>=~";
static string escapeXml(const string &s) { string r; for(char c:s) { if(c=='<') r+="&lt;"; else if(c=='>') r+="&gt;"; else if(c=='&') r+="&amp;"; else r+=c; } return r; }
static vector<Token> tokenize(const string &src) {
    vector<Token> v; size_t i=0;
    while(i<src.size()) {
        if(isspace((unsigned char)src[i])) { ++i; continue; }
        if(src.compare(i,2,"//")==0) { i=src.find('\n',i); if(i==string::npos) break; continue; }
        if(src.compare(i,2,"/*")==0) { size_t e=src.find("*/",i+2); if(e==string::npos) throw runtime_error("Unclosed block comment"); i=e+2; continue; }
        if(src[i]=='"') { size_t a=++i; while(i<src.size()&&src[i]!='"') ++i; if(i==src.size()) throw runtime_error("Unclosed string"); v.push_back({src.substr(a,i-a),"stringConstant"}); ++i; continue; }
        if(symbols.find(src[i])!=string::npos) { v.push_back({string(1,src[i]),"symbol"}); ++i; continue; }
        if(isdigit((unsigned char)src[i])) { size_t a=i; while(i<src.size()&&isdigit((unsigned char)src[i])) ++i; v.push_back({src.substr(a,i-a),"integerConstant"}); continue; }
        if(isalnum((unsigned char)src[i])||src[i]=='_') { size_t a=i; while(i<src.size()&&(isalnum((unsigned char)src[i])||src[i]=='_')) ++i; string x=src.substr(a,i-a); bool kw=false; for(auto &k:keywords) if(k==x) kw=true; v.push_back({x,kw?"keyword":"identifier"}); continue; }
        throw runtime_error(string("Unexpected character ")+src[i]);
    }
    return v;
}
class Parser {
    vector<Token> t; size_t p=0; ofstream out; int depth=0;
    void indent(){ for(int i=0;i<depth;i++) out<<"  "; }
    void open(const string &tag){ indent(); out<<"<"<<tag<<">\n"; ++depth; }
    void close(const string &tag){ --depth; indent(); out<<"</"<<tag<<">\n"; }
    const Token &peek(int n=0){ if(p+n>=t.size()) throw runtime_error("Unexpected end of file"); return t[p+n]; }
    bool is(const string &s){ return p<t.size()&&t[p].value==s; }
    void token(){ const Token &x=peek(); indent(); out<<"<"<<x.type<<"> "<<escapeXml(x.value)<<" </"<<x.type<<">\n"; ++p; }
    void eat(const string &s){ if(!is(s)) throw runtime_error("Expected '"+s+"', got '"+peek().value+"'"); token(); }
    void type(bool allowVoid=false){ if(is("int")||is("char")||is("boolean")||(allowVoid&&is("void"))) token(); else if(peek().type=="identifier") token(); else throw runtime_error("Expected type"); }
    void classVar(){ open("classVarDec"); token(); type(); token(); while(is(",")){token();token();} eat(";"); close("classVarDec"); }
    void parameterList(){ open("parameterList"); if(!is(")")){ type(); token(); while(is(",")){token();type();token();} } close("parameterList"); }
    void varDec(){ open("varDec"); eat("var"); type(); token(); while(is(",")){token();token();} eat(";"); close("varDec"); }
    void statements(){ open("statements"); while(is("let")||is("if")||is("while")||is("do")||is("return")){ if(is("let"))letStatement(); else if(is("if"))ifStatement(); else if(is("while"))whileStatement(); else if(is("do"))doStatement(); else returnStatement(); } close("statements"); }
    void letStatement(){ open("letStatement"); eat("let"); token(); if(is("[")){token();expression();eat("]");} eat("=");expression();eat(";");close("letStatement"); }
    void ifStatement(){ open("ifStatement");eat("if");eat("(");expression();eat(")");eat("{");statements();eat("}");if(is("else")){token();eat("{");statements();eat("}");}close("ifStatement"); }
    void whileStatement(){ open("whileStatement");eat("while");eat("(");expression();eat(")");eat("{");statements();eat("}");close("whileStatement"); }
    void doStatement(){ open("doStatement");eat("do");subroutineCall();eat(";");close("doStatement"); }
    void returnStatement(){ open("returnStatement");eat("return");if(!is(";"))expression();eat(";");close("returnStatement"); }
    void expression(){ open("expression");term();while(is("+")||is("-")||is("*")||is("/")||is("&")||is("|")||is("<")||is(">")||is("=")){token();term();}close("expression"); }
    void term(){ open("term"); if(peek().type=="integerConstant"||peek().type=="stringConstant"||peek().type=="keyword"){token();}
        else if(is("(") ){token();expression();eat(")");}
        else if(is("-")||is("~")){token();term();}
        else if(peek().type=="identifier"){token();if(is("[")){token();expression();eat("]");}else if(is(".")||is("(")){--p;subroutineCall();}}
        else throw runtime_error("Invalid term: "+peek().value);
        close("term"); }
    void expressionList(){ open("expressionList");if(!is(")")){expression();while(is(",")){token();expression();}}close("expressionList"); }
    void subroutineCall(){ token();if(is(".")){token();token();}eat("(");expressionList();eat(")"); }
    void subroutine(){ open("subroutineDec");token();type(true);token();eat("(");parameterList();eat(")");eat("{");while(is("var"))varDec();statements();eat("}");close("subroutineDec"); }
public:
    Parser(vector<Token> tokens,const string &path):t(std::move(tokens)),out(path){if(!out)throw runtime_error("Cannot create XML output");}
    void parse(){open("class");eat("class");token();eat("{");while(is("static")||is("field"))classVar();while(is("constructor")||is("function")||is("method"))subroutine();eat("}");close("class");if(p!=t.size())throw runtime_error("Extra tokens after class");}
};
int main(int argc,char **argv){if(argc!=2){cerr<<"Usage: jackanalyzer <file.jack|directory>\n";return 1;}try{fs::path in(argv[1]);vector<fs::path> files;if(fs::is_directory(in)){for(auto &e:fs::directory_iterator(in))if(e.path().extension()==".jack")files.push_back(e.path());}else files.push_back(in);for(auto &f:files){ifstream src(f);if(!src)throw runtime_error("Cannot open "+f.string());string content(istreambuf_iterator<char>(src),{});auto toks=tokenize(content);fs::path out=f;out.replace_extension(".xml");Parser parser(std::move(toks),out.string());parser.parse();cout<<"Parsed "<<f.filename().string()<<"\n";}}catch(const exception &e){cerr<<"Jack analyzer error: "<<e.what()<<"\n";return 1;}return 0;}