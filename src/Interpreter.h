#pragma once
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include <atomic>
#include <thread>
#include <mutex>

// --- Lexer Types ---

enum TokenType {
    // End of File
    TOKEN_EOF, 
    
    // Identifiers & Literals
    TOKEN_ID, TOKEN_NUMBER, 
    
    // Symbols
    TOKEN_LBRACE, TOKEN_RBRACE,     // { }
    TOKEN_LPAREN, TOKEN_RPAREN,     // ( )
    TOKEN_SEMICOLON, TOKEN_COMMA,   // ; ,
    
    // Operators
    TOKEN_ASSIGN,                   // =
    TOKEN_PLUS, TOKEN_MINUS,        // + -
    TOKEN_STAR, TOKEN_SLASH,        // * /
    TOKEN_GT, TOKEN_LT,             // > <
    TOKEN_GE, TOKEN_LE,             // >= <=
    TOKEN_EQ, TOKEN_NE,             // == !=
    
    // Keywords
    TOKEN_INT,                      // int
    TOKEN_IF, TOKEN_ELSE,           // if else
    TOKEN_WHILE, TOKEN_DO, TOKEN_FOR, // while do for
    TOKEN_RETURN                    // return
};

struct Token {
    TokenType type;
    std::string text;
    int line;
};

// --- AST Types ---

struct Stmt;
struct Expr;

typedef std::shared_ptr<Stmt> StmtPtr;
typedef std::shared_ptr<Expr> ExprPtr;

struct Stmt {
    virtual ~Stmt() = default;
};

struct Expr {
    virtual ~Expr() = default;
};

// Statements
struct BlockStmt : Stmt {
    std::vector<StmtPtr> statements;
};

struct VarDeclStmt : Stmt {
    std::string name;
    ExprPtr initializer;
};

struct IfStmt : Stmt {
    ExprPtr condition;
    StmtPtr thenBranch;
    StmtPtr elseBranch;
};

struct WhileStmt : Stmt {
    ExprPtr condition;
    StmtPtr body;
};

struct DoWhileStmt : Stmt {
    StmtPtr body;
    ExprPtr condition;
};

struct ForStmt : Stmt {
    StmtPtr init;
    ExprPtr condition;
    ExprPtr increment;
    StmtPtr body;
};

struct ExprStmt : Stmt {
    ExprPtr expression;
};

// Expressions
struct BinaryExpr : Expr {
    ExprPtr left;
    TokenType op;
    ExprPtr right;
};

struct UnaryExpr : Expr {
    TokenType op;
    ExprPtr right;
};

struct LiteralExpr : Expr {
    float value; // We'll store everything as float internally for simplicity, but enforce int for variables
    bool isInt;
};

struct VariableExpr : Expr {
    std::string name;
};

struct CallExpr : Expr {
    std::string callee;
    std::vector<ExprPtr> args;
};

struct AssignExpr : Expr {
    std::string name;
    ExprPtr value;
};

// --- Runtime Types ---

struct Value {
    float val; // Simplified: everything is a number
};

// --- Interpreter ---

class Interpreter {
public:
    Interpreter();
    ~Interpreter();
    
    void Load(const std::string& code);
    void Start();
    void Stop();
    bool IsRunning() const { return isRunning; }
    
    // Interface for Simulation
    float GetSensor(const std::string& name);
    void SetSensor(const std::string& name, float value);
    
    // Robot Actions (Output)
    struct RobotState {
        float leftMotor = 0;
        float rightMotor = 0;
    } robotState;
    
    std::function<void()> updateCallback;

private:
    std::string source;
    std::vector<Token> tokens;
    int currentToken;
    
    // Threading
    std::atomic<bool> isRunning;
    std::thread executionThread;
    std::mutex memoryMutex;
    
    // Environment
    std::map<std::string, float> globals; // User variables (int only, but stored as float for simplicity)
    std::map<std::string, float> sensors; // Reserved: fdist, ldist, rdist
    
    // Parsing
    void Tokenize();
    Token Peek(int offset = 0);
    Token Consume();
    bool Match(TokenType type);
    bool Check(TokenType type);
    
    std::vector<StmtPtr> ParseProgram();
    StmtPtr ParseStatement();
    StmtPtr ParseBlock();
    StmtPtr ParseVarDecl();
    StmtPtr ParseIf();
    StmtPtr ParseWhile();
    StmtPtr ParseDoWhile();
    StmtPtr ParseFor();
    StmtPtr ParseExprStmt();
    
    ExprPtr ParseExpression();
    ExprPtr ParseAssignment();
    ExprPtr ParseEquality();
    ExprPtr ParseRelational();
    ExprPtr ParseTerm();
    ExprPtr ParseFactor();
    ExprPtr ParseUnary();
    ExprPtr ParsePrimary();
    
    // Execution
    void Run();
    void Execute(StmtPtr stmt);
    float Evaluate(ExprPtr expr);
    
    void Builtin_Forward();
    void Builtin_Backward();
    void Builtin_Left();
    void Builtin_Right();
    void Builtin_Stop();
};
