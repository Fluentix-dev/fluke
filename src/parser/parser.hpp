#pragma once
#include "../lexer/tokens.hpp"
#include "nodes.hpp"
#include "statements.hpp"
#include "../errors/results.hpp"
#include "types.hpp"
#include <vector>
#include <memory>
namespace fluke {
    struct Parser {
    public:
        Parser(const std::vector<Token> &tokens);
        const Result<std::shared_ptr<BlockStatement>> generate_ast();
    private:
        std::vector<Token> tokens;
        size_t index;
        void advance();
        const Result<std::shared_ptr<Statement>> check_semicolon(const std::shared_ptr<Statement> &stmt);
        const Result<std::shared_ptr<Statement>> statement();
        const Result<std::shared_ptr<Expression>> expression();
        const Result<std::shared_ptr<Expression>> or_();
        const Result<std::shared_ptr<Expression>> and_();
        const Result<std::shared_ptr<Expression>> comparative();
        const Result<std::shared_ptr<Expression>> additive();
        const Result<std::shared_ptr<Expression>> multiplicative();
        const Result<std::shared_ptr<Expression>> unary();
        const Result<std::shared_ptr<Expression>> primary();
        const Result<std::shared_ptr<Type>> type();
        const Result<std::shared_ptr<Type>> primary_type();
        const Result<std::shared_ptr<Statement>> let();
        const Result<std::shared_ptr<Statement>> block();
        const Result<std::shared_ptr<Statement>> if_statement();
        const Result<std::shared_ptr<Statement>> while_statement();
        const Result<std::shared_ptr<Statement>> break_statement();
        const Result<std::shared_ptr<Statement>> continue_statement();
        const Result<std::shared_ptr<Statement>> forever();
        const Result<std::shared_ptr<Statement>> assignment(const std::shared_ptr<Expression> &assigner);
    };
}
