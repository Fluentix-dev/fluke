#include "parser.hpp"
#include "statements.hpp"
#include "nodes.hpp"
#include "../errors/results.hpp"
#include "expressions.hpp"
#include "../positions/positions.hpp"
#include <vector>
#include <memory>
namespace fluke {
    Parser::Parser(const std::vector<Token> &tokens) : tokens(tokens), index(0) {}
    void Parser::advance() {
        this->index++;
    }

    const Result<std::shared_ptr<Statement>> Parser::check_semicolon(const std::shared_ptr<Statement> &stmt) {
        if (this->index >= this->tokens.size()) {
            return Result<std::shared_ptr<Statement>>(nullptr, Error(this->tokens[0].start(), this->tokens[0].start(), "Syntax Error", "expected ';'"));
        }

        if (this->tokens[this->index].type() == TokenType::SEMICOLON) {
            this->advance();
            return Result<std::shared_ptr<Statement>>(stmt, Error(this->tokens[0].start(), this->tokens[0].end(), "", ""));
        }

        return Result<std::shared_ptr<Statement>>(nullptr, Error(this->tokens[this->index].start(), this->tokens[this->index].end(), "Syntax Error", "expected ';', got '" + this->tokens[this->index].value() + "'"));
    }

    const Result<std::shared_ptr<BlockStatement>> Parser::generate_ast() {
        std::vector<std::shared_ptr<Statement>> body = {};
        while (this->index < this->tokens.size() && this->tokens[this->index].type() != TokenType::END_OF_FILE) {
            while (this->index < this->tokens.size() && this->tokens[this->index].type() == TokenType::SEMICOLON) {
                this->advance();
            }

            if (this->index >= this->tokens.size() || this->tokens[this->index].type() == TokenType::END_OF_FILE) {
                break;
            }

            const Result<std::shared_ptr<Statement>> stmt = this->statement();
            if (!stmt.error().type().empty()) {
                return Result<std::shared_ptr<BlockStatement>>(nullptr, stmt.error());
            }

            body.push_back(stmt.result());
        }

        return Result<std::shared_ptr<BlockStatement>>(std::make_shared<BlockStatement>(this->tokens[0].start(), this->tokens[this->tokens.size()-1].end(), body), Error(this->tokens[0].start(), this->tokens[0].start(), "", ""));
    }

    const Result<std::shared_ptr<Statement>> Parser::statement() {
        switch (this->tokens[this->index].type()) {
            case TokenType::LET: {
                const Result<std::shared_ptr<Statement>> let_statement = this->let();
                if (!let_statement.error().type().empty()) {
                    return let_statement;
                }

                return this->check_semicolon(let_statement.result());
            } case TokenType::LEFT_BRACE:
                return this->block();
            case TokenType::IF:
                return this->if_statement();
            case TokenType::WHILE:
                return this->while_statement();
            case TokenType::BREAK:
                return this->break_statement();
            case TokenType::CONTINUE:
                return this->continue_statement();
            case TokenType::FOREVER:
                return this->forever();
            default: {
                const Result<std::shared_ptr<Expression>> expr = this->expression();
                if (!expr.error().type().empty()) {
                    return Result<std::shared_ptr<Statement>>(nullptr, expr.error());
                }

                if (this->index < this->tokens.size() && this->tokens[this->index].type() == TokenType::EQUALS) {
                    const Result<std::shared_ptr<Statement>> assignment = this->assignment(expr.result());
                    if (!assignment.error().type().empty()) {
                        return assignment;
                    }

                    return this->check_semicolon(assignment.result());
                }

                return this->check_semicolon(expr.result());
            }
        }
    }

    const Result<std::shared_ptr<Expression>> Parser::expression() {
        return this->or_();
    }

