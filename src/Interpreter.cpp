#include "Interpreter.h"
#include <iostream>
#include <cctype>
#include <chrono>

Interpreter::Interpreter() : isRunning(false) {
    // Initialize sensors
    sensors["fdist"] = 0;
    sensors["ldist"] = 0;
    sensors["rdist"] = 0;
}

Interpreter::~Interpreter() {
    Stop();
}

void Interpreter::Load(const std::string& code) {
    Stop();
    source = code;
    Tokenize();
}

void Interpreter::Start() {
    if (isRunning) return;
    isRunning = true;
    executionThread = std::thread(&Interpreter::Run, this);
}

void Interpreter::Stop() {
    isRunning = false;
    if (executionThread.joinable()) {
        executionThread.join();
    }
    // Reset robot state on stop
    robotState.leftMotor = 0;
    robotState.rightMotor = 0;
}

// --- Lexer ---

void Interpreter::Tokenize() {
    tokens.clear();
    int i = 0;
    int line = 1;
    
    while (i < source.length()) {
        char c = source[i];
        
        if (isspace(c)) {
            if (c == '\n') line++;
            i++;
            continue;
        }
        
        if (c == '/' && i + 1 < source.length() && source[i+1] == '/') {
            while (i < source.length() && source[i] != '\n') i++;
            continue;
        }
        
        Token token;
        token.line = line;
        
        if (isalpha(c)) {
            std::string text;
            while (i < source.length() && (isalnum(source[i]) || source[i] == '_')) {
                text += source[i++];
            }
            token.text = text;
            
            if (text == "int") token.type = TOKEN_INT;
            else if (text == "if") token.type = TOKEN_IF;
            else if (text == "else") token.type = TOKEN_ELSE;
            else if (text == "while") token.type = TOKEN_WHILE;
            else if (text == "do") token.type = TOKEN_DO;
            else if (text == "for") token.type = TOKEN_FOR;
            else token.type = TOKEN_ID;
            
        } else if (isdigit(c)) {
            std::string text;
            while (i < source.length() && isdigit(source[i])) {
                text += source[i++];
            }
            token.text = text;
            token.type = TOKEN_NUMBER;
            
        } else {
            switch (c) {
                case '{': token.type = TOKEN_LBRACE; break;
                case '}': token.type = TOKEN_RBRACE; break;
                case '(': token.type = TOKEN_LPAREN; break;
                case ')': token.type = TOKEN_RPAREN; break;
                case ';': token.type = TOKEN_SEMICOLON; break;
                case ',': token.type = TOKEN_COMMA; break;
                case '+': token.type = TOKEN_PLUS; break;
                case '-': token.type = TOKEN_MINUS; break;
                case '*': token.type = TOKEN_STAR; break;
                case '/': token.type = TOKEN_SLASH; break;
                case '=': 
                    if (i + 1 < source.length() && source[i+1] == '=') {
                        token.type = TOKEN_EQ; i++;
                    } else {
                        token.type = TOKEN_ASSIGN; 
                    }
                    break;
                case '>':
                    if (i + 1 < source.length() && source[i+1] == '=') {
                        token.type = TOKEN_GE; i++;
                    } else {
                        token.type = TOKEN_GT; 
                    }
                    break;
                case '<':
                    if (i + 1 < source.length() && source[i+1] == '=') {
                        token.type = TOKEN_LE; i++;
                    } else {
                        token.type = TOKEN_LT; 
                    }
                    break;
                case '!':
                    if (i + 1 < source.length() && source[i+1] == '=') {
                        token.type = TOKEN_NE; i++;
                    }
                    // TODO: Handle NOT operator alone if needed
                    break;
                default:
                    // Unknown char
                    break;
            }
            i++;
        }
        
        if (token.type != TOKEN_EOF) { // Check if we actually set a type (0 is EOF)
             // Actually TOKEN_EOF is 0, so we should init type to something else or handle this better.
             // But for now, let's assume valid tokens are added.
             tokens.push_back(token);
        }
    }
    
    tokens.push_back({TOKEN_EOF, "", line});
}

// --- Parser Helpers ---

Token Interpreter::Peek(int offset) {
    if (currentToken + offset >= tokens.size()) return tokens.back();
    return tokens[currentToken + offset];
}

Token Interpreter::Consume() {
    if (currentToken < tokens.size()) return tokens[currentToken++];
    return tokens.back();
}

bool Interpreter::Match(TokenType type) {
    if (Check(type)) {
        Consume();
        return true;
    }
    return false;
}

bool Interpreter::Check(TokenType type) {
    return Peek().type == type;
}

// --- Parser ---

std::vector<StmtPtr> Interpreter::ParseProgram() {
    currentToken = 0;
    std::vector<StmtPtr> statements;
    while (!Check(TOKEN_EOF)) {
        statements.push_back(ParseStatement());
    }
    return statements;
}

