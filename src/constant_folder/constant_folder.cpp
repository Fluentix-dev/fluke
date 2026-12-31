#include "constant_folder.hpp"
#include "../parser/statements.hpp"
#include "../parser/nodes.hpp"
#include "../errors/results.hpp"
#include "../errors/errors.hpp"
#include "compiled_time_expressions.hpp"
#include "../parser/expressions.hpp"
#include <memory>
#include <string>
namespace fluke {
    ConstantFolder::ConstantFolder(const std::shared_ptr<BlockStatement> &ast) : ast(ast) {}
    const Result<std::shared_ptr<CompiledTimeBlockStatement>> ConstantFolder::fold() const {
        const Result<std::shared_ptr<CompiledTimeBlockStatement>> converted_tree = this->convert_tree();
        if (!converted_tree.error().type().empty()) {
            return converted_tree;
        }

        std::shared_ptr<CompiledTimeBlockStatement> tree = converted_tree.result();
        return this->process_block(tree);
    }

    const Result<std::shared_ptr<CompiledTimeBlockStatement>> ConstantFolder::convert_tree() const {
        return this->convert_block(this->ast);
    }

    Result<std::shared_ptr<CompiledTimeNode>> ConstantFolder::convert_statement(const std::shared_ptr<Statement> &stmt) const {
        switch (stmt->type()) {
            case NodeType::BLOCK_STATEMENT: {
                const Result<std::shared_ptr<CompiledTimeBlockStatement>> block = this->convert_block(std::static_pointer_cast<BlockStatement>(stmt));
                return Result<std::shared_ptr<CompiledTimeNode>>(block.result(), block.error());
            } default: {
                const std::shared_ptr<Expression> expr = std::dynamic_pointer_cast<Expression>(stmt);
                if (expr) {
                    const Result<std::shared_ptr<CompiledTimeExpression>> expression = this->convert_expression(expr);
                    return Result<std::shared_ptr<CompiledTimeNode>>(expression.result(), expression.error());
                } else {
                    return Result<std::shared_ptr<CompiledTimeNode>>(nullptr, Error(stmt->start(), stmt->end(), "Constant Folder Error", "it broke: '" + std::to_string(static_cast<int>(stmt->type())) + "'"));
                }
            }
        }
    }

    const Result<std::shared_ptr<CompiledTimeExpression>> ConstantFolder::convert_expression(const std::shared_ptr<Expression> &expr) const {
        switch (expr->type()) {
            case NodeType::BINARY_EXPRESSION:
                return this->convert_binary(std::static_pointer_cast<BinaryExpression>(expr));
            case NodeType::UNARY_EXPRESSION:
                return this->convert_unary(std::static_pointer_cast<UnaryExpression>(expr));
            case NodeType::INT_EXPRESSION:
                return this->convert_int(std::static_pointer_cast<IntExpression>(expr));
            case NodeType::FLOAT_EXPRESSION:
                return this->convert_float(std::static_pointer_cast<FloatExpression>(expr));
            case NodeType::BOOLEAN_EXPRESSION:
                return this->convert_boolean(std::static_pointer_cast<BooleanExpression>(expr));
            case NodeType::IDENTIFIER_EXPRESSION:
                return this->convert_identifier(std::static_pointer_cast<IdentifierExpression>(expr));
            default:
                return Result<std::shared_ptr<CompiledTimeExpression>>(nullptr, Error(expr->start(), expr->end(), "Constant Folder Error", "some invalid expression bs: '" + std::to_string(static_cast<int>(expr->type())) + "'"));        
        }
    }

    Result<std::shared_ptr<CompiledTimeBlockStatement>> ConstantFolder::convert_block(const std::shared_ptr<BlockStatement> &block) const {
        std::vector<std::shared_ptr<CompiledTimeNode>> body = {};
        for (const std::shared_ptr<Statement> &node : block->body()) {
            const Result<std::shared_ptr<CompiledTimeNode>> stmt = this->convert_statement(node);
            if (!stmt.error().type().empty()) {
                return Result<std::shared_ptr<CompiledTimeBlockStatement>>(nullptr, stmt.error());
            }

            body.push_back(stmt.result());
        }

        return Result<std::shared_ptr<CompiledTimeBlockStatement>>(std::make_shared<CompiledTimeBlockStatement>(block->start(), block->end(), body), Error(block->start(), block->start(), "", ""));
    }