    const Result<std::shared_ptr<Expression>> Parser::or_() {
        Result<std::shared_ptr<Expression>> lhs = this->and_();
        if (!lhs.error().type().empty()) {
            return lhs;
        }

        while (this->index < this->tokens.size() && this->tokens[this->index].type() == TokenType::OR) {
            const std::string op = this->tokens[this->index].value();
            this->advance();
            
            const Result<std::shared_ptr<Expression>> rhs = this->and_();
            if (!rhs.error().type().empty()) {
                return rhs;
            }

            lhs = Result<std::shared_ptr<Expression>>(std::make_shared<BinaryExpression>(lhs.result()->start(), rhs.result()->end(), lhs.result(), op, rhs.result()), lhs.error());
        }

        return lhs;
    }

    const Result<std::shared_ptr<Expression>> Parser::and_() {
        Result<std::shared_ptr<Expression>> lhs = this->comparative();
        if (!lhs.error().type().empty()) {
            return lhs;
        }

        while (this->index < this->tokens.size() && this->tokens[this->index].type() == TokenType::AND) {
            const std::string op = this->tokens[this->index].value();
            this->advance();
            
            const Result<std::shared_ptr<Expression>> rhs = this->comparative();
            if (!rhs.error().type().empty()) {
                return rhs;
            }

            lhs = Result<std::shared_ptr<Expression>>(std::make_shared<BinaryExpression>(lhs.result()->start(), rhs.result()->end(), lhs.result(), op, rhs.result()), lhs.error());
        }

        return lhs;
    }

    const Result<std::shared_ptr<Expression>> Parser::comparative() {
        Result<std::shared_ptr<Expression>> lhs = this->additive();
        if (!lhs.error().type().empty()) {
            return lhs;
        }

        while (this->index < this->tokens.size() && (this->tokens[this->index].type() == TokenType::DOUBLE_EQUALS || this->tokens[this->index].type() == TokenType::NOT_EQUALS || this->tokens[this->index].type() == TokenType::GREATER_THAN || this->tokens[this->index].type() == TokenType::SMALLER_THAN || this->tokens[this->index].type() == TokenType::GREATER_THAN_OR_EQUALS || this->tokens[this->index].type() == TokenType::SMALLER_THAN_OR_EQUALS)) {
            const std::string op = this->tokens[this->index].value();
            this->advance();
            
            const Result<std::shared_ptr<Expression>> rhs = this->additive();
            if (!rhs.error().type().empty()) {
                return rhs;
            }

            lhs = Result<std::shared_ptr<Expression>>(std::make_shared<BinaryExpression>(lhs.result()->start(), rhs.result()->end(), lhs.result(), op, rhs.result()), lhs.error());
        }

        return lhs;
    }

    const Result<std::shared_ptr<Expression>> Parser::additive() {
        Result<std::shared_ptr<Expression>> lhs = this->multiplicative();
        if (!lhs.error().type().empty()) {
            return lhs;
        }

        while (this->index < this->tokens.size() && (this->tokens[this->index].type() == TokenType::PLUS || this->tokens[this->index].type() == TokenType::MINUS)) {
            const std::string op = this->tokens[this->index].value();
            this->advance();
            
            const Result<std::shared_ptr<Expression>> rhs = this->multiplicative();
            if (!rhs.error().type().empty()) {
                return rhs;
            }

            lhs = Result<std::shared_ptr<Expression>>(std::make_shared<BinaryExpression>(lhs.result()->start(), rhs.result()->end(), lhs.result(), op, rhs.result()), lhs.error());
        }

        return lhs;
    }

    const Result<std::shared_ptr<Expression>> Parser::multiplicative() {
        Result<std::shared_ptr<Expression>> lhs = this->unary();
        if (!lhs.error().type().empty()) {
            return lhs;
        }

        while (this->index < this->tokens.size() && (this->tokens[this->index].type() == TokenType::MULTIPLY || this->tokens[this->index].type() == TokenType::DIVIDE)) {
            const std::string op = this->tokens[this->index].value();
            this->advance();
            
            const Result<std::shared_ptr<Expression>> rhs = this->unary();
            if (!rhs.error().type().empty()) {
                return rhs;
            }

            lhs = Result<std::shared_ptr<Expression>>(std::make_shared<BinaryExpression>(lhs.result()->start(), rhs.result()->end(), lhs.result(), op, rhs.result()), lhs.error());
        }

        return lhs;
    }