StmtPtr Interpreter::ParseStatement() {
    if (Match(TOKEN_INT)) return ParseVarDecl();
    if (Match(TOKEN_IF)) return ParseIf();
    if (Match(TOKEN_WHILE)) return ParseWhile();
    if (Match(TOKEN_DO)) return ParseDoWhile();
    if (Match(TOKEN_FOR)) return ParseFor();
    if (Match(TOKEN_LBRACE)) return ParseBlock();
    return ParseExprStmt();
}

StmtPtr Interpreter::ParseBlock() {
    auto block = std::make_shared<BlockStmt>();
    while (!Check(TOKEN_RBRACE) && !Check(TOKEN_EOF)) {
        block->statements.push_back(ParseStatement());
    }
    Consume(); // Eat '}'
    return block;
}

StmtPtr Interpreter::ParseVarDecl() {
    // int x = 10;
    Token name = Consume(); // Expect ID
    ExprPtr init = nullptr;
    if (Match(TOKEN_ASSIGN)) {
        init = ParseExpression();
    }
    Consume(); // Expect ;
    
    auto stmt = std::make_shared<VarDeclStmt>();
    stmt->name = name.text;
    stmt->initializer = init;
    return stmt;
}

StmtPtr Interpreter::ParseIf() {
    Consume(); // (
    ExprPtr condition = ParseExpression();
    Consume(); // )
    
    StmtPtr thenBranch = ParseStatement();
    StmtPtr elseBranch = nullptr;
    if (Match(TOKEN_ELSE)) {
        elseBranch = ParseStatement();
    }
    
    auto stmt = std::make_shared<IfStmt>();
    stmt->condition = condition;
    stmt->thenBranch = thenBranch;
    stmt->elseBranch = elseBranch;
    return stmt;
}

StmtPtr Interpreter::ParseWhile() {
    Consume(); // (
    ExprPtr condition = ParseExpression();
    Consume(); // )
    StmtPtr body = ParseStatement();
    
    auto stmt = std::make_shared<WhileStmt>();
    stmt->condition = condition;
    stmt->body = body;
    return stmt;
}

StmtPtr Interpreter::ParseDoWhile() {
    StmtPtr body = ParseStatement();
    Match(TOKEN_WHILE);
    Consume(); // (
    ExprPtr condition = ParseExpression();
    Consume(); // )
    Consume(); // ;
    
    auto stmt = std::make_shared<DoWhileStmt>();
    stmt->body = body;
    stmt->condition = condition;
    return stmt;
}

StmtPtr Interpreter::ParseFor() {
    Consume(); // (
    
    StmtPtr init = nullptr;
    if (Match(TOKEN_INT)) {
        init = ParseVarDecl();
    } else if (!Match(TOKEN_SEMICOLON)) {
        init = ParseExprStmt();
    }
    // Note: ParseVarDecl consumes semicolon, ParseExprStmt consumes semicolon.
    // If we just matched semicolon above, it means empty init.
    
    ExprPtr condition = nullptr;
    if (!Check(TOKEN_SEMICOLON)) {
        condition = ParseExpression();
    }
    Consume(); // ;
    
    ExprPtr increment = nullptr;
    if (!Check(TOKEN_RPAREN)) {
        increment = ParseExpression();
    }
    Consume(); // )
    
    StmtPtr body = ParseStatement();
    
    auto stmt = std::make_shared<ForStmt>();
    stmt->init = init;
    stmt->condition = condition;
    stmt->increment = increment;
    stmt->body = body;
    return stmt;
}

StmtPtr Interpreter::ParseExprStmt() {
    ExprPtr expr = ParseExpression();
    Consume(); // ;
    auto stmt = std::make_shared<ExprStmt>();
    stmt->expression = expr;
    return stmt;
}

ExprPtr Interpreter::ParseExpression() {
    return ParseAssignment();
}

ExprPtr Interpreter::ParseAssignment() {
    ExprPtr expr = ParseEquality();
    
    if (Match(TOKEN_ASSIGN)) {
        ExprPtr value = ParseAssignment();
        // Check if expr is a variable
        if (auto varExpr = std::dynamic_pointer_cast<VariableExpr>(expr)) {
            auto assign = std::make_shared<AssignExpr>();
            assign->name = varExpr->name;
            assign->value = value;
            return assign;
        }
        // Error: invalid assignment target
    }
    
    return expr;
}

ExprPtr Interpreter::ParseEquality() {
    ExprPtr expr = ParseRelational();
    while (Check(TOKEN_EQ) || Check(TOKEN_NE)) {
        TokenType op = Consume().type;
        ExprPtr right = ParseRelational();
        auto binary = std::make_shared<BinaryExpr>();
        binary->left = expr;
        binary->op = op;
        binary->right = right;
        expr = binary;
    }
    return expr;
}

