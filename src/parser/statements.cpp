#include "statements.hpp"
#include "expressions.hpp"
#include "nodes.hpp"
#include "types.hpp"
#include <vector>
#include <memory>
#include <string>
namespace fluke {
    BlockStatement::BlockStatement(const Position &start, const Position &end, const std::vector<std::shared_ptr<Statement>> &body) : Statement(start, end, NodeType::BLOCK_STATEMENT), body_(body) {}
    const std::vector<std::shared_ptr<Statement>>& BlockStatement::body() const {
        return this->body_;
    }

    void BlockStatement::truncate_to_end(const size_t start_idx) {
        while (this->body_.size() > start_idx) {
            this->body_.pop_back();
        }
    }

    void BlockStatement::remove_all_unused_variables(const std::string &var_name) {
        for (auto it = this->body_.begin(); it != this->body_.end();) {
            switch ((*it)->type()) {
                case NodeType::NORMAL_VARIABLE_DECLARATION_STATEMENT: {
                    std::shared_ptr<NormalVariableDeclaration> normal_variable_declaration = std::static_pointer_cast<NormalVariableDeclaration>(*it);
                    if (normal_variable_declaration->var_name() == var_name) {
                        it = this->body_.erase(it);
                    } else {
                        it++;
                    }
                    
                    break;
                } case NodeType::VARIABLE_DECLARATION_WITH_EXPRESSION_CONDITION_STATEMENT: {
                    std::shared_ptr<VariableDeclarationWithExpressionCondition> variable_declaration_with_expression_condition = std::static_pointer_cast<VariableDeclarationWithExpressionCondition>(*it);
                    if (variable_declaration_with_expression_condition->var_name() == var_name) {
                        it = this->body_.erase(it);
                    } else {
                        it++;
                    }

                    break;
                } case NodeType::ASSIGNMENT_STATEMENT: {
                    std::shared_ptr<AssignmentStatement> assignment = std::static_pointer_cast<AssignmentStatement>(*it);
                    if (assignment->assigner()->type() == NodeType::IDENTIFIER_EXPRESSION) {
                        std::shared_ptr<IdentifierExpression> identifier = std::static_pointer_cast<IdentifierExpression>(assignment->assigner());
                        if (identifier->symbol() == var_name) {
                            it = this->body_.erase(it);
                        } else {
                            it++;
                        }
                    } else {
                        it++;
                    }

                    break;
                } default:
                    it++;
            }
        }
    }

    NormalVariableDeclaration::NormalVariableDeclaration(const Position &start, const Position &end, const std::string &var_name, const std::shared_ptr<Type> &var_type, const std::shared_ptr<Expression> &value) : Statement(start, end, NodeType::NORMAL_VARIABLE_DECLARATION_STATEMENT), var_name_(var_name), var_type_(var_type), value_(value) {}
    const std::string& NormalVariableDeclaration::var_name() const {
        return this->var_name_;
    }

    const std::shared_ptr<Type>& NormalVariableDeclaration::var_type() const {
        return this->var_type_;
    }

    const std::shared_ptr<Expression>& NormalVariableDeclaration::value() const {
        return this->value_;
    }

    VariableDeclarationWithExpressionCondition::VariableDeclarationWithExpressionCondition(const Position &start, const Position &end, const std::string &var_name, const std::shared_ptr<Type> &var_type, const std::shared_ptr<Expression> &condition, const std::shared_ptr<Expression> &value) : Statement(start, end, NodeType::VARIABLE_DECLARATION_WITH_EXPRESSION_CONDITION_STATEMENT), var_name_(var_name), var_type_(var_type), condition_(condition), value_(value) {}
    const std::string& VariableDeclarationWithExpressionCondition::var_name() const {
        return this->var_name_;
    }

    const std::shared_ptr<Type>& VariableDeclarationWithExpressionCondition::var_type() const {
        return this->var_type_;
    }

    const std::shared_ptr<Expression>& VariableDeclarationWithExpressionCondition::condition() const {
        return this->condition_;
    }

    const std::shared_ptr<Expression>& VariableDeclarationWithExpressionCondition::value() const {
        return this->value_;
    }

    IfElseStatement::IfElseStatement(const Position &start, const Position &end, const std::shared_ptr<Expression> &condition, const std::shared_ptr<Statement> &body, const std::shared_ptr<Statement> &else_body) : Statement(start, end, NodeType::IF_ELSE_STATEMENT), condition_(condition), body_(body), else_body_(else_body) {}
    const std::shared_ptr<Expression>& IfElseStatement::condition() const {
        return this->condition_;
    }

    const std::shared_ptr<Statement>& IfElseStatement::body() const {
        return this->body_;
    }

    const std::shared_ptr<Statement>& IfElseStatement::else_body() const {
        return this->else_body_;
    }

    WhileStatement::WhileStatement(const Position &start, const Position &end, const std::shared_ptr<Expression> &condition, const std::shared_ptr<Statement> &body) : Statement(start, end, NodeType::WHILE_STATEMENT), condition_(condition), body_(body) {}
    const std::shared_ptr<Expression>& WhileStatement::condition() const {
        return this->condition_;
    }

    const std::shared_ptr<Statement>& WhileStatement::body() const {
        return this-> body_;
    }

    BreakStatement::BreakStatement(const Position &start, const Position &end) : Statement(start, end, NodeType::BREAK_STATEMENT) {}
    ContinueStatement::ContinueStatement(const Position &start, const Position &end) : Statement(start, end, NodeType::CONTINUE_STATEMENT) {}
    ForeverStatement::ForeverStatement(const Position &start, const Position &end, const std::shared_ptr<Statement> &body) : Statement(start, end, NodeType::FOREVER_STATEMENT), body_(body) {}
    const std::shared_ptr<Statement>& ForeverStatement::body() const {
        return this->body_;
    }

    AssignmentStatement::AssignmentStatement(const Position &start, const Position &end, const std::shared_ptr<Expression> &assigner, const std::shared_ptr<Expression> &assignee) : Statement(start, end, NodeType::ASSIGNMENT_STATEMENT), assigner_(assigner), assignee_(assignee) {}
    const std::shared_ptr<Expression>& AssignmentStatement::assigner() const {
        return this->assigner_;
    }

    const std::shared_ptr<Expression>& AssignmentStatement::assignee() const {
        return this->assignee_;
    }
}