    const Result<std::shared_ptr<Expression>> Parser::unary() {
        if (this->index < this->tokens.size() && (this->tokens[this->index].type() == TokenType::PLUS || this->tokens[this->index].type() == TokenType::MINUS || this->tokens[this->index].type() == TokenType::NOT)) {
            const Position start = this->tokens[this->index].start();
            const std::string op = this->tokens[this->index].value();
            this->advance();

            const Result<std::shared_ptr<Expression>> value = this->unary();
            if (!value.error().type().empty()) {
                return value;
            }

            return Result<std::shared_ptr<Expression>>(std::make_shared<UnaryExpression>(start, value.result()->end(), op, value.result()), value.error());
        }

        return this->primary();
    }

    const Result<std::shared_ptr<Expression>> Parser::primary() {
        if (this->index < this->tokens.size()) {
            switch (this->tokens[this->index].type()) {
                case TokenType::INT: {
                    const Position start = this->tokens[this->index].start();
                    const Position end = this->tokens[this->index].end();
                    const std::string value = this->tokens[this->index].value();
                    this->advance();
                    return Result<std::shared_ptr<Expression>>(std::make_shared<IntExpression>(start, end, value), Error(this->tokens[0].start(), this->tokens[0].start(), "", ""));
                } case TokenType::FLOAT: {
                    const Position start = this->tokens[this->index].start();
                    const Position end = this->tokens[this->index].end();
                    const std::string value = this->tokens[this->index].value();
                    this->advance();
                    return Result<std::shared_ptr<Expression>>(std::make_shared<FloatExpression>(start, end, value), Error(this->tokens[0].start(), this->tokens[0].start(), "", ""));
                } case TokenType::IDENTIFIER: {
                    const Position start = this->tokens[this->index].start();   
                    const Position end = this->tokens[this->index].end();
                    const std::string symbol = this->tokens[this->index].value();
                    this->advance();
                    return Result<std::shared_ptr<Expression>>(std::make_shared<IdentifierExpression>(start, end, symbol), Error(this->tokens[0].start(), this->tokens[0].start(), "", ""));
                } case TokenType::TRUE: {
                    const Position start = this->tokens[this->index].start();   
                    const Position end = this->tokens[this->index].end();
                    this->advance();
                    return Result<std::shared_ptr<Expression>>(std::make_shared<BooleanExpression>(start, end, true), Error(this->tokens[0].start(), this->tokens[0].start(), "", ""));
                } case TokenType::FALSE: {
                    const Position start = this->tokens[this->index].start();   
                    const Position end = this->tokens[this->index].end();
                    this->advance();
                    return Result<std::shared_ptr<Expression>>(std::make_shared<BooleanExpression>(start, end, false), Error(this->tokens[0].start(), this->tokens[0].start(), "", ""));
                } case TokenType::LEFT_PAREN: {
                    const Position start = this->tokens[this->index].start();
                    this->advance();
                    Result<std::shared_ptr<Expression>> value = this->expression();
                    if (!value.error().type().empty()) {
                        return value;
                    }

                    if (this->index < this->tokens.size() && this->tokens[this->index].type() == TokenType::RIGHT_PAREN) {
                        const Position end = this->tokens[this->index].end();
                        this->advance();
                        value.result()->adjust_position(start, end);
                        return Result<std::shared_ptr<Expression>>(value.result(), value.error());
                    }

                    if (this->index < this->tokens.size()) {
                        return Result<std::shared_ptr<Expression>>(nullptr, Error(this->tokens[this->index].start(), this->tokens[this->index].end(), "Syntax Error", "expected ')', got '" + this->tokens[this->index].value() + "'"));
                    }

                    return Result<std::shared_ptr<Expression>>(nullptr, Error(this->tokens[0].start(), this->tokens[0].end(), "Syntax Error", "expected ')'"));
                } default:
                    return Result<std::shared_ptr<Expression>>(nullptr, Error(this->tokens[this->index].start(), this->tokens[this->index].end(), "Syntax Error", "invalid syntax"));
            }
        }
        
        return Result<std::shared_ptr<Expression>>(nullptr, Error(this->tokens[0].start(), this->tokens[0].start(), "Syntax Error", "invalid syntax"));
    }