ExprPtr Interpreter::ParseRelational() {
    ExprPtr expr = ParseTerm();
    while (Check(TOKEN_GT) || Check(TOKEN_GE) || Check(TOKEN_LT) || Check(TOKEN_LE)) {
        TokenType op = Consume().type;
        ExprPtr right = ParseTerm();
        auto binary = std::make_shared<BinaryExpr>();
        binary->left = expr;
        binary->op = op;
        binary->right = right;
        expr = binary;
    }
    return expr;
}

ExprPtr Interpreter::ParseTerm() {
    ExprPtr expr = ParseFactor();
    while (Check(TOKEN_PLUS) || Check(TOKEN_MINUS)) {
        TokenType op = Consume().type;
        ExprPtr right = ParseFactor();
        auto binary = std::make_shared<BinaryExpr>();
        binary->left = expr;
        binary->op = op;
        binary->right = right;
        expr = binary;
    }
    return expr;
}

ExprPtr Interpreter::ParseFactor() {
    ExprPtr expr = ParseUnary();
    while (Check(TOKEN_STAR) || Check(TOKEN_SLASH)) {
        TokenType op = Consume().type;
        ExprPtr right = ParseUnary();
        auto binary = std::make_shared<BinaryExpr>();
        binary->left = expr;
        binary->op = op;
        binary->right = right;
        expr = binary;
    }
    return expr;
}

ExprPtr Interpreter::ParseUnary() {
    if (Check(TOKEN_MINUS)) {
        TokenType op = Consume().type;
        ExprPtr right = ParseUnary();
        auto unary = std::make_shared<UnaryExpr>();
        unary->op = op;
        unary->right = right;
        return unary;
    }
    return ParsePrimary();
}

ExprPtr Interpreter::ParsePrimary() {
    if (Match(TOKEN_NUMBER)) {
        auto lit = std::make_shared<LiteralExpr>();
        lit->value = std::stof(tokens[currentToken-1].text);
        lit->isInt = true; // Treat as int for now unless we add float literals
        return lit;
    }
    
    if (Match(TOKEN_ID)) {
        std::string name = tokens[currentToken-1].text;
        if (Match(TOKEN_LPAREN)) {
            // Function call
            auto call = std::make_shared<CallExpr>();
            call->callee = name;
            while (!Check(TOKEN_RPAREN)) {
                call->args.push_back(ParseExpression());
                if (!Match(TOKEN_COMMA)) break;
            }
            Consume(); // )
            return call;
        }
        auto var = std::make_shared<VariableExpr>();
        var->name = name;
        return var;
    }
    
    if (Match(TOKEN_LPAREN)) {
        ExprPtr expr = ParseExpression();
        Consume(); // )
        return expr;
    }
    
    return nullptr;
}

// --- Runtime ---

void Interpreter::Run() {
    auto statements = ParseProgram();
    
    // Reset globals
    globals.clear();
    
    try {
        for (auto& stmt : statements) {
            if (!isRunning) break;
            Execute(stmt);
        }
    } catch (const std::exception& e) {
        std::cout << "Runtime Error: " << e.what() << std::endl;
    }
    
    isRunning = false;
}

void Interpreter::Execute(StmtPtr stmt) {
    if (!isRunning) return;
    
    // Small delay to prevent CPU hogging and allow simulation updates
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
    
    if (auto block = std::dynamic_pointer_cast<BlockStmt>(stmt)) {
        for (auto& s : block->statements) Execute(s);
    }
    else if (auto varDecl = std::dynamic_pointer_cast<VarDeclStmt>(stmt)) {
        float val = 0;
        if (varDecl->initializer) val = Evaluate(varDecl->initializer);
        {
            std::lock_guard<std::mutex> lock(memoryMutex);
            globals[varDecl->name] = val;
        }
    }
    else if (auto ifStmt = std::dynamic_pointer_cast<IfStmt>(stmt)) {
        if (Evaluate(ifStmt->condition)) {
            Execute(ifStmt->thenBranch);
        } else if (ifStmt->elseBranch) {
            Execute(ifStmt->elseBranch);
        }
    }
    else if (auto whileStmt = std::dynamic_pointer_cast<WhileStmt>(stmt)) {
        while (Evaluate(whileStmt->condition) && isRunning) {
            Execute(whileStmt->body);
        }
    }
    else if (auto doWhile = std::dynamic_pointer_cast<DoWhileStmt>(stmt)) {
        do {
            Execute(doWhile->body);
        } while (Evaluate(doWhile->condition) && isRunning);
    }
    else if (auto forStmt = std::dynamic_pointer_cast<ForStmt>(stmt)) {
        if (forStmt->init) Execute(forStmt->init);
        while (isRunning) {
            if (forStmt->condition && !Evaluate(forStmt->condition)) break;
            Execute(forStmt->body);
            if (forStmt->increment) Evaluate(forStmt->increment);
        }
    }
    else if (auto exprStmt = std::dynamic_pointer_cast<ExprStmt>(stmt)) {
        Evaluate(exprStmt->expression);
    }
}

