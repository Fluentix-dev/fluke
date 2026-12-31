#pragma once
#include "../parser/statements.hpp"
#include "../parser/nodes.hpp"
#include "../errors/results.hpp"
#include "../constant_folder/compiled_time_statements.hpp"
#include "../parser/expressions.hpp"
#include "compiled_time_nodes.hpp"
#include "compiled_time_expressions.hpp"
#include <memory>
namespace fluke {
    struct ConstantFolder {
    public:
        ConstantFolder(const std::shared_ptr<BlockStatement> &ast);
        const Result<std::shared_ptr<CompiledTimeBlockStatement>> fold() const;
    private:
        std::shared_ptr<BlockStatement> ast;
        const Result<std::shared_ptr<CompiledTimeBlockStatement>> convert_tree() const;
        Result<std::shared_ptr<CompiledTimeNode>> convert_statement(const std::shared_ptr<Statement> &stmt) const;
        const Result<std::shared_ptr<CompiledTimeExpression>> convert_expression(const std::shared_ptr<Expression> &expr) const;
        Result<std::shared_ptr<CompiledTimeBlockStatement>> convert_block(const std::shared_ptr<BlockStatement> &block) const;
        const Result<std::shared_ptr<CompiledTimeExpression>> convert_binary(const std::shared_ptr<BinaryExpression> &binary) const;
        const Result<std::shared_ptr<CompiledTimeExpression>> convert_unary(const std::shared_ptr<UnaryExpression> &unary) const;
        const Result<std::shared_ptr<CompiledTimeExpression>> convert_int(const std::shared_ptr<IntExpression> &int_) const;
        const Result<std::shared_ptr<CompiledTimeExpression>> convert_float(const std::shared_ptr<FloatExpression> &float_) const;
        const Result<std::shared_ptr<CompiledTimeExpression>> convert_boolean(const std::shared_ptr<BooleanExpression> &boolean) const;
        const Result<std::shared_ptr<CompiledTimeExpression>> convert_identifier(const std::shared_ptr<IdentifierExpression> &identifier) const;

        Result<std::shared_ptr<CompiledTimeNode>> process_statement(std::shared_ptr<CompiledTimeNode> &stmt) const;
        const Result<std::shared_ptr<CompiledTimeExpression>> process_expression(const std::shared_ptr<CompiledTimeExpression> &expr) const;
        Result<std::shared_ptr<CompiledTimeBlockStatement>> process_block(std::shared_ptr<CompiledTimeBlockStatement> &block) const;
        const Result<std::shared_ptr<CompiledTimeExpression>> process_binary(const std::shared_ptr<CompiledTimeBinaryExpression> &binary) const;
        const Result<std::shared_ptr<CompiledTimeExpression>> process_unary(const std::shared_ptr<CompiledTimeUnaryExpression> &unary) const;
        const Result<std::shared_ptr<CompiledTimeExpression>> process_int(const std::shared_ptr<CompiledTimeIntExpression> &int_) const;
        const Result<std::shared_ptr<CompiledTimeExpression>> process_float(const std::shared_ptr<CompiledTimeFloatExpression> &float_) const;
        const Result<std::shared_ptr<CompiledTimeExpression>> process_boolean(const std::shared_ptr<CompiledTimeBooleanExpression> &boolean) const;
        const Result<std::shared_ptr<CompiledTimeExpression>> process_identifier(const std::shared_ptr<CompiledTimeIdentifierExpression> &identifier) const;

        bool is_number_type(const std::shared_ptr<CompiledTimeExpression> &expr) const;
        int32_t to_int(const std::shared_ptr<CompiledTimeExpression> &expr) const;
        std::float32_t to_float(const std::shared_ptr<CompiledTimeExpression> &expr) const;
    };
}