    const Result<std::shared_ptr<Type>> Parser::type() {
        return this->primary_type();
    }

    const Result<std::shared_ptr<Type>> Parser::primary_type() {
        if (this->index >= this->tokens.size()) {
            return Result<std::shared_ptr<Type>>(nullptr, Error(this->tokens[0].start(), this->tokens[0].start(), "Syntax Error", "expected a type name"));
        }

        if (this->tokens[this->index].type() == TokenType::IDENTIFIER) {
            const Position start = this->tokens[this->index].start();
            const Position end = this->tokens[this->index].end();
            const std::string type_name = this->tokens[this->index].value();
            this->advance();
            return Result<std::shared_ptr<Type>>(std::make_shared<IdentifierType>(start, end, type_name), Error(this->tokens[0].start(), this->tokens[0].start(), "", ""));
        }
        
        return Result<std::shared_ptr<Type>>(nullptr, Error(this->tokens[this->index].start(), this->tokens[this->index].end(), "Syntax Error", "expected a type name, got '" + this->tokens[this->index].value() + "'"));
    }

    const Result<std::shared_ptr<Statement>> Parser::let() {
        const Position start = this->tokens[this->index].start();
        this->advance();
        if (this->index >= this->tokens.size()) {
            return Result<std::shared_ptr<Statement>>(nullptr, Error(this->tokens[0].start(), this->tokens[0].end(), "Syntax Error", "expected a variable name"));
        }

        if (this->tokens[this->index].type() != TokenType::IDENTIFIER) {
            return Result<std::shared_ptr<Statement>>(nullptr, Error(this->tokens[this->index].start(), this->tokens[this->index].end(), "Syntax Error", "expected a variable name, got '" + this->tokens[this->index].value() + "'"));
        }

        const std::string var_name = this->tokens[this->index].value();
        this->advance();
        if (this->index >= this->tokens.size()) {
            return Result<std::shared_ptr<Statement>>(nullptr, Error(this->tokens[0].start(), this->tokens[0].end(), "Syntax Error", "expected ':'"));
        }

        if (this->tokens[this->index].type() != TokenType::COLON) {
            return Result<std::shared_ptr<Statement>>(nullptr, Error(this->tokens[this->index].start(), this->tokens[this->index].end(), "Syntax Error", "expected ':', got '" + this->tokens[this->index].value() + "'"));
        }

        this->advance();
        const Result<std::shared_ptr<Type>> type = this->type();
        if (!type.error().type().empty()) {
            return Result<std::shared_ptr<Statement>>(nullptr, type.error());
        }

        if (this->index >= this->tokens.size()) {
            return Result<std::shared_ptr<Statement>>(nullptr, Error(this->tokens[0].start(), this->tokens[0].end(), "Syntax Error", "expected ';', '=', or a condition for the variable"));
        }

        switch (this->tokens[this->index].type()) {
            case TokenType::SEMICOLON:
                return Result<std::shared_ptr<Statement>>(std::make_shared<NormalVariableDeclaration>(start, type.result()->end(), var_name, type.result(), nullptr), type.error());
            case TokenType::EQUALS: {
                this->advance();
                const Result<std::shared_ptr<Expression>> value = this->expression();
                if (!value.error().type().empty()) {
                    return Result<std::shared_ptr<Statement>>(nullptr, value.error());
                }

                return Result<std::shared_ptr<Statement>>(std::make_shared<NormalVariableDeclaration>(start, value.result()->end(), var_name, type.result(), value.result()), type.error());
            } case TokenType::WHERE: {
                this->advance();
                const Result<std::shared_ptr<Expression>> condition = this->expression();
                if (!condition.error().type().empty()) {
                    return Result<std::shared_ptr<Statement>>(nullptr, condition.error());
                }

                if (this->index >= this->tokens.size()) {
                    return Result<std::shared_ptr<Statement>>(nullptr, Error(this->tokens[0].start(), this->tokens[0].end(), "Syntax Error", "expected ';' or '='"));
                }

                switch (this->tokens[this->index].type()) {
                    case TokenType::SEMICOLON:
                        return Result<std::shared_ptr<Statement>>(std::make_shared<VariableDeclarationWithExpressionCondition>(start, type.result()->end(), var_name, type.result(), condition.result(), nullptr), type.error());
                    case TokenType::EQUALS: {
                        this->advance();
                        const Result<std::shared_ptr<Expression>> value = this->expression();
                        if (!value.error().type().empty()) {
                            return Result<std::shared_ptr<Statement>>(nullptr, value.error());
                        }

                        return Result<std::shared_ptr<Statement>>(std::make_shared<VariableDeclarationWithExpressionCondition>(start, value.result()->end(), var_name, type.result(), condition.result(), value.result()), type.error());
                    } default:
                        return Result<std::shared_ptr<Statement>>(nullptr, Error(this->tokens[this->index].start(), this->tokens[this->index].end(), "Syntax Error", "expected ';' or '='"));
                }
            } default:
                return Result<std::shared_ptr<Statement>>(nullptr, Error(this->tokens[this->index].start(), this->tokens[this->index].end(), "Syntax Error", "expected ';', '=', or 'where', got '" + this->tokens[this->index].value() + "'"));
        }
    }

