#include <iostream>
#include <vector>
#include <string>
#include <cctype>
#include <map>

using namespace std;

/*
----------------------------------------------
        LEXICAL ANALYSIS (Phase 1)
----------------------------------------------
Converts raw source code into tokens like:
- Keywords: while
- Identifiers: variable names
- Numbers: 0,1,2...
- Operators: +, -, *, /, =, <, >, <=, >=, ==, !=
- Symbols: ;, (, ), {, }
*/

enum TokenType { IDENTIFIER, NUMBER, OPERATOR, KEYWORD, SYMBOL, END };

struct Token {
    TokenType type;  // type of token
    string value;    // string value of token
};

class Lexer {
    string text;
    int pos = 0;

public:
    Lexer(string t) : text(t) {}

    vector<Token> tokenize() {
        vector<Token> tokens;

        while (pos < text.size()) {
            char current = text[pos];

            // skip whitespace
            if (isspace(current)) { pos++; continue; }

            // IDENTIFIER or KEYWORD
            if (isalpha(current)) {
                string s;
                while (isalnum(text[pos])) s += text[pos++];
                if (s == "while") tokens.push_back({KEYWORD, s});
                else tokens.push_back({IDENTIFIER, s});
            }
            // NUMBER
            else if (isdigit(current)) {
                string s;
                while (isdigit(text[pos])) s += text[pos++];
                tokens.push_back({NUMBER, s});
            }
            // OPERATOR: + - * / = and relational operators
            else if (current == '+' || current == '-' || current == '*' || current == '/' || current == '=') {
                if(current == '=' && pos+1 < text.size() && text[pos+1] == '=') {
                    tokens.push_back({OPERATOR, "=="});
                    pos += 2;
                } else {
                    tokens.push_back({OPERATOR, string(1,current)});
                    pos++;
                }
            }
            // RELATIONAL OPERATORS: <, >, <=, >=, !=
            else if (current == '<' || current == '>' || current == '!') {
                string op(1,current);
                if(pos+1 < text.size() && text[pos+1] == '=') { op += '='; pos++; }
                tokens.push_back({OPERATOR, op});
                pos++;
            }
            // SYMBOLS: ; ( ) { }
            else {
                tokens.push_back({SYMBOL, string(1,current)});
                pos++;
            }
        }

        tokens.push_back({END, ""}); // End of file token
        return tokens;
    }
};

/*
----------------------------------------------
        ABSTRACT SYNTAX TREE (AST)
----------------------------------------------
Each statement or expression is represented
as a node in the AST for parsing and execution.
*/
struct ASTNode {
    string type;          // "number", "var", "op", "assign", "loop"
    string value;         // value or operator
    ASTNode* left = nullptr;
    ASTNode* right = nullptr;
    vector<ASTNode*> body; // for loops or blocks
};

/*
----------------------------------------------
        PARSER (Syntax Analysis - Phase 2)
----------------------------------------------
Converts tokens into AST and checks grammar.
Supports:
- Arithmetic expressions
- Assignment statements
- While loops with multiple statements
- Conditions with relational operators
*/
class Parser {
    vector<Token> tokens;
    int pos = 0;

    Token current() { return tokens[pos]; }
    void advance() { pos++; }

public:
    Parser(vector<Token> t) : tokens(t) {}

    // parse arithmetic expressions: +, -
    ASTNode* parseExpression() {
        ASTNode* left = parseTerm();
        while(current().value == "+" || current().value == "-") {
            string op = current().value;
            advance();
            ASTNode* node = new ASTNode();
            node->type = "op";
            node->value = op;
            node->left = left;
            node->right = parseTerm();
            left = node;
        }
        return left;
    }

    // parse terms: *, /
    ASTNode* parseTerm() {
        ASTNode* left = parseFactor();
        while(current().value == "*" || current().value == "/") {
            string op = current().value;
            advance();
            ASTNode* node = new ASTNode();
            node->type = "op";
            node->value = op;
            node->left = left;
            node->right = parseFactor();
            left = node;
        }
        return left;
    }

    // parse numbers, variables, or expressions in ()
    ASTNode* parseFactor() {
        Token tok = current();
        if(tok.type == NUMBER) {
            advance();
            ASTNode* node = new ASTNode();
            node->type = "number";
            node->value = tok.value;
            return node;
        }
        else if(tok.type == IDENTIFIER) {
            advance();
            ASTNode* node = new ASTNode();
            node->type = "var";
            node->value = tok.value;
            return node;
        }
        else if(tok.value == "(") {
            advance();
            ASTNode* node = parseCondition(); // parse relational condition inside ()
            if(current().value == ")") advance();
            return node;
        }
        return nullptr;
    }

