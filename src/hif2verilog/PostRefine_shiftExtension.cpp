/// @file PostRefine_shiftExtension.cpp
/// @brief
/// Copyright (c) 2024-2025, Electronic Systems Design (ESD) Group,
/// Univeristy of Verona.
/// This file is distributed under the BSD 2-Clause License.
/// See LICENSE.md for details.

#include <algorithm>

#include <hif/hif.hpp>

#include "hif2verilog/PostRefineMethods.hpp"

using namespace hif;

namespace
{ // anon.namespace

/// @brief Whether @p o is an operator that Verilog sizes from its context, so
/// that an operand narrower than the context is extended rather than kept.
auto isContextDetermined(Object *o)
{
    if (auto *assign = dynamic_cast<Assign *>(o->getParent())) {
        return assign->getRightHandSide() == o;
    }
    auto *expression = dynamic_cast<Expression *>(o->getParent());
    if (expression == nullptr) {
        return false;
    }
    // The count of a shift is self-determined.
    if (operatorIsShift(expression->getOperator())) {
        return expression->getValue1() == o;
    }
    return operatorIsArithmetic(expression->getOperator()) || operatorIsBitwise(expression->getOperator());
}

auto bitwidthOf(Value *value, semantics::ILanguageSemantics *sem) -> unsigned long long
{
    Type *type = semantics::getSemanticType(value, sem);
    return type != nullptr ? semantics::typeGetSpanBitwidth(type, sem) : 0;
}

/// @brief Whether the low bits of @p op do not depend on the bits above them.
auto isLowBitsClosed(Operator op) -> bool
{
    return op == op_plus || op == op_minus || op == op_mult || op == op_bor || op == op_band || op == op_bxor;
}

/// @brief The widest operand or target that Verilog sizes @p o against, by
/// walking up through the operators that share one width. Returns 0 when the
/// walk reaches something that is not one of them.
auto contextWidth(Object *o, semantics::ILanguageSemantics *sem) -> unsigned long long
{
    unsigned long long width = 0;
    for (Object *child = o; child->getParent() != nullptr; child = child->getParent()) {
        Object *parent = child->getParent();
        if (auto *assign = dynamic_cast<Assign *>(parent)) {
            if (assign->getRightHandSide() != child) {
                return 0;
            }
            return std::max(width, bitwidthOf(assign->getLeftHandSide(), sem));
        }
        auto *expression = dynamic_cast<Expression *>(parent);
        if (expression == nullptr || !isLowBitsClosed(expression->getOperator()) ||
            expression->getValue2() == nullptr) {
            return 0;
        }
        Value *other = expression->getValue1() == child ? expression->getValue2() : expression->getValue1();
        const unsigned long long otherWidth = bitwidthOf(other, sem);
        if (otherWidth == 0) {
            return 0;
        }
        width = std::max(width, otherWidth);
    }
    return 0;
}

/// @brief Drops `Cast(narrow, Expression)` when the expression is one whose low
/// bits ignore the bits above them and the context is no wider than the cast.
auto dropNarrowingOfSum(System *o, semantics::ILanguageSemantics *sem) -> bool
{
    HifTypedQuery<Cast> query;
    std::list<Cast *> casts;
    search(casts, o, query);
    for (auto *narrow : casts) {
        auto *expression = dynamic_cast<Expression *>(narrow->getValue());
        if (expression == nullptr || !isLowBitsClosed(expression->getOperator()) ||
            expression->getValue2() == nullptr || narrow->getType() == nullptr) {
            continue;
        }
        const unsigned long long target = semantics::typeGetSpanBitwidth(narrow->getType(), sem);
        const unsigned long long source = bitwidthOf(expression, sem);
        if (target == 0 || source <= target) {
            continue;
        }
        const unsigned long long context = contextWidth(narrow, sem);
        if (context == 0 || context > target) {
            continue;
        }
        narrow->setValue(nullptr);
        narrow->replace(expression);
        delete narrow;
        semantics::resetTypes(expression);
        return true;
    }
    return false;
}

/// @brief Rewrites one `Cast(narrow, Shift(Cast(wide, X), n))` and returns
/// whether it did.
auto rewriteOne(System *o, semantics::ILanguageSemantics *sem) -> bool
{
    HifTypedQuery<Cast> query;
    std::list<Cast *> casts;
    search(casts, o, query);
    for (auto *narrow : casts) {
        auto *shift = dynamic_cast<Expression *>(narrow->getValue());
        if (shift == nullptr || !operatorIsShift(shift->getOperator()) || shift->getValue2() == nullptr) {
            continue;
        }
        auto *wide = dynamic_cast<Cast *>(shift->getValue1());
        if (wide == nullptr) {
            continue;
        }
        Value *operand = wide->getValue();

        const unsigned long long target = narrow->getType() != nullptr
                                              ? semantics::typeGetSpanBitwidth(narrow->getType(), sem)
                                              : 0;
        const unsigned long long source = bitwidthOf(operand, sem);
        const unsigned long long extended =
            wide->getType() != nullptr ? semantics::typeGetSpanBitwidth(wide->getType(), sem) : 0;
        if (target == 0 || source == 0 || extended <= source || target > extended || source > target) {
            continue;
        }
        // The shifted operand is the same width as the result when the
        // result is self-determined; when the context decides the width, the
        // operand is extended to it and the bits that the narrowing dropped
        // are the ones the extension supplies.
        // A concatenation operand is self-determined: the shift keeps the width
        // of its own operand, whatever width the cast asked for.
        const bool inConcat = [&]() {
            auto *parent = dynamic_cast<Expression *>(narrow->getParent());
            return parent != nullptr && parent->getOperator() == op_concat;
        }();
        if (source != target && !isContextDetermined(narrow) && !inConcat) {
            continue;
        }

        wide->setValue(nullptr);
        delete shift->setValue1(operand);
        narrow->setValue(nullptr);
        narrow->replace(shift);
        delete narrow;
        semantics::resetTypes(shift);
        return true;
    }
    return false;
}

} // namespace

void removeShiftExtensions(hif::System *o, hif::semantics::ILanguageSemantics *sem)
{
    while (rewriteOne(o, sem) || dropNarrowingOfSum(o, sem)) {
    }
}