    const Result<std::shared_ptr<Statement>> Parser::block() {
        const Position start = this->tokens[this->index].start();
        this->advance();
        std::vector<std::shared_ptr<Statement>> body = {};
        while (this->index < this->tokens.size() && this->tokens[this->index].type() != TokenType::RIGHT_BRACE && this->tokens[this->index].type() != TokenType::END_OF_FILE) {
            while (this->index < this->tokens.size() && this->tokens[this->index].type() == TokenType::SEMICOLON) {
                this->advance();
            }

            if (this->index >= this->tokens.size() || this->tokens[this->index].type() == TokenType::END_OF_FILE || this->tokens[this->index].type() == TokenType::RIGHT_BRACE) {
                break;
            }

            const Result<std::shared_ptr<Statement>> stmt = this->statement();
            if (!stmt.error().type().empty()) {
                return Result<std::shared_ptr<Statement>>(nullptr, stmt.error());
            }

            body.push_back(stmt.result());
        }

        if (this->index < this->tokens.size() && this->tokens[this->index].type() == TokenType::RIGHT_BRACE) {
            const Position end = this->tokens[this->index].end();
            this->advance();
            return Result<std::shared_ptr<Statement>>(std::make_shared<BlockStatement>(start, end, body), Error(this->tokens[0].start(), this->tokens[0].start(), "", ""));
        }

        if (this->index < this->tokens.size()) {
            return Result<std::shared_ptr<Statement>>(nullptr, Error(this->tokens[this->index].start(), this->tokens[this->index].end(), "Syntax Error", "missing '}'"));
        }

        return Result<std::shared_ptr<Statement>>(nullptr, Error(this->tokens[0].start(), this->tokens[0].start(), "Syntax Error", "missing '}'"));
    }

    const Result<std::shared_ptr<Statement>> Parser::if_statement() {
        const Position start = this->tokens[this->index].start();
        this->advance();

        const Result<std::shared_ptr<Expression>> condition = this->expression();
        if (!condition.error().type().empty()) {
            return Result<std::shared_ptr<Statement>>(nullptr, condition.error());
        }

        const Result<std::shared_ptr<Statement>> body = this->statement();
        if (!body.error().type().empty()) {
            return body;
        }

        const bool need_wrapping = body.result()->type() != NodeType::BLOCK_STATEMENT;
        const std::vector<std::shared_ptr<Statement>> body_vector = {body.result()};
        if (this->index >= this->tokens.size()) {
            return Result<std::shared_ptr<Statement>>(std::make_shared<IfElseStatement>(start, body.result()->end(), condition.result(), (need_wrapping ? std::make_shared<BlockStatement>(body.result()->start(), body.result()->end(), body_vector) : body.result()), nullptr), condition.error());
        }

        if (this->tokens[this->index].type() != TokenType::ELSE) {
            return Result<std::shared_ptr<Statement>>(std::make_shared<IfElseStatement>(start, body.result()->end(), condition.result(), (need_wrapping ? std::make_shared<BlockStatement>(body.result()->start(), body.result()->end(), body_vector) : body.result()), nullptr), condition.error());
        }

        this->advance();
        const Result<std::shared_ptr<Statement>> else_body = this->statement();
        if (!else_body.error().type().empty()) {
            return else_body;
        }

        const bool need_else_wrapping = else_body.result()->type() != NodeType::BLOCK_STATEMENT;
        const std::vector<std::shared_ptr<Statement>> else_body_vector = {else_body.result()};
        return Result<std::shared_ptr<Statement>>(std::make_shared<IfElseStatement>(start, else_body.result()->end(), condition.result(), (need_wrapping ? std::make_shared<BlockStatement>(body.result()->start(), body.result()->end(), body_vector) : body.result()), (need_else_wrapping ? std::make_shared<BlockStatement>(else_body.result()->start(), else_body.result()->end(), else_body_vector) : else_body.result())), condition.error());
    }