    const Result<std::shared_ptr<CompiledTimeExpression>> ConstantFolder::convert_binary(const std::shared_ptr<BinaryExpression> &binary) const {
        Result<std::shared_ptr<CompiledTimeExpression>> lhs = this->convert_expression(binary->lhs());
        if (!lhs.error().type().empty()) {
            return lhs;
        }

        Result<std::shared_ptr<CompiledTimeExpression>> rhs = this->convert_expression(binary->rhs());
        if (!rhs.error().type().empty()) {
            return rhs;
        }

        return Result<std::shared_ptr<CompiledTimeExpression>>(std::make_shared<CompiledTimeBinaryExpression>(binary->start(), binary->end(), lhs.result(), binary->op(), rhs.result()), lhs.error());
    }

    const Result<std::shared_ptr<CompiledTimeExpression>> ConstantFolder::convert_unary(const std::shared_ptr<UnaryExpression> &unary) const {
        Result<std::shared_ptr<CompiledTimeExpression>> value = this->convert_expression(unary->value());
        if (!value.error().type().empty()) {
            return value;
        }

        return Result<std::shared_ptr<CompiledTimeExpression>>(std::make_shared<CompiledTimeUnaryExpression>(unary->start(), unary->end(), unary->op(), value.result()), value.error());
    }

    const Result<std::shared_ptr<CompiledTimeExpression>> ConstantFolder::convert_int(const std::shared_ptr<IntExpression> &int_) const {
        std::string actual_value = "";
        bool truncate_zero = true;
        for (const char c : int_->value()) {
            if (c == '0' && truncate_zero) {
                continue;
            } else {
                truncate_zero = false;
                actual_value += c;
            }
        }

        bool can_convert = true;
        if (actual_value.size() > 10) {
            can_convert = false;
        } else if (actual_value.size() == 10) {
            const std::string limit = "2147483647";
            for (size_t i = 0; i < 10; i++) {
                if (actual_value[i] < limit[i]) {
                    can_convert = true;
                    break;
                } else if (actual_value[i] > limit[i]) {
                    can_convert = false;
                    break;
                }
            }
        }

        if (can_convert) {
            int32_t value = 0;
            for (const char c : actual_value) {
                value *= 10;
                value += c - '0';
            }

            return Result<std::shared_ptr<CompiledTimeExpression>>(std::make_shared<CompiledTimeIntExpression>(int_->start(), int_->end(), value), Error(int_->start(), int_->start(), "", ""));
        } else {
            return Result<std::shared_ptr<CompiledTimeExpression>>(nullptr, Error(int_->start(), int_->end(), "Conversion Error", "cannot convert '" + int_->value() + "' to an int32"));
        }
    }

    const Result<std::shared_ptr<CompiledTimeExpression>> ConstantFolder::convert_float(const std::shared_ptr<FloatExpression> &float_) const {
        std::float32_t value = 0.0f32;
        bool is_fractional = false;
        std::float32_t power = 0.1f32;
        for (const char c : float_->value()) {
            if (is_fractional) {
                value += power*(c - '0');
                power /= 10.0f32;
            } else if (c == '.') {
                is_fractional = true;
            } else {
                value *= 10.0f32;
                value += c - '0';
            }
        }

        return Result<std::shared_ptr<CompiledTimeExpression>>(std::make_shared<CompiledTimeFloatExpression>(float_->start(), float_->end(), value), Error(float_->start(), float_->start(), "", ""));
    }

    const Result<std::shared_ptr<CompiledTimeExpression>> ConstantFolder::convert_boolean(const std::shared_ptr<BooleanExpression> &boolean) const {
        return Result<std::shared_ptr<CompiledTimeExpression>>(std::make_shared<CompiledTimeBooleanExpression>(boolean->start(), boolean->end(), boolean->value()), Error(boolean->start(), boolean->start(), "", ""));
    }

    const Result<std::shared_ptr<CompiledTimeExpression>> ConstantFolder::convert_identifier(const std::shared_ptr<IdentifierExpression> &identifier) const {
        return Result<std::shared_ptr<CompiledTimeExpression>>(std::make_shared<CompiledTimeIdentifierExpression>(identifier->start(), identifier->end(), identifier->symbol()), Error(identifier->start(), identifier->start(), "", ""));
    }

