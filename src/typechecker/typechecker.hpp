#pragma once
#include "../parser/statements.hpp"
#include "../errors/errors.hpp"
#include "../parser/expressions.hpp"
#include "../errors/results.hpp"
#include "../parser/types.hpp"
#include "../errors/warnings.hpp"
#include <memory>
#include <unordered_map>
#include <string>

namespace fluke {
    struct TypecheckerScope;
    struct ExpressionTypechecker {
    public:
        ExpressionTypechecker();
        const Result<std::string> get_type(const std::shared_ptr<Expression> &expr, TypecheckerScope &scope) const;
        bool same_type(const std::string &type, const std::shared_ptr<Type> &expected) const;
        bool same_type(const std::string &type, const std::string &expected) const;
    private:
        std::unordered_map<std::string, std::unordered_map<std::string, std::unordered_map<std::string, std::string>>> operation_map;
    };

    struct TypecheckerScope {
    public:
        TypecheckerScope(const std::shared_ptr<TypecheckerScope> &parent);
        const Error declare(const std::shared_ptr<Statement> &stmt, const ExpressionTypechecker &expression_typechecker);
        const Error assign(const std::shared_ptr<AssignmentStatement> &expr, const ExpressionTypechecker &expression_typechecker);
        const Result<std::string> get_value(const std::shared_ptr<IdentifierExpression> &expr);
        const std::shared_ptr<Statement> get_unused_variable() const;
        void remove_unused_variable(const std::string &var_name);
    private:
        std::unordered_map<std::string, std::string> type_map;
        std::unordered_map<std::string, std::shared_ptr<Statement>> unused_variables;
        std::shared_ptr<TypecheckerScope> parent;
    };

    struct Typechecker {
    public:
        Typechecker(const std::shared_ptr<BlockStatement> &ast);
        const Error typecheck();
        const std::vector<Warning>& warnings() const;
    private:
        std::shared_ptr<BlockStatement> ast;
        std::vector<Warning> warnings_;
        const Error typecheck_(const std::shared_ptr<Statement> &stmt, std::shared_ptr<TypecheckerScope> &scope, const ExpressionTypechecker &expression_typechecker, const bool in_loop);
    };
}