    const Result<std::shared_ptr<Statement>> Parser::while_statement() {
        const Position start = this->tokens[this->index].start();
        this->advance();

        const Result<std::shared_ptr<Expression>> condition = this->expression();
        if (!condition.error().type().empty()) {
            return Result<std::shared_ptr<Statement>>(nullptr, condition.error());
        }

        const Result<std::shared_ptr<Statement>> body = this->statement();
        if (!body.error().type().empty()) {
            return body;
        }

        const bool need_wrapping = body.result()->type() != NodeType::BLOCK_STATEMENT;
        const std::vector<std::shared_ptr<Statement>> body_vector = {body.result()};
        return Result<std::shared_ptr<Statement>>(std::make_shared<WhileStatement>(start, body.result()->end(), condition.result(), (need_wrapping ? std::make_shared<BlockStatement>(body.result()->start(), body.result()->end(), body_vector) : body.result())), condition.error());
    }

    const Result<std::shared_ptr<Statement>> Parser::break_statement() {
        const Position start = this->tokens[this->index].start();
        const Position end = this->tokens[this->index].end();
        this->advance();
        return Result<std::shared_ptr<Statement>>(std::make_shared<BreakStatement>(start, end), Error(start, start, "", ""));
    }

    const Result<std::shared_ptr<Statement>> Parser::continue_statement() {
        const Position start = this->tokens[this->index].start();
        const Position end = this->tokens[this->index].end();
        this->advance();
        return Result<std::shared_ptr<Statement>>(std::make_shared<ContinueStatement>(start, end), Error(start, start, "", ""));
    }

    const Result<std::shared_ptr<Statement>> Parser::forever() {
        const Position start = this->tokens[this->index].start();
        this->advance();

        const Result<std::shared_ptr<Statement>> body = this->statement();
        if (!body.error().type().empty()) {
            return body;
        }

        const bool need_wrapping = body.result()->type() != NodeType::BLOCK_STATEMENT;
        const std::vector<std::shared_ptr<Statement>> body_vector = {body.result()};
        return Result<std::shared_ptr<Statement>>(std::make_shared<ForeverStatement>(start, body.result()->end(), (need_wrapping ? std::make_shared<BlockStatement>(body.result()->start(), body.result()->end(), body_vector) : body.result())), body.error());
    }

    const Result<std::shared_ptr<Statement>> Parser::assignment(const std::shared_ptr<Expression> &assigner) {
        this->advance();
        const Result<std::shared_ptr<Expression>> assignee = this->expression();
        if (!assignee.error().type().empty()) {
            return Result<std::shared_ptr<Statement>>(nullptr, assignee.error());
        }

        if (assigner->type() != NodeType::IDENTIFIER_EXPRESSION) {
            return Result<std::shared_ptr<Statement>>(nullptr, Error(assigner->start(), assigner->end(), "Syntax Error", "expected a variable name"));
        }

        return Result<std::shared_ptr<Statement>>(std::make_shared<AssignmentStatement>(assigner->start(), assignee.result()->end(), assigner, assignee.result()), assignee.error());
    }
}
