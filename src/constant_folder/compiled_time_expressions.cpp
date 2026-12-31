#include "compiled_time_expressions.hpp"
#include "compiled_time_nodes.hpp"
#include <memory>
namespace fluke {
    CompiledTimeBinaryExpression::CompiledTimeBinaryExpression(const Position &start, const Position &end, const std::shared_ptr<CompiledTimeExpression> &lhs, const std::string &op, const std::shared_ptr<CompiledTimeExpression> &rhs) : CompiledTimeExpression(start, end, CompiledTimeNodeType::BINARY_EXPRESSION), lhs_(lhs), op_(op), rhs_(rhs) {}
    const std::shared_ptr<CompiledTimeExpression>& CompiledTimeBinaryExpression::lhs() const {
        return this->lhs_;
    }

    const std::string& CompiledTimeBinaryExpression::op() const {
        return this->op_;
    }

    const std::shared_ptr<CompiledTimeExpression>& CompiledTimeBinaryExpression::rhs() const {
        return this->rhs_;
    }

    CompiledTimeUnaryExpression::CompiledTimeUnaryExpression(const Position &start, const Position &end, const std::string &op, const std::shared_ptr<CompiledTimeExpression> &value) : CompiledTimeExpression(start, end, CompiledTimeNodeType::UNARY_EXPRESSION), op_(op), value_(value) {}
    const std::string& CompiledTimeUnaryExpression::op() const {
        return this->op_;
    }

    const std::shared_ptr<CompiledTimeExpression>& CompiledTimeUnaryExpression::value() const {
        return this->value_;
    }

    CompiledTimeIntExpression::CompiledTimeIntExpression(const Position &start, const Position &end, const int32_t value) : CompiledTimeExpression(start, end, CompiledTimeNodeType::INT), value_(value) {}
    int32_t CompiledTimeIntExpression::value() const {
        return this->value_;
    }

    CompiledTimeFloatExpression::CompiledTimeFloatExpression(const Position &start, const Position &end, const std::float32_t value) : CompiledTimeExpression(start, end, CompiledTimeNodeType::FLOAT), value_(value) {}
    std::float32_t CompiledTimeFloatExpression::value() const {
        return this->value_;
    }

    CompiledTimeBooleanExpression::CompiledTimeBooleanExpression(const Position &start, const Position &end, const bool value) : CompiledTimeExpression(start, end, CompiledTimeNodeType::BOOLEAN), value_(value) {}
    bool CompiledTimeBooleanExpression::value() const {
        return this->value_;
    }

    CompiledTimeIdentifierExpression::CompiledTimeIdentifierExpression(const Position &start, const Position &end, const std::string &symbol) : CompiledTimeExpression(start, end, CompiledTimeNodeType::IDENTIFIER), symbol_(symbol) {}
    const std::string& CompiledTimeIdentifierExpression::symbol() const {
        return this->symbol_;
    }
}
