#pragma once
#include "../positions/positions.hpp"
namespace fluke {
    enum struct CompiledTimeNodeType {
        BLOCK_STATEMENT,
        BINARY_EXPRESSION,
        UNARY_EXPRESSION,
        INT,
        FLOAT,
        BOOLEAN,
        IDENTIFIER
    };

    struct CompiledTimeNode {
    public:
        CompiledTimeNode(const Position &start, const Position &end, const CompiledTimeNodeType type);
        virtual ~CompiledTimeNode() = default;
        const Position& start() const;
        const Position& end() const;
        CompiledTimeNodeType type() const;
    private:
        Position start_;
        Position end_;
        CompiledTimeNodeType type_;
    };

    struct CompiledTimeExpression : public CompiledTimeNode {
        CompiledTimeExpression(const Position &start, const Position &end, const CompiledTimeNodeType type);
    };
}