    Result<std::shared_ptr<CompiledTimeNode>> ConstantFolder::process_statement(std::shared_ptr<CompiledTimeNode> &stmt) const {
        switch (stmt->type()) {
            case CompiledTimeNodeType::BLOCK_STATEMENT: {
                std::shared_ptr<CompiledTimeBlockStatement> block_stmt = std::static_pointer_cast<CompiledTimeBlockStatement>(stmt);
                Result<std::shared_ptr<CompiledTimeBlockStatement>> block = this->process_block(block_stmt);
                return Result<std::shared_ptr<CompiledTimeNode>>(block.result(), block.error());
            } default: {
                std::shared_ptr<CompiledTimeExpression> expr = std::dynamic_pointer_cast<CompiledTimeExpression>(stmt);
                if (expr) {
                    const Result<std::shared_ptr<CompiledTimeExpression>> res = this->process_expression(expr);
                    return Result<std::shared_ptr<CompiledTimeNode>>(res.result(), res.error());
                } else {
                    return Result<std::shared_ptr<CompiledTimeNode>>(nullptr, Error(stmt->start(), stmt->end(), "Constant Folder Error", "it broke: '" + std::to_string(static_cast<int>(stmt->type())) + "'"));
                }
            }
        }
    }

    const Result<std::shared_ptr<CompiledTimeExpression>> ConstantFolder::process_expression(const std::shared_ptr<CompiledTimeExpression> &expr) const {
        switch (expr->type()) {
            case CompiledTimeNodeType::BINARY_EXPRESSION:
                return this->process_binary(std::static_pointer_cast<CompiledTimeBinaryExpression>(expr));
            case CompiledTimeNodeType::UNARY_EXPRESSION:
                return this->process_unary(std::static_pointer_cast<CompiledTimeUnaryExpression>(expr));
            case CompiledTimeNodeType::INT:
                return this->process_int(std::static_pointer_cast<CompiledTimeIntExpression>(expr));
            case CompiledTimeNodeType::FLOAT:
                return this->process_float(std::static_pointer_cast<CompiledTimeFloatExpression>(expr));
            case CompiledTimeNodeType::BOOLEAN:
                return this->process_boolean(std::static_pointer_cast<CompiledTimeBooleanExpression>(expr));
            case CompiledTimeNodeType::IDENTIFIER:
                return this->process_identifier(std::static_pointer_cast<CompiledTimeIdentifierExpression>(expr));
            default:
                return Result<std::shared_ptr<CompiledTimeExpression>>(nullptr, Error(expr->start(), expr->end(), "Constant Folder Error", "wtf is going on '" + std::to_string(static_cast<int>(expr->type())) + "'"));
        }
    }

    Result<std::shared_ptr<CompiledTimeBlockStatement>> ConstantFolder::process_block(std::shared_ptr<CompiledTimeBlockStatement> &block) const {
        for (auto it = block->body().begin(); it != block->body().end(); it++) {
            const Result<std::shared_ptr<CompiledTimeNode>> stmt = this->process_statement(*it);
            if (!stmt.error().type().empty()) {
                return Result<std::shared_ptr<CompiledTimeBlockStatement>>(nullptr, stmt.error());
            }

            *it = stmt.result();
        }

        return Result<std::shared_ptr<CompiledTimeBlockStatement>>(block, Error(block->start(), block->start(), "", ""));
    }