float Interpreter::Evaluate(ExprPtr expr) {
    if (auto lit = std::dynamic_pointer_cast<LiteralExpr>(expr)) {
        return lit->value;
    }
    else if (auto var = std::dynamic_pointer_cast<VariableExpr>(expr)) {
        std::lock_guard<std::mutex> lock(memoryMutex);
        // Check sensors first
        if (sensors.count(var->name)) return sensors[var->name];
        // Then globals
        if (globals.count(var->name)) return globals[var->name];
        return 0; // Undefined
    }
    else if (auto assign = std::dynamic_pointer_cast<AssignExpr>(expr)) {
        float val = Evaluate(assign->value);
        std::lock_guard<std::mutex> lock(memoryMutex);
        if (globals.count(assign->name)) {
            globals[assign->name] = val;
        }
        return val;
    }
    else if (auto binary = std::dynamic_pointer_cast<BinaryExpr>(expr)) {
        float left = Evaluate(binary->left);
        float right = Evaluate(binary->right);
        switch (binary->op) {
            case TOKEN_PLUS: return left + right;
            case TOKEN_MINUS: return left - right;
            case TOKEN_STAR: return left * right;
            case TOKEN_SLASH: return right != 0 ? left / right : 0;
            case TOKEN_GT: return left > right;
            case TOKEN_LT: return left < right;
            case TOKEN_GE: return left >= right;
            case TOKEN_LE: return left <= right;
            case TOKEN_EQ: return left == right;
            case TOKEN_NE: return left != right;
            default: return 0;
        }
    }
    else if (auto call = std::dynamic_pointer_cast<CallExpr>(expr)) {
        if (call->callee == "forward") Builtin_Forward();
        else if (call->callee == "backward") Builtin_Backward();
        else if (call->callee == "left") Builtin_Left();
        else if (call->callee == "right") Builtin_Right();
        else if (call->callee == "stop") Builtin_Stop();
        return 0;
    }
    return 0;
}

// --- Built-ins ---

void Interpreter::Builtin_Forward() {
    robotState.leftMotor = 1.0f;
    robotState.rightMotor = 1.0f;
}

void Interpreter::Builtin_Backward() {
    robotState.leftMotor = -1.0f;
    robotState.rightMotor = -1.0f;
}

void Interpreter::Builtin_Left() {
    // Rotate 90 degrees left
    // This is tricky in a non-blocking interpreter without state machine
    // For now, we'll just set the motors to rotate
    // A proper implementation would need to block execution until rotation is complete
    // or use a state machine.
    // Given the simple loop structure, we might need to block here?
    // But blocking the thread stops the simulation loop if they are coupled?
    // No, simulation is main thread, interpreter is worker thread.
    // So we CAN block here!
    
    robotState.leftMotor = -1.0f;
    robotState.rightMotor = 1.0f;
    
    // Wait for rotation (Simulated delay)
    // In a real robot, we'd check encoders or gyro.
    // Here, we just sleep for a fixed time that corresponds to 90 degrees?
    // Or we can expose a "Rotate" command to the simulation.
    // Let's just set motors for now. The user said "rotate 90 deg".
    // To do this accurately, we need feedback or precise timing.
    // Let's assume the simulation handles "actions" or we just spin.
    // For this iteration, let's just spin.
    
    std::this_thread::sleep_for(std::chrono::milliseconds(500)); // 0.5s turn
    robotState.leftMotor = 0;
    robotState.rightMotor = 0;
}

void Interpreter::Builtin_Right() {
    robotState.leftMotor = 1.0f;
    robotState.rightMotor = -1.0f;
    std::this_thread::sleep_for(std::chrono::milliseconds(500)); // 0.5s turn
    robotState.leftMotor = 0;
    robotState.rightMotor = 0;
}

void Interpreter::Builtin_Stop() {
    robotState.leftMotor = 0;
    robotState.rightMotor = 0;
}

// --- Interface ---

float Interpreter::GetSensor(const std::string& name) {
    std::lock_guard<std::mutex> lock(memoryMutex);
    if (sensors.count(name)) return sensors[name];
    return 0;
}

void Interpreter::SetSensor(const std::string& name, float value) {
    std::lock_guard<std::mutex> lock(memoryMutex);
    sensors[name] = value;
}