    // parse relational conditions: <, >, <=, >=, ==, !=
    ASTNode* parseCondition() {
        ASTNode* left = parseExpression();
        string ops[] = {"<", ">", "<=", ">=", "==", "!="};
        for(string op : ops) {
            if(current().value == op) {
                advance();
                ASTNode* node = new ASTNode();
                node->type = "op";
                node->value = op;
                node->left = left;
                node->right = parseExpression();
                return node;
            }
        }
        return left;
    }

    // parse assignment: var = expression;
    ASTNode* parseAssignment() {
        ASTNode* varNode = parseFactor();
        if(current().value == "=") {
            advance();
            ASTNode* node = new ASTNode();
            node->type = "assign";
            node->left = varNode;
            node->right = parseExpression();
            if(current().value == ";") advance();
            return node;
        }
        return nullptr;
    }

    // parse while loop with block
    ASTNode* parseWhile() {
        advance(); // skip 'while'
        if(current().value != "(") { cout<<"Syntax error: expected (\n"; return nullptr;}
        advance();
        ASTNode* cond = parseCondition();
        if(current().value != ")") { cout<<"Syntax error: expected )\n"; return nullptr;}
        advance();
        if(current().value != "{") { cout<<"Syntax error: expected {\n"; return nullptr;}
        advance();

        ASTNode* node = new ASTNode();
        node->type = "loop";
        node->left = cond;

        // parse multiple statements inside {}
        while(current().value != "}") {
            node->body.push_back(parseStatement());
        }
        advance(); // skip '}'
        return node;
    }

    // parse a statement: assignment or loop
    ASTNode* parseStatement() {
        if(current().type == KEYWORD && current().value == "while") return parseWhile();
        else return parseAssignment();
    }

    // parse the whole program
    vector<ASTNode*> parse() {
        vector<ASTNode*> program;
        while(current().type != END) {
            program.push_back(parseStatement());
        }
        return program;
    }
};

/*
----------------------------------------------
        SEMANTIC ANALYSIS (Phase 3)
        & INTERPRETER (Phases 4 & 6)
----------------------------------------------
- Checks variable usage (symbol table)
- Evaluates expressions and conditions
- Executes assignments and loops
*/
map<string,int> symbolTable;

// evaluate an AST node
int evaluate(ASTNode* node) {
    if(node->type == "number") return stoi(node->value);
    else if(node->type == "var") return symbolTable[node->value];
    else if(node->type == "op") {
        int l = evaluate(node->left);
        int r = evaluate(node->right);
        if(node->value == "+") return l+r;
        if(node->value == "-") return l-r;
        if(node->value == "*") return l*r;
        if(node->value == "/") return l/r;
        if(node->value == "<") return l<r;
        if(node->value == ">") return l>r;
        if(node->value == "<=") return l<=r;
        if(node->value == ">=") return l>=r;
        if(node->value == "==") return l==r;
        if(node->value == "!=") return l!=r;
    }
    return 0;
}

// execute an AST node (assignment or loop)
void execute(ASTNode* node) {
    if(node->type == "assign") {
        int val = evaluate(node->right);
        symbolTable[node->left->value] = val;
    }
    else if(node->type == "loop") {
        while(evaluate(node->left)) {
            for(auto stmt : node->body) execute(stmt);
        }
    }
}

/*
----------------------------------------------
        MAIN PROGRAM
----------------------------------------------
- Reads source code from input
- Runs lexer, parser, and interpreter
- Prints final symbol table
*/
int main() {
    cout << "Enter code (end input with an empty line):\n";
    string line, fullCode;
    while(getline(cin,line)) {
        if(line.empty()) break;
        fullCode += line + " ";
    }

    // Phase 1: Lexical Analysis
    Lexer lexer(fullCode);
    vector<Token> tokens = lexer.tokenize();

    // Phase 2: Syntax Analysis
    Parser parser(tokens);
    vector<ASTNode*> program = parser.parse();

    // Phase 3-6: Semantic Analysis, Evaluation, Execution
    for(auto stmt : program) execute(stmt);

    // Output symbol table
    cout << "\nSymbol Table (Variable Values):\n";
    for(auto it : symbolTable) {
        cout << it.first << " = " << it.second << endl;
    }
    return 0;
}