    const Result<std::shared_ptr<CompiledTimeExpression>> ConstantFolder::process_binary(const std::shared_ptr<CompiledTimeBinaryExpression> &binary) const {
        const Result<std::shared_ptr<CompiledTimeExpression>> lhs = this->process_expression(binary->lhs());
        if (!lhs.error().type().empty()) {
            return lhs;
        }

        const Result<std::shared_ptr<CompiledTimeExpression>> rhs = this->process_expression(binary->rhs());
        if (!rhs.error().type().empty()) {
            return rhs;
        }

        if (!is_number_type(lhs.result()) || !is_number_type(rhs.result())) {
            return Result<std::shared_ptr<CompiledTimeExpression>>(binary, lhs.error());
        }

        if (binary->op() == "/") {
            std::float32_t lhs_value = this->to_float(lhs.result());
            std::float32_t rhs_value = this->to_float(rhs.result());
            if (rhs_value == 0.0f32) {
                return Result<std::shared_ptr<CompiledTimeExpression>>(nullptr, Error(rhs.result()->start(), rhs.result()->end(), "Math Error", "division by 0"));
            }

            return Result<std::shared_ptr<CompiledTimeExpression>>(std::make_shared<CompiledTimeFloatExpression>(binary->start(), binary->end(), lhs_value/rhs_value), lhs.error());
        }

        int32_t lhs_value_int;
        std::float32_t lhs_value_float;
        int32_t rhs_value_int;
        std::float32_t rhs_value_float;

        bool float_result = lhs.result()->type() == CompiledTimeNodeType::FLOAT || rhs.result()->type() == CompiledTimeNodeType::FLOAT;
        if (float_result) {
            lhs_value_float = this->to_float(lhs.result());
            rhs_value_float = this->to_float(rhs.result());
        } else {
            lhs_value_int = this->to_int(lhs.result());
            rhs_value_int = this->to_int(rhs.result());
        }

        if (binary->op() == "+") {
            if (float_result) {
                return Result<std::shared_ptr<CompiledTimeExpression>>(std::make_shared<CompiledTimeFloatExpression>(binary->start(), binary->end(), lhs_value_float+rhs_value_float), lhs.error());
            }

            return Result<std::shared_ptr<CompiledTimeExpression>>(std::make_shared<CompiledTimeIntExpression>(binary->start(), binary->end(), lhs_value_int+rhs_value_int), lhs.error());
        }

        if (binary->op() == "-") {
            if (float_result) {
                return Result<std::shared_ptr<CompiledTimeExpression>>(std::make_shared<CompiledTimeFloatExpression>(binary->start(), binary->end(), lhs_value_float-rhs_value_float), lhs.error());
            }

            return Result<std::shared_ptr<CompiledTimeExpression>>(std::make_shared<CompiledTimeIntExpression>(binary->start(), binary->end(), lhs_value_int-rhs_value_int), lhs.error());
        }

        if (binary->op() == "*") {
            if (float_result) {
                return Result<std::shared_ptr<CompiledTimeExpression>>(std::make_shared<CompiledTimeFloatExpression>(binary->start(), binary->end(), lhs_value_float*rhs_value_float), lhs.error());
            }

            return Result<std::shared_ptr<CompiledTimeExpression>>(std::make_shared<CompiledTimeIntExpression>(binary->start(), binary->end(), lhs_value_int*rhs_value_int), lhs.error());
        }

        return Result<std::shared_ptr<CompiledTimeExpression>>(nullptr, Error(binary->start(), binary->end(), "Constant Folder Error", "bruh i didn't implement '" + binary->op() + "'"));
    }

    const Result<std::shared_ptr<CompiledTimeExpression>> ConstantFolder::process_unary(const std::shared_ptr<CompiledTimeUnaryExpression> &unary) const {
        const Result<std::shared_ptr<CompiledTimeExpression>> unary_value = this->process_expression(unary->value());
        if (!unary_value.error().type().empty()) {
            return unary_value;
        }

        switch (unary_value.result()->type()) {
            case CompiledTimeNodeType::INT: {
                const std::shared_ptr<CompiledTimeIntExpression> int_value = std::static_pointer_cast<CompiledTimeIntExpression>(unary_value.result());
                if (unary->op() == "+") {
                    return Result<std::shared_ptr<CompiledTimeExpression>>(std::make_shared<CompiledTimeIntExpression>(unary->start(), unary->end(), int_value->value()), unary_value.error());
                }

                if (unary->op() == "-") {
                    return Result<std::shared_ptr<CompiledTimeExpression>>(std::make_shared<CompiledTimeIntExpression>(unary->start(), unary->end(), -int_value->value()), unary_value.error());
                }

                if (unary->op() == "!") {
                    return Result<std::shared_ptr<CompiledTimeExpression>>(std::make_shared<CompiledTimeBooleanExpression>(unary->start(), unary->end(), int_value->value() == 0), unary_value.error());
                }

                return Result<std::shared_ptr<CompiledTimeExpression>>(nullptr, Error(unary->start(), unary->end(), "Constant Folder Error", "it's not my fault that you aren't implemented: '" + unary->op() + "'"));
            } case CompiledTimeNodeType::FLOAT: {
                const std::shared_ptr<CompiledTimeFloatExpression> float_value = std::static_pointer_cast<CompiledTimeFloatExpression>(unary_value.result());
                if (unary->op() == "+") {
                    return Result<std::shared_ptr<CompiledTimeExpression>>(std::make_shared<CompiledTimeFloatExpression>(unary->start(), unary->end(), float_value->value()), unary_value.error());
                }

                if (unary->op() == "-") {
                    return Result<std::shared_ptr<CompiledTimeExpression>>(std::make_shared<CompiledTimeFloatExpression>(unary->start(), unary->end(), -float_value->value()), unary_value.error());
                }

                if (unary->op() == "!") {
                    return Result<std::shared_ptr<CompiledTimeExpression>>(std::make_shared<CompiledTimeBooleanExpression>(unary->start(), unary->end(), float_value->value() == 0.0), unary_value.error());
                }

                return Result<std::shared_ptr<CompiledTimeExpression>>(nullptr, Error(unary->start(), unary->end(), "Constant Folder Error", "it's not my FAULT that you aren't implemented: '" + unary->op() + "'"));
            } case CompiledTimeNodeType::BOOLEAN: {
                const std::shared_ptr<CompiledTimeBooleanExpression> boolean_value = std::static_pointer_cast<CompiledTimeBooleanExpression>(unary_value.result());
                if (unary->op() == "+") {
                    return Result<std::shared_ptr<CompiledTimeExpression>>(std::make_shared<CompiledTimeIntExpression>(unary->start(), unary->end(), boolean_value->value()), unary_value.error());
                }

                if (unary->op() == "-") {
                    return Result<std::shared_ptr<CompiledTimeExpression>>(std::make_shared<CompiledTimeIntExpression>(unary->start(), unary->end(), -boolean_value->value()), unary_value.error());
                }

                if (unary->op() == "!") {
                    return Result<std::shared_ptr<CompiledTimeExpression>>(std::make_shared<CompiledTimeBooleanExpression>(unary->start(), unary->end(), !boolean_value->value()), unary_value.error());
                }

                return Result<std::shared_ptr<CompiledTimeExpression>>(nullptr, Error(unary->start(), unary->end(), "Constant Folder Error", "it's not my FAULT that you aren't implemented: '" + unary->op() + "'"));
            } default:
                return Result<std::shared_ptr<CompiledTimeExpression>>(std::make_shared<CompiledTimeUnaryExpression>(unary->start(), unary->end(), unary->op(), unary_value.result()), unary_value.error());
        }
    }

