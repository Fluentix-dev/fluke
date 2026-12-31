#pragma once
#include "nodes.hpp"
#include "types.hpp"
#include <vector>
#include <memory>
#include <string>
namespace fluke {
    struct BlockStatement : public Statement {
    public:
        BlockStatement(const Position &start, const Position &end, const std::vector<std::shared_ptr<Statement>> &body);
        const std::vector<std::shared_ptr<Statement>>& body() const;
        void truncate_to_end(const size_t start_idx);
        void remove_all_unused_variables(const std::string &var_name);
    private:
        std::vector<std::shared_ptr<Statement>> body_;
    };

    struct NormalVariableDeclaration : public Statement {
    public:
        NormalVariableDeclaration(const Position &start, const Position &end, const std::string &var_name, const std::shared_ptr<Type> &var_type, const std::shared_ptr<Expression> &value);
        const std::string& var_name() const;
        const std::shared_ptr<Type>& var_type() const;
        const std::shared_ptr<Expression>& value() const;
    private:
        std::string var_name_;
        std::shared_ptr<Type> var_type_;
        std::shared_ptr<Expression> value_;
    };

    struct VariableDeclarationWithExpressionCondition : public Statement {
    public:
        VariableDeclarationWithExpressionCondition(const Position &start, const Position &end, const std::string &var_name, const std::shared_ptr<Type> &var_type, const std::shared_ptr<Expression> &condition, const std::shared_ptr<Expression> &value);
        const std::string& var_name() const;
        const std::shared_ptr<Type>& var_type() const;
        const std::shared_ptr<Expression>& condition() const;
        const std::shared_ptr<Expression>& value() const;
    private:
        std::string var_name_;
        std::shared_ptr<Type> var_type_;
        std::shared_ptr<Expression> condition_;
        std::shared_ptr<Expression> value_;
    };

    struct IfElseStatement : public Statement {
    public:
        IfElseStatement(const Position &start, const Position &end, const std::shared_ptr<Expression> &condition, const std::shared_ptr<Statement> &body, const std::shared_ptr<Statement> &else_body);
        const std::shared_ptr<Expression>& condition() const;
        const std::shared_ptr<Statement>& body() const;
        const std::shared_ptr<Statement>& else_body() const;
    private:
        std::shared_ptr<Expression> condition_;
        std::shared_ptr<Statement> body_;
        std::shared_ptr<Statement> else_body_;
    };

    struct WhileStatement : public Statement {
    public:
        WhileStatement(const Position &start, const Position &end, const std::shared_ptr<Expression> &condition, const std::shared_ptr<Statement> &body);
        const std::shared_ptr<Expression>& condition() const;
        const std::shared_ptr<Statement>& body() const;
    private:
        std::shared_ptr<Expression> condition_;
        std::shared_ptr<Statement> body_;
    };

    struct BreakStatement : public Statement {
        BreakStatement(const Position &start, const Position &end); 
    };

    struct ContinueStatement : public Statement {
        ContinueStatement(const Position &start, const Position &end);
    };

    struct ForeverStatement : public Statement {
    public:
        ForeverStatement(const Position &start, const Position &end, const std::shared_ptr<Statement> &body);
        const std::shared_ptr<Statement>& body() const;
    private:
        const std::shared_ptr<Statement>& body_;
    };

    struct AssignmentStatement : public Statement {
    public:
        AssignmentStatement(const Position &start, const Position &end, const std::shared_ptr<Expression> &assigner, const std::shared_ptr<Expression> &assignee);
        const std::shared_ptr<Expression>& assigner() const;
        const std::shared_ptr<Expression>& assignee() const;
    private:
        std::shared_ptr<Expression> assigner_;
        std::shared_ptr<Expression> assignee_;
    };
}
