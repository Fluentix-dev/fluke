#pragma once
#include "compiled_time_nodes.hpp"
#include <cstdint>
#include <memory>
#include <string>
#include <stdfloat>
namespace fluke {
    struct CompiledTimeBinaryExpression : public CompiledTimeExpression {
    public:
        CompiledTimeBinaryExpression(const Position &start, const Position &end, const std::shared_ptr<CompiledTimeExpression> &lhs, const std::string &op, const std::shared_ptr<CompiledTimeExpression> &rhs);
        const std::shared_ptr<CompiledTimeExpression>& lhs() const;
        const std::string& op() const;
        const std::shared_ptr<CompiledTimeExpression>& rhs() const;
    private:
        std::shared_ptr<CompiledTimeExpression> lhs_;
        std::string op_;
        std::shared_ptr<CompiledTimeExpression> rhs_;
    };

    struct CompiledTimeUnaryExpression : public CompiledTimeExpression {
    public:
        CompiledTimeUnaryExpression(const Position &start, const Position &end, const std::string &op, const std::shared_ptr<CompiledTimeExpression> &value);
        const std::string& op() const;
        const std::shared_ptr<CompiledTimeExpression>& value() const;
    private:
        std::string op_;
        std::shared_ptr<CompiledTimeExpression> value_;
    };

    struct CompiledTimeIntExpression : public CompiledTimeExpression {
    public:
        CompiledTimeIntExpression(const Position &start, const Position &end, const int32_t value);
        int32_t value() const;
    private:
        int32_t value_;
    };

    struct CompiledTimeFloatExpression : public CompiledTimeExpression {
    public:
        CompiledTimeFloatExpression(const Position &start, const Position &end, const std::float32_t value);
        std::float32_t value() const;
    private:
        std::float32_t value_;
    };

    struct CompiledTimeBooleanExpression : public CompiledTimeExpression {
    public:
        CompiledTimeBooleanExpression(const Position &start, const Position &end, const bool value);
        bool value() const;
    private:
        bool value_;
    };

    struct CompiledTimeIdentifierExpression : public CompiledTimeExpression {
    public:
        CompiledTimeIdentifierExpression(const Position &start, const Position &end, const std::string &symbol);
        const std::string& symbol() const;
    private:
        std::string symbol_;
    };
}