    const Result<std::shared_ptr<CompiledTimeExpression>> ConstantFolder::process_int(const std::shared_ptr<CompiledTimeIntExpression> &int_) const {
        return Result<std::shared_ptr<CompiledTimeExpression>>(int_, Error(int_->start(), int_->start(), "", ""));
    }

    const Result<std::shared_ptr<CompiledTimeExpression>> ConstantFolder::process_float(const std::shared_ptr<CompiledTimeFloatExpression> &float_) const {
        return Result<std::shared_ptr<CompiledTimeExpression>>(float_, Error(float_->start(), float_->start(), "", ""));
    }

    const Result<std::shared_ptr<CompiledTimeExpression>> ConstantFolder::process_boolean(const std::shared_ptr<CompiledTimeBooleanExpression> &boolean) const {
        return Result<std::shared_ptr<CompiledTimeExpression>>(boolean, Error(boolean->start(), boolean->start(), "", ""));
    }

    const Result<std::shared_ptr<CompiledTimeExpression>> ConstantFolder::process_identifier(const std::shared_ptr<CompiledTimeIdentifierExpression> &identifier) const {
        return Result<std::shared_ptr<CompiledTimeExpression>>(identifier, Error(identifier->start(), identifier->start(), "", ""));
    }

    bool ConstantFolder::is_number_type(const std::shared_ptr<CompiledTimeExpression> &expr) const {
        if (expr == nullptr) {
            return false;
        }

        return expr->type() == CompiledTimeNodeType::INT || expr->type() == CompiledTimeNodeType::FLOAT || expr->type() == CompiledTimeNodeType::BOOLEAN;
    }

    int32_t ConstantFolder::to_int(const std::shared_ptr<CompiledTimeExpression> &expr) const {
        switch (expr->type()) {
            case CompiledTimeNodeType::INT:
                return std::static_pointer_cast<CompiledTimeIntExpression>(expr)->value();
            case CompiledTimeNodeType::BOOLEAN:
                return std::static_pointer_cast<CompiledTimeBooleanExpression>(expr)->value();
            default:
                return 0;
        }
    }

    std::float32_t ConstantFolder::to_float(const std::shared_ptr<CompiledTimeExpression> &expr) const {
        switch (expr->type()) {
            case CompiledTimeNodeType::INT:
                return std::static_pointer_cast<CompiledTimeIntExpression>(expr)->value();
            case CompiledTimeNodeType::FLOAT:
                return std::static_pointer_cast<CompiledTimeFloatExpression>(expr)->value();
            case CompiledTimeNodeType::BOOLEAN:
                return std::static_pointer_cast<CompiledTimeBooleanExpression>(expr)->value();
            default:
                return 0.0f32;
        }
    }
}
