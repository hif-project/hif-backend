/// @file PostRefine_shiftExtension.cpp
/// @brief
/// Copyright (c) 2024-2025, Electronic Systems Design (ESD) Group,
/// Univeristy of Verona.
/// This file is distributed under the BSD 2-Clause License.
/// See LICENSE.md for details.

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
        if (source != target && !isContextDetermined(narrow)) {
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
    while (rewriteOne(o, sem)) {
    }
}
