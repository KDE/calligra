// This file is part of the KDE project
// SPDX-FileCopyrightText: 1998-2002 The KSpread Team <calligra-devel@kde.org>
// SPDX-FileCopyrightText: 2005 Tomas Mecir <mecirt@gmail.com>
// SPDX-FileCopyrightText: 2007 Sascha Pfau <MrPeacock@gmail.com>
// SPDX-FileCopyrightText: 2010 Carlos Licea <carlos@kdab.com>
// SPDX-FileCopyrightText: 2010 Nokia Corporation and /or its subsidiary(-ies).
// Contact: Suresh Chande suresh.chande@nokia.com
// SPDX-License-Identifier: LGPL-2.0-only

// built-in math functions
#include "MathModule.h"

#include "engine/CellBase.h"
#include "engine/CellBaseStorage.h"
#include "engine/Function.h"
#include "engine/FunctionRepository.h"
#include "engine/SheetBase.h"
#include "engine/ValueCalc.h"
#include "engine/ValueConverter.h"
#include "engine/calligra_sheets_limits.h"

// needed by MDETERM and MINVERSE
// Don't show this warning: it's an issue in eigen
#ifdef __GNUC__
#pragma GCC diagnostic ignored "-Wunused-local-typedefs"
#endif

#include <Eigen/LU>

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <limits>
#include <random>

#include <QRandomGenerator>

using namespace Calligra::Sheets;

// RANDBINOM and RANDNEGBINOM won't support arbitrary precision

static Number approxValue(Number value);

// prototypes
Value func_abs(valVector args, ValueCalc *calc, FuncExtra *);
Value func_ceil(valVector args, ValueCalc *calc, FuncExtra *);
Value func_ceiling(valVector args, ValueCalc *calc, FuncExtra *);
Value func_count(valVector args, ValueCalc *calc, FuncExtra *);
Value func_counta(valVector args, ValueCalc *calc, FuncExtra *);
Value func_countblank(valVector args, ValueCalc *calc, FuncExtra *);
Value func_countif(valVector args, ValueCalc *calc, FuncExtra *);
Value func_countifs(valVector args, ValueCalc *calc, FuncExtra *e);
Value func_cur(valVector args, ValueCalc *calc, FuncExtra *);
Value func_div(valVector args, ValueCalc *calc, FuncExtra *);
Value func_eps(valVector args, ValueCalc *calc, FuncExtra *);
Value func_even(valVector args, ValueCalc *calc, FuncExtra *);
Value func_exp(valVector args, ValueCalc *calc, FuncExtra *);
Value func_fact(valVector args, ValueCalc *calc, FuncExtra *);
Value func_factdouble(valVector args, ValueCalc *calc, FuncExtra *);
Value func_fib(valVector args, ValueCalc *calc, FuncExtra *);
Value func_floor(valVector args, ValueCalc *calc, FuncExtra *);
Value func_gamma(valVector args, ValueCalc *calc, FuncExtra *);
Value func_gcd(valVector args, ValueCalc *calc, FuncExtra *);
Value func_int(valVector args, ValueCalc *calc, FuncExtra *);
Value func_inv(valVector args, ValueCalc *calc, FuncExtra *);
Value func_kproduct(valVector args, ValueCalc *calc, FuncExtra *);
Value func_lcm(valVector args, ValueCalc *calc, FuncExtra *);
Value func_ln(valVector args, ValueCalc *calc, FuncExtra *);
Value func_log2(valVector args, ValueCalc *calc, FuncExtra *);
Value func_log10(valVector args, ValueCalc *calc, FuncExtra *);
Value func_logn(valVector args, ValueCalc *calc, FuncExtra *);
Value func_max(valVector args, ValueCalc *calc, FuncExtra *);
Value func_maxa(valVector args, ValueCalc *calc, FuncExtra *);
Value func_mdeterm(valVector args, ValueCalc *calc, FuncExtra *);
Value func_min(valVector args, ValueCalc *calc, FuncExtra *);
Value func_mina(valVector args, ValueCalc *calc, FuncExtra *);
Value func_minverse(valVector args, ValueCalc *calc, FuncExtra *);
Value func_mmult(valVector args, ValueCalc *calc, FuncExtra *);
Value func_mod(valVector args, ValueCalc *calc, FuncExtra *);
Value func_mround(valVector args, ValueCalc *calc, FuncExtra *);
Value func_mult(valVector args, ValueCalc *calc, FuncExtra *);
Value func_multinomial(valVector args, ValueCalc *calc, FuncExtra *);
Value func_munit(valVector args, ValueCalc *calc, FuncExtra *);
Value func_odd(valVector args, ValueCalc *calc, FuncExtra *);
Value func_pow(valVector args, ValueCalc *calc, FuncExtra *);
Value func_quotient(valVector args, ValueCalc *calc, FuncExtra *);
Value func_product(valVector args, ValueCalc *calc, FuncExtra *);
Value func_rand(valVector args, ValueCalc *calc, FuncExtra *);
Value func_randbetween(valVector args, ValueCalc *calc, FuncExtra *);
Value func_randbernoulli(valVector args, ValueCalc *calc, FuncExtra *);
Value func_randbinom(valVector args, ValueCalc *calc, FuncExtra *);
Value func_randexp(valVector args, ValueCalc *calc, FuncExtra *);
Value func_randnegbinom(valVector args, ValueCalc *calc, FuncExtra *);
Value func_randnorm(valVector args, ValueCalc *calc, FuncExtra *);
Value func_randpoisson(valVector args, ValueCalc *calc, FuncExtra *);
Value func_rawsubtract(valVector args, ValueCalc *calc, FuncExtra *);
Value func_rootn(valVector args, ValueCalc *calc, FuncExtra *);
Value func_round(valVector args, ValueCalc *calc, FuncExtra *);
Value func_rounddown(valVector args, ValueCalc *calc, FuncExtra *);
Value func_roundup(valVector args, ValueCalc *calc, FuncExtra *);
Value func_seriessum(valVector args, ValueCalc *calc, FuncExtra *);
Value func_sign(valVector args, ValueCalc *calc, FuncExtra *);
Value func_sqrt(valVector args, ValueCalc *calc, FuncExtra *);
Value func_sqrtpi(valVector args, ValueCalc *calc, FuncExtra *);
Value func_subtotal(valVector args, ValueCalc *calc, FuncExtra *);
Value func_sum(valVector args, ValueCalc *calc, FuncExtra *);
Value func_suma(valVector args, ValueCalc *calc, FuncExtra *);
Value func_sumif(valVector args, ValueCalc *calc, FuncExtra *);
Value func_sumifs(valVector args, ValueCalc *calc, FuncExtra *); // here
Value func_sumsq(valVector args, ValueCalc *calc, FuncExtra *);
Value func_transpose(valVector args, ValueCalc *calc, FuncExtra *);
Value func_trunc(valVector args, ValueCalc *calc, FuncExtra *);

// Value func_multipleOP (valVector args, ValueCalc *calc, FuncExtra *);

static Value generateArray(valVector args, ValueCalc *calc, bool random)
{
    const auto argument = [&](qsizetype index, int fallback) {
        return index < args.size() && !args[index].isEmpty() ? args[index] : Value(fallback);
    };
    bool rowsOk = false;
    bool columnsOk = false;
    const auto rows = calc->conv()->asInteger(argument(0, 1), &rowsOk).asInteger();
    const auto columns = calc->conv()->asInteger(argument(1, 1), &columnsOk).asInteger();
    if (!rowsOk || !columnsOk || rows < 1 || rows > KS_rowMax || columns < 1 || columns > KS_colMax || rows * columns > std::numeric_limits<int>::max())
        return Value::errorVALUE();

    bool startOk = false;
    bool endOk = false;
    const double start = numToDouble(calc->conv()->asFloat(argument(2, random ? 0 : 1), &startOk).asFloat());
    const double stepOrEnd = numToDouble(calc->conv()->asFloat(argument(3, 1), &endOk).asFloat());
    if (!startOk || !endOk || !std::isfinite(start) || !std::isfinite(stepOrEnd) || (random && start > stepOrEnd))
        return Value::errorVALUE();

    const bool whole = random && calc->conv()->asBoolean(argument(4, 0)).asBoolean();
    const double low = std::ceil(start);
    const double high = std::floor(stepOrEnd);
    if (whole && (low > high || low < double(std::numeric_limits<qint64>::min()) || high >= double(std::numeric_limits<qint64>::max())))
        return Value::errorVALUE();
    auto *generator = QRandomGenerator::global();
    std::uniform_int_distribution<qint64> integers;
    if (whole)
        integers.param(decltype(integers)::param_type(qint64(low), qint64(high)));
    Value result(Value::Array);
    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            if (whole)
                result.setElement(column, row, Value(double(integers(*generator))));
            else if (random)
                result.setElement(column, row, Value(std::lerp(start, stepOrEnd, generator->generateDouble())));
            else
                result.setElement(column, row, Value(start + (row * columns + column) * stepOrEnd));
        }
    }
    return result;
}

static Value randArray(valVector args, ValueCalc *calc, FuncExtra *)
{
    return generateArray(args, calc, true);
}

static Value sequence(valVector args, ValueCalc *calc, FuncExtra *)
{
    return generateArray(args, calc, false);
}

CALLIGRA_SHEETS_EXPORT_FUNCTION_MODULE("kspreadmathmodule.json", MathModule)

MathModule::MathModule(QObject *parent, const QVariantList &)
    : FunctionModule(parent)
{
    Function *f;

    /*
      f = new Function ("MULTIPLEOPERATIONS", func_multipleOP);
    add(f);
    */

    // functions that don't take array parameters
    f = new Function("ABS", func_abs);
    add(f);
    f = new Function("CEIL", func_ceil);
    add(f);
    f = new Function("CEILING", func_ceiling);
    f->setParamCount(1, 3);
    add(f);
    f = new Function("CUR", func_cur);
    add(f);
    f = new Function("EPS", func_eps);
    f->setParamCount(0);
    add(f);
    f = new Function("EVEN", func_even);
    add(f);
    f = new Function("EXP", func_exp);
    add(f);
    f = new Function("FACT", func_fact);
    add(f);
    f = new Function("FACTDOUBLE", func_factdouble);
    f->setAlternateName("COM.SUN.STAR.SHEET.ADDIN.ANALYSIS.GETFACTDOUBLE");
    add(f);
    f = new Function("FIB", func_fib); // Calligra Sheets-specific, like Quattro-Pro's FIB
    add(f);
    f = new Function("FLOOR", func_floor);
    f->setParamCount(1, 3);
    add(f);
    f = new Function("GAMMA", func_gamma);
    add(f);
    f = new Function("INT", func_int);
    add(f);
    f = new Function("INV", func_inv);
    add(f);
    f = new Function("LN", func_ln);
    add(f);
    f = new Function("LOG", func_logn);
    f->setParamCount(1, 2);
    add(f);
    f = new Function("LOG2", func_log2);
    add(f);
    f = new Function("LOG10", func_log10);
    add(f);
    f = new Function("LOGN", func_logn);
    f->setParamCount(2);
    add(f);
    f = new Function("MOD", func_mod);
    f->setParamCount(2);
    add(f);
    f = new Function("MROUND", func_mround);
    f->setAlternateName("COM.SUN.STAR.SHEET.ADDIN.ANALYSIS.GETMROUND");
    f->setParamCount(2);
    add(f);
    f = new Function("MULTINOMIAL", func_multinomial);
    f->setAlternateName("COM.SUN.STAR.SHEET.ADDIN.ANALYSIS.GETMULTINOMIAL");
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("ODD", func_odd);
    add(f);
    f = new Function("POW", func_pow);
    f->setParamCount(2);
    add(f);
    f = new Function("POWER", func_pow);
    f->setParamCount(2);
    add(f);
    f = new Function("QUOTIENT", func_quotient);
    f->setAlternateName("COM.SUN.STAR.SHEET.ADDIN.ANALYSIS.GETQUOTIENT");
    f->setParamCount(2);
    add(f);
    f = new Function("ORG.LIBREOFFICE.RAWSUBTRACT", func_rawsubtract);
    f->setParamCount(2, -1);
    add(f);
    f = new Function("RAND", func_rand);
    f->setParamCount(0);
    add(f);
    f = new Function("RANDARRAY", randArray);
    f->setAlternateName("COM.MICROSOFT.RANDARRAY");
    f->setParamCount(0, 5);
    f->setAcceptArray();
    add(f);
    f = new Function("SEQUENCE", sequence);
    f->setAlternateName("COM.MICROSOFT.SEQUENCE");
    f->setParamCount(1, 4);
    f->setAcceptArray();
    add(f);
    f = new Function("RANDBERNOULLI", func_randbernoulli);
    add(f);
    f = new Function("RANDBETWEEN", func_randbetween);
    f->setAlternateName("COM.SUN.STAR.SHEET.ADDIN.ANALYSIS.GETRANDBETWEEN");
    f->setParamCount(2);
    add(f);
    f = new Function("RANDBINOM", func_randbinom);
    f->setParamCount(2);
    add(f);
    f = new Function("RANDEXP", func_randexp);
    add(f);
    f = new Function("RANDNEGBINOM", func_randnegbinom);
    f->setParamCount(2);
    add(f);
    f = new Function("RANDNORM", func_randnorm);
    f->setParamCount(2);
    add(f);
    f = new Function("RANDPOISSON", func_randpoisson);
    add(f);
    f = new Function("ROOTN", func_rootn);
    f->setParamCount(2);
    add(f);
    f = new Function("ROUND", func_round);
    f->setParamCount(1, 2);
    add(f);
    f = new Function("ROUNDDOWN", func_rounddown);
    f->setParamCount(1, 2);
    add(f);
    f = new Function("ROUNDUP", func_roundup);
    f->setParamCount(1, 2);
    add(f);
    f = new Function("SIGN", func_sign);
    add(f);
    f = new Function("SQRT", func_sqrt);
    add(f);
    f = new Function("SQRTPI", func_sqrtpi);
    f->setAlternateName("COM.SUN.STAR.SHEET.ADDIN.ANALYSIS.GETSQRTPI");
    add(f);
    f = new Function("TRUNC", func_trunc);
    f->setParamCount(1, 2);
    add(f);

    // functions that operate over arrays
    f = new Function("COUNT", func_count);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("COUNTA", func_counta);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("COUNTBLANK", func_countblank);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    f->setNeedsExtra(true);
    add(f);
    f = new Function("COUNTIF", func_countif);
    f->setParamCount(2);
    f->setAcceptArray();
    f->setNeedsExtra(true);
    add(f);
    f = new Function("COUNTIFS", func_countifs);
    f->setParamCount(2, -1);
    f->setAcceptArray();
    f->setNeedsExtra(true);
    add(f);
    f = new Function("DIV", func_div);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("G_PRODUCT", func_kproduct); // Gnumeric compatibility
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("GCD", func_gcd);
    f->setAlternateName("COM.SUN.STAR.SHEET.ADDIN.ANALYSIS.GETGCD");
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("KPRODUCT", func_kproduct);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("LCM", func_lcm);
    f->setAlternateName("COM.SUN.STAR.SHEET.ADDIN.ANALYSIS.GETLCM");
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("MAX", func_max);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("MAXA", func_maxa);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("MDETERM", func_mdeterm);
    f->setParamCount(1);
    f->setAcceptArray();
    add(f);
    f = new Function("MIN", func_min);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("MINA", func_mina);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("MINVERSE", func_minverse);
    f->setParamCount(1);
    f->setAcceptArray();
    add(f);
    f = new Function("MMULT", func_mmult);
    f->setParamCount(2);
    f->setAcceptArray();
    add(f);
    f = new Function("MULTIPLY", func_product); // same as PRODUCT
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("MUNIT", func_munit);
    f->setParamCount(1);
    add(f);
    f = new Function("PRODUCT", func_product);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("SERIESSUM", func_seriessum);
    f->setParamCount(3, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("SUM", func_sum);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("SUMA", func_suma);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("SUBTOTAL", func_subtotal);
    f->setParamCount(2);
    f->setAcceptArray();
    f->setNeedsExtra(true);
    add(f);
    f = new Function("SUMIF", func_sumif);
    f->setParamCount(2, 3);
    f->setAcceptArray();
    f->setNeedsExtra(true);
    add(f);
    f = new Function("SUMIFS", func_sumifs);
    f->setParamCount(3, -1);
    f->setAcceptArray();
    f->setNeedsExtra(true);
    add(f);
    f = new Function("SUMSQ", func_sumsq);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("TRANSPOSE", func_transpose);
    f->setParamCount(1);
    f->setAcceptArray();
    add(f);
}

QString MathModule::descriptionFileName() const
{
    return QString("math.xml");
}

// Function: SQRT
Value func_sqrt(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value arg = args[0];
    if (calc->gequal(arg, Value(0.0)))
        return calc->sqrt(arg);
    else
        return Value::errorVALUE();
}

// Function: SQRTPI
Value func_sqrtpi(valVector args, ValueCalc *calc, FuncExtra *)
{
    // sqrt (val * PI)
    Value arg = args[0];
    if (calc->gequal(arg, Value(0.0)))
        return calc->sqrt(calc->mul(args[0], calc->pi()));
    else
        return Value::errorVALUE();
}

// Function: ROOTN
Value func_rootn(valVector args, ValueCalc *calc, FuncExtra *)
{
    return calc->pow(args[0], calc->div(Value(1), args[1]));
}

// Function: CUR
Value func_cur(valVector args, ValueCalc *calc, FuncExtra *)
{
    return calc->pow(args[0], Value(1.0 / 3.0));
}

// Function: ABS
Value func_abs(valVector args, ValueCalc *calc, FuncExtra *)
{
    return calc->abs(args[0]);
}

// Function: exp
Value func_exp(valVector args, ValueCalc *calc, FuncExtra *)
{
    return calc->exp(args[0]);
}

// Function: ceil
Value func_ceil(valVector args, ValueCalc *calc, FuncExtra *)
{
    return calc->roundUp(args[0], Value(0));
}

// Function: ceiling
Value func_ceiling(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value number = args[0];
    Value res;
    if (args.count() >= 2)
        res = args[1];
    else
        res = calc->gequal(number, Value(0.0)) ? Value(1.0) : Value(-1.0);
    bool mode = (args.count() >= 3) ? calc->isZero(args[2]) : true;

    // short-circuit, and allow CEILING(0;0) to give 0 (which is correct)
    // instead of DIV0 error
    if (calc->isZero(number))
        return Value(0.0);

    if (calc->isZero(res))
        return Value::errorDIV0();

    Value d = calc->div(number, res);
    if (calc->greater(Value(0), d))
        return Value::errorNUM();

    Value rud = calc->roundDown(d);
    if (calc->approxEqual(rud, d))
        d = calc->mul(rud, res);
    else {
        // positive number or mode is 0 - round up
        if ((!mode) || calc->gequal(number, Value(0)))
            rud = calc->roundUp(d);
        d = calc->mul(rud, res);
    }

    return d;
}

// Function: FLOOR
Value func_floor(valVector args, ValueCalc *calc, FuncExtra *)
{
    if (calc->approxEqual(args[0], Value(0.0)))
        return Value(0);
    Number number = args[0].asFloat();

    Number significance;
    if (args.count() >= 2 && !args[1].isEmpty()) {
        significance = args[1].asFloat();
        // Sign of number and significance must match.
        if (calc->gequal(args[0], Value(0.0)) != calc->gequal(args[1], Value(0.0)))
            return Value::errorVALUE();
    } else
        significance = calc->gequal(args[0], Value(0.0)) ? 1.0 : -1.0;
    if (calc->approxEqual(Value(significance), Value(0.0)))
        return Value(0);

    const bool mode = (args.count() == 3) ? (args[2].asFloat() != 0.0) : false;

    Number result;
    if (mode) // round towards zero
        result = ((int)(number / significance)) * significance;
    else { // round towards negative infinity
        result = number / significance; // always positive, because signs match
        if (calc->gequal(args[0], Value(0.0))) // positive values
            result = floor(approxValue(result)) * significance;
        else // negative values
            result = ceil(approxValue(result)) * significance;
    }
    return Value(result);
}

// Function: GAMMA
Value func_gamma(valVector args, ValueCalc *calc, FuncExtra *)
{
    const double result = calc->GetGamma(args[0]).asFloat();
    if (!std::isfinite(result)) {
        return Value::errorNUM();
    }
    return Value(result);
}

// Function: ln
Value func_ln(valVector args, ValueCalc *calc, FuncExtra *)
{
    if ((args[0].isNumber() == false) || args[0].asFloat() <= 0)
        return Value::errorNUM();
    return calc->ln(args[0]);
}

// Function: LOGn
Value func_logn(valVector args, ValueCalc *calc, FuncExtra *)
{
    if (args[0].isError())
        return args[0];
    if (args[0].isEmpty())
        return Value::errorNUM();
    if (args[0].isNumber() == false)
        return Value::errorVALUE();
    if (args[0].asFloat() <= 0)
        return Value::errorNUM();
    if (args.count() == 2) {
        if (args[1].isError())
            return args[1];
        if (args[1].isEmpty())
            return Value::errorNUM();
        if (args[1].isNumber() == false)
            return Value::errorVALUE();
        if (args[1].asFloat() <= 0)
            return Value::errorNUM();
        return calc->log(args[0], args[1]);
    } else
        return calc->log(args[0]);
}

// Function: LOG2
Value func_log2(valVector args, ValueCalc *calc, FuncExtra *)
{
    return calc->log(args[0], Value(2.0));
}

// Function: LOG10
Value func_log10(valVector args, ValueCalc *calc, FuncExtra *)
{
    if (args[0].isError())
        return args[0];
    if ((args[0].isNumber() == false) || (args[0].asFloat() <= 0))
        return Value::errorNUM();
    return calc->log(args[0]);
}

// Function: sum
Value func_sum(valVector args, ValueCalc *calc, FuncExtra *)
{
    for (const Value &arg : args) {
        if (arg.isError()) {
            return arg;
        }
    }
    return calc->sum(args, false);
}

// Function: suma
Value func_suma(valVector args, ValueCalc *calc, FuncExtra *)
{
    return calc->sum(args, true);
}

// Function: SUMIF
Value func_sumif(valVector args, ValueCalc *calc, FuncExtra *e)
{
    Value checkRange = args[0];
    QString condition = args[1].isEmpty() ? QString() : calc->conv()->asString(args[1]).asString();
    Condition cond;
    if (args[1].isEmpty()) {
        cond.type = Calligra::Sheets::string;
        cond.comp = isEqual;
        cond.stringValue.clear();
    } else {
        calc->getCond(cond, Value(condition));
    }
    if (condition.trimmed().isEmpty()) {
        cond.type = Calligra::Sheets::string;
        cond.comp = isEqual;
        cond.stringValue.clear();
    }

    if (args.count() == 3) {
        CellBase sumRangeStart(e->regions[2].firstSheet(), e->regions[2].firstRange().topLeft());
        return calc->sumIf(sumRangeStart, checkRange, cond);
    } else {
        return calc->sumIf(checkRange, cond);
    }
}

// Function: SUMIFS
Value func_sumifs(valVector args, ValueCalc *calc, FuncExtra *e)
{
    int lim = (int)(args.count() - 1) / 2;

    QList<Value> c_Range;
    QStringList condition;
    QList<Condition> cond;

    c_Range.append(args.value(0)); // first element - range to be operated on

    for (int i = 1; i < args.count(); i += 2) {
        c_Range.append(args[i]);
        condition.append(calc->conv()->asString(args[i + 1]).asString());
        Condition c;
        calc->getCond(c, Value(condition.last()));
        cond.append(c);
    }
    CellBase sumRangeStart(e->sheet, e->ranges[2].col1, e->ranges[2].row1);
    return calc->sumIfs(sumRangeStart, c_Range, cond, lim);
}

// Function: product
Value func_product(valVector args, ValueCalc *calc, FuncExtra *)
{
    return calc->product(args, Value(0.0));
}

// Function: seriessum
Value func_seriessum(valVector args, ValueCalc *calc, FuncExtra *)
{
    double fX = calc->conv()->asFloat(args[0]).asFloat();
    double fN = calc->conv()->asFloat(args[1]).asFloat();
    double fM = calc->conv()->asFloat(args[2]).asFloat();

    if (fX == 0.0 && fN == 0.0)
        return Value::errorNUM();

    double res = 0.0;

    if (fX != 0.0) {
        for (unsigned int i = 0; i < args[3].count(); i++) {
            res += args[3].element(i).asFloat() * pow(fX, fN);
            fN += fM;
        }
    }

    return Value(res);
}

// Function: kproduct
Value func_kproduct(valVector args, ValueCalc *calc, FuncExtra *)
{
    return calc->product(args, Value(1.0));
}

// Function: DIV
Value func_div(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value val = args[0];
    for (int i = 1; i < args.count(); ++i) {
        val = calc->div(val, args[i]);
        if (val.isError())
            return val;
    }
    return val;
}

// Function: SUMSQ
Value func_sumsq(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value res;
    calc->arrayWalk(args, res, calc->awFunc("sumsq"), Value(0));
    return res;
}

// Function: MAX
Value func_max(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value m = calc->max(args, false);
    return m.isEmpty() ? Value(0.0) : m;
}

// Function: MAXA
Value func_maxa(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value m = calc->max(args);
    return m.isEmpty() ? Value(0.0) : m;
}

// Function: MIN
Value func_min(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value m = calc->min(args, false);
    return m.isEmpty() ? Value(0.0) : m;
}

// Function: MINA
Value func_mina(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value m = calc->min(args, true);
    return m.isEmpty() ? Value(0.0) : m;
}

// Function: INT
Value func_int(valVector args, ValueCalc *calc, FuncExtra *)
{
    const Number value = calc->conv()->toFloat(args[0]);
    return Value(floor(approxValue(value)));
}

// Function: QUOTIENT
Value func_quotient(valVector args, ValueCalc *calc, FuncExtra *)
{
    if (calc->isZero(args[1]))
        return Value::errorDIV0();

    double res = calc->conv()->toFloat(calc->div(args[0], args[1]));
    if (res < 0)
        res = ceil(res);
    else
        res = floor(res);

    return Value(res);
}

// Function: eps
Value func_eps(valVector, ValueCalc *calc, FuncExtra *)
{
    return calc->eps();
}

Value func_randexp(valVector args, ValueCalc *calc, FuncExtra *)
{
    // -1 * d * log (random)
    return calc->mul(calc->mul(args[0], Value(-1)), calc->random());
}

Value func_randbinom(valVector args, ValueCalc *calc, FuncExtra *)
{
    // this function will not support arbitrary precision

    double d = numToDouble(calc->conv()->toFloat(args[0]));
    int tr = calc->conv()->toInteger(args[1]);

    if (d < 0 || d > 1)
        return Value::errorVALUE();

    if (tr < 0)
        return Value::errorVALUE();

    // taken from gnumeric
    double x = pow(1 - d, tr);
    double r = (double)rand() / (RAND_MAX + 1.0);
    double t = x;
    int i = 0;

    while (r > t) {
        x *= (((tr - i) * d) / ((1 + i) * (1 - d)));
        i++;
        t += x;
    }

    return Value(i);
}

Value func_randnegbinom(valVector args, ValueCalc *calc, FuncExtra *)
{
    // this function will not support arbitrary precision

    double d = numToDouble(calc->conv()->toFloat(args[0]));
    int f = calc->conv()->toInteger(args[1]);

    if (d < 0 || d > 1)
        return Value::errorVALUE();

    if (f < 0)
        return Value::errorVALUE();

    // taken from Gnumeric
    double x = pow(d, f);
    double r = (double)rand() / (RAND_MAX + 1.0);
    double t = x;
    int i = 0;

    while (r > t) {
        x *= (((f + i) * (1 - d)) / (1 + i));
        i++;
        t += x;
    }

    return Value(i);
}

Value func_randbernoulli(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value rnd = calc->random();
    return Value(calc->greater(rnd, args[0]) ? 1.0 : 0.0);
}

Value func_randnorm(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value mu = args[0];
    Value sigma = args[1];

    // using polar form of the Box-Muller transformation
    // refer to http://www.taygeta.com/random/gaussian.html for more info

    Value x1, x2, w;
    do {
        // x1,x2 = 2 * random() - 1
        x1 = calc->random(2.0);
        x2 = calc->random(2.0);
        x1 = calc->sub(x1, 1);
        x1 = calc->sub(x2, 1);
        w = calc->add(calc->sqr(x1), calc->sqr(x2));
    } while (calc->gequal(w, Value(1.0))); // w >= 1.0

    // sqrt ((-2.0 * log (w)) / w) :
    w = calc->sqrt(calc->div(calc->mul(Value(-2.0), calc->ln(w)), w));
    Value res = calc->mul(x1, w);

    res = calc->add(calc->mul(res, sigma), mu); // res*sigma + mu
    return res;
}

Value func_randpoisson(valVector args, ValueCalc *calc, FuncExtra *)
{
    if (calc->lower(args[0], Value(0)))
        return Value::errorVALUE();

    // taken from Gnumeric...
    Value x = calc->exp(calc->mul(Value(-1), args[0])); // e^(-A)
    Value r = calc->random();
    Value t = x;
    int i = 0;

    while (calc->greater(r, t)) { // r > t
        x = calc->mul(x, calc->div(args[0], i + 1)); // x *= (A/(i+1))
        t = calc->add(t, x); // t += x
        i++;
    }

    return Value(i);
}

// Function: rand
Value func_rand(valVector, ValueCalc *calc, FuncExtra *)
{
    return calc->random();
}

// Function: RANDBETWEEN
Value func_randbetween(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value v1 = args[0];
    Value v2 = args[1];
    if (calc->greater(v2, v1)) {
        v1 = args[1];
        v2 = args[0];
    }
    return calc->add(v1, calc->random(calc->sub(v2, v1)));
}

// Function: POW
Value func_pow(valVector args, ValueCalc *calc, FuncExtra *)
{
    return calc->pow(args[0], args[1]);
}

// Function: MOD
Value func_mod(valVector args, ValueCalc *calc, FuncExtra *)
{
    if (calc->isZero(args[1]))
        return Value::errorDIV0();

    const Number numerator = calc->conv()->toFloat(args[0]);
    const Number denominator = calc->conv()->toFloat(args[1]);
    const Number multiple = floor(approxValue(numerator / denominator)) * denominator;
    const Number remainder = numerator - multiple;
    const Number tolerance = Number(4 * DBL_EPSILON) * std::max(fabsl(numerator), fabsl(multiple));
    return Value(fabsl(remainder) <= tolerance ? 0 : remainder);
}

// Function: RAWSUBTRACT
Value func_rawsubtract(valVector args, ValueCalc *, FuncExtra *)
{
    if (args[0].isError())
        return args[0];
    Number result = args[0].asFloat();
    for (int i = 1; i < args.count(); ++i) {
        if (args[i].isError())
            return args[i];
        result -= args[i].asFloat();
    }
    if (std::abs(result) < 1e-14)
        return Value(0);
    return Value(result);
}

// Function: fact
Value func_fact(valVector args, ValueCalc *calc, FuncExtra *)
{
    if (args[0].isInteger() && args[0].asInteger() >= 0)
        return calc->fact(args[0]);
    return Value::errorNUM();
}

// Function: FACTDOUBLE
Value func_factdouble(valVector args, ValueCalc *calc, FuncExtra *)
{
    if (args[0].isInteger() && args[0].asInteger() >= 0)
        return calc->factDouble(args[0]);
    return Value::errorNUM();
}

// Function: MULTINOMIAL
Value func_multinomial(valVector args, ValueCalc *calc, FuncExtra *)
{
    QList<int64_t> values;
    Number total = 0;
    const auto appendValue = [&](const auto &self, const Value &arg) -> bool {
        if (arg.isArray()) {
            for (unsigned row = 0; row < arg.rows(); ++row) {
                for (unsigned column = 0; column < arg.columns(); ++column) {
                    if (!self(self, arg.element(column, row)))
                        return false;
                }
            }
            return true;
        }
        if (arg.isEmpty())
            return true;

        bool ok = true;
        const Number number = calc->conv()->asFloat(arg, &ok).asFloat();
        if (!ok || number < 0 || number > Number(std::numeric_limits<int64_t>::max()))
            return false;
        total += number;
        values.append(static_cast<int64_t>(floor(number)));
        return true;
    };
    for (const Value &arg : args) {
        if (!appendValue(appendValue, arg))
            return Value::errorNUM();
    }
    if (total > Number(std::numeric_limits<int64_t>::max()))
        return Value::errorNUM();

    std::sort(values.begin(), values.end(), std::greater<int64_t>());

    int64_t accumulated = 0;
    Number result = 1;
    for (const int64_t value : values) {
        if (value > std::numeric_limits<int64_t>::max() - accumulated)
            return Value::errorNUM();

        const int64_t count = std::min(accumulated, value);
        const int64_t base = std::max(accumulated, value);
        for (int64_t i = 1; i <= count; ++i) {
            result *= Number(base + i) / Number(i);
            if (!std::isfinite(numToDouble(result)))
                return Value::errorNUM();
        }
        accumulated += value;
    }

    const int64_t integerTotal = static_cast<int64_t>(floor(total));
    while (accumulated < integerTotal) {
        result *= Number(++accumulated);
        if (!std::isfinite(numToDouble(result)))
            return Value::errorNUM();
    }
    return Value(result);
}

// Function: sign
Value func_sign(valVector args, ValueCalc *calc, FuncExtra *)
{
    return Value(calc->sign(args[0]));
}

// Function: INV
Value func_inv(valVector args, ValueCalc *calc, FuncExtra *)
{
    return calc->mul(args[0], -1);
}

static Number approxValue(Number value)
{
    if (value == 0 || !std::isfinite(numToDouble(value)) || fabsl(value) > Number(0x1p41))
        return value;
    const Number exponent = Number(14) - floor(log10(fabsl(value)));
    const Number factor = pow(Number(10), fabsl(exponent));
    Number scaled = exponent < 0 ? value / factor : value * factor;
    scaled = round(scaled);
    return exponent < 0 ? scaled * factor : scaled / factor;
}

static Number roundDigits(Number number, int64_t digits, int mode)
{
    const Number factor = pow(Number(10), Number(fabsl(Number(digits))));
    if (!std::isfinite(numToDouble(factor)))
        return number;

    Number scaled = digits >= 0 ? number * factor : number / factor;
    if (mode < 0)
        scaled = copysign(floor(approxValue(fabsl(scaled))), scaled);
    else if (mode > 0)
        scaled = copysign(ceil(approxValue(fabsl(scaled))), scaled);
    else
        scaled = copysign(floor(approxValue(fabsl(scaled) + Number(0.5))), scaled);
    return digits >= 0 ? scaled / factor : scaled * factor;
}

static Value roundDigits(const Value &value, const Value &digitsValue, ValueCalc *calc, int mode)
{
    Number number = calc->conv()->toFloat(value);
    const int64_t digits = calc->conv()->toInteger(digitsValue);
    if (mode != 0 && digits < 12 && fmod(number, Number(1)) != 0) {
        const int64_t shift = static_cast<int64_t>(floor(log10(fabsl(number)))) + 1 - 12;
        const Number factor = pow(Number(10), Number(fabsl(Number(shift))));
        Number normalized = shift < 0 ? number * factor : number / factor;
        normalized = Number(static_cast<double>(normalized));
        if (mode > 0)
            normalized = copysign(floor(approxValue(fabsl(normalized))), normalized);
        normalized = roundDigits(normalized, digits + shift, mode);
        number = shift < 0 ? normalized / factor : normalized * factor;
    } else {
        number = roundDigits(number, digits, mode);
    }
    return Value(Number(static_cast<double>(approxValue(number))));
}

// Function: MROUND
Value func_mround(valVector args, ValueCalc *calc, FuncExtra *)
{
    if (args[0].isNull() || args[1].isNull()) {
        return Value::errorVALUE();
    }
    const Number number = calc->conv()->toFloat(args[0]);
    const Number multiple = fabsl(calc->conv()->toFloat(args[1]));
    if (multiple == 0)
        return Value::errorDIV0();
    const Number result = roundDigits(fabsl(number) / multiple, 0, 0) * multiple;
    return Value(copysign(result, number));
}

// Function: ROUNDDOWN
Value func_rounddown(valVector args, ValueCalc *calc, FuncExtra *)
{
    return roundDigits(args[0], args.count() == 2 ? args[1] : Value(0), calc, -1);
}

// Function: ROUNDUP
Value func_roundup(valVector args, ValueCalc *calc, FuncExtra *)
{
    return roundDigits(args[0], args.count() == 2 ? args[1] : Value(0), calc, 1);
}

// Function: ROUND
Value func_round(valVector args, ValueCalc *calc, FuncExtra *)
{
    return roundDigits(args[0], args.count() == 2 ? args[1] : Value(0), calc, 0);
}

// Function: EVEN
Value func_even(valVector args, ValueCalc *calc, FuncExtra *)
{
    if (calc->greater(args[0], 0.0)) {
        const Value value = calc->roundUp(args[0], 0);
        return calc->isZero(calc->mod(value, Value(2))) ? value : calc->add(value, Value(1));
    } else {
        const Value value = calc->roundDown(args[0], 0);
        return calc->isZero(calc->mod(value, Value(2))) ? value : calc->sub(value, Value(1));
    }
}

// Function: ODD
Value func_odd(valVector args, ValueCalc *calc, FuncExtra *)
{
    if (calc->gequal(args[0], Value(0))) {
        const Value value = calc->roundUp(args[0], 0);
        return calc->isZero(calc->mod(value, Value(2))) ? calc->add(value, Value(1)) : value;
    } else {
        const Value value = calc->roundDown(args[0], 0);
        return calc->isZero(calc->mod(value, Value(2))) ? calc->add(value, Value(-1)) : value;
    }
}

Value func_trunc(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value val = args[0];

    bool negative = (calc->sign(val) < 0);
    if (negative)
        val = calc->abs(val);

    Value digits = (args.count() == 2) ? args[1] : Value(0);
    Value res = calc->roundDown(val, digits);
    if (negative)
        res = calc->mul(res, -1);
    return res;
}

// Function: COUNT
Value func_count(valVector args, ValueCalc *calc, FuncExtra *)
{
    return Value(calc->count(args, false));
}

// Function: COUNTA
Value func_counta(valVector args, ValueCalc *calc, FuncExtra *)
{
    return Value(calc->count(args));
}

// Function: COUNTBLANK
Value func_countblank(valVector args, ValueCalc *, FuncExtra *extra)
{
    const auto isBlank = [](const Value &value) {
        return value.isEmpty() || (value.isString() && value.asString().isEmpty());
    };
    const auto countBlanks = [&isBlank](const Value &value) -> int64_t {
        if (!value.isArray())
            return isBlank(value) ? 1 : 0;

        int64_t count = int64_t(value.rows()) * value.columns();
        for (uint i = 0; i < value.count(); ++i) {
            if (!isBlank(value.element(i)))
                --count;
        }
        return count;
    };

    int64_t count = 0;
    for (qsizetype i = 0; i < args.size(); ++i) {
        const Region *region = extra && i < extra->regions.size() ? &extra->regions[i] : nullptr;
        if (region && region->isValid() && !region->isContiguous()) {
            for (auto it = region->constBegin(); it != region->constEnd(); ++it) {
                const Region::Element *element = *it;
                SheetBase *sheet = element->sheet();
                const Region area(element->rect(), sheet);
                count += countBlanks(sheet->cellStorage()->valueRegion(area));
            }
        } else {
            count += countBlanks(args[i]);
        }
    }
    return Value(count);
}

// Function: COUNTIF
Value func_countif(valVector args, ValueCalc *calc, FuncExtra *e)
{
    // the first parameter must be a reference
    if ((e->ranges[0].col1 == -1) || (e->ranges[0].row1 == -1))
        return Value::errorNA();

    Value range = args[0];
    QString condition = calc->conv()->asString(args[1]).asString();

    Condition cond;
    calc->getCond(cond, Value(condition));

    return Value(calc->countIf(range, cond));
}

// Function: COUNTIFS
Value func_countifs(valVector args, ValueCalc *calc, FuncExtra *e)
{
    // the first parameter must be a reference
    if ((e->ranges[0].col1 == -1) || (e->ranges[0].row1 == -1))
        return Value::errorNA();

    int lim = (int)(args.count() - 1) / 2;

    QList<Value> c_Range;
    QStringList condition;
    QList<Condition> cond;

    for (int i = 0; i < args.count(); i += 2) {
        c_Range.append(args[i]);
        condition.append(calc->conv()->asString(args[i + 1]).asString());
        Condition c;
        calc->getCond(c, Value(condition.last()));
        cond.append(c);
    }
    CellBase cntRangeStart(e->sheet, e->ranges[2].col1, e->ranges[2].row1);
    return calc->countIfs(cntRangeStart, c_Range, cond, lim);
}

// Function: FIB
Value func_fib(valVector args, ValueCalc *calc, FuncExtra *)
{
    /*
    Lucas' formula for the nth Fibonacci number F(n) is given by

             ((1+sqrt(5))/2)^n - ((1-sqrt(5))/2)^n
      F(n) = ------------------------------------- .
                             sqrt(5)

    */
    Value n = args[0];
    if (!n.isNumber())
        return Value::errorVALUE();

    if (!calc->greater(n, Value(0.0)))
        return Value::errorNUM();

    Value s = calc->sqrt(Value(5.0));
    // u1 = ((1+sqrt(5))/2)^n
    Value u1 = calc->pow(calc->div(calc->add(Value(1), s), Value(2)), n);
    // u2 = ((1-sqrt(5))/2)^n
    Value u2 = calc->pow(calc->div(calc->sub(Value(1), s), Value(2)), n);

    Value result = calc->div(calc->sub(u1, u2), s);
    return result;
}

static Value func_gcd_helper(const Value &val, ValueCalc *calc)
{
    Value res(0);
    if (!val.isArray())
        return val;
    for (uint row = 0; row < val.rows(); ++row)
        for (uint col = 0; col < val.columns(); ++col) {
            Value v = val.element(col, row);
            if (v.isArray())
                v = func_gcd_helper(v, calc);
            res = calc->gcd(res, calc->roundDown(v));
        }
    return res;
}

// Function: GCD
Value func_gcd(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value result = Value(0);
    for (int i = 0; i < args.count(); ++i) {
        if (args[i].isArray()) {
            result = calc->gcd(result, func_gcd_helper(args[i], calc));
        } else {
            if (args[i].isNumber() && args[i].asInteger() >= 0) {
                result = calc->gcd(result, calc->roundDown(args[i]));
            } else {
                return Value::errorNUM();
            }
        }
    }
    return result;
}

static Value func_lcm_helper(const Value &val, ValueCalc *calc)
{
    Value res = Value(0);
    if (!val.isArray())
        return val;
    for (unsigned int row = 0; row < val.rows(); ++row)
        for (unsigned int col = 0; col < val.columns(); ++col) {
            Value v = val.element(col, row);
            if (v.isArray())
                v = func_lcm_helper(v, calc);
            res = calc->lcm(res, calc->roundDown(v));
        }
    return res;
}

// Function: lcm
Value func_lcm(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value result = Value(0);
    for (int i = 0; i < args.count(); ++i) {
        if (args[i].isArray()) {
            result = calc->lcm(result, func_lcm_helper(args[i], calc));
        } else {
            if (args[i].isNumber() == false) {
                return Value::errorNUM();
            } else {
                // its a number
                if (args[i].asInteger() < 0) {
                    return Value::errorNUM();
                } else if (args[i].asInteger() == 0) {
                    return Value(0);
                } else { // number > 0
                    result = calc->lcm(result, calc->roundDown(args[i]));
                }
            }
        }
    }
    return result;
}

static Eigen::MatrixXd convert(const Value &matrix, ValueCalc *calc)
{
    const int rows = matrix.rows(), cols = matrix.columns();
    Eigen::MatrixXd eMatrix(rows, cols);
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            eMatrix(row, col) = numToDouble(calc->conv()->toFloat(matrix.element(col, row)));
        }
    }
    return eMatrix;
}

static Value convert(const Eigen::MatrixXd &eMatrix)
{
    const int rows = eMatrix.rows(), cols = eMatrix.cols();
    Value matrix(Value::Array);
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            matrix.setElement(col, row, Value(eMatrix(row, col)));
        }
    }
    return matrix;
}

// Function: MDETERM
Value func_mdeterm(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value matrix = args[0];
    if (matrix.columns() != matrix.rows() || matrix.rows() < 1)
        return Value::errorVALUE();
    for (unsigned row = 0; row < matrix.rows(); ++row)
        for (unsigned col = 0; col < matrix.columns(); ++col)
            if (!matrix.element(col, row).isNumber())
                return Value::errorVALUE();

    const Eigen::MatrixXd eMatrix = convert(matrix, calc);

    return Value(eMatrix.determinant());
}

// Function: MINVERSE
Value func_minverse(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value matrix = args[0];
    if (matrix.columns() != matrix.rows() || matrix.rows() < 1)
        return Value::errorVALUE();

    Eigen::MatrixXd eMatrix = convert(matrix, calc);
    Eigen::FullPivLU<Eigen::MatrixXd> lu(eMatrix);
    if (lu.isInvertible()) {
        Eigen::MatrixXd eMatrixInverse = lu.inverse();
        return convert(eMatrixInverse);
    } else
        return Value::errorDIV0();
}

// Function: mmult
Value func_mmult(valVector args, ValueCalc *calc, FuncExtra *)
{
    const Eigen::MatrixXd eMatrix1 = convert(args[0], calc);
    const Eigen::MatrixXd eMatrix2 = convert(args[1], calc);

    if (eMatrix1.cols() != eMatrix2.rows()) // row/column counts must match
        return Value::errorVALUE();

    return convert(eMatrix1 * eMatrix2);
}

// Function: MUNIT
Value func_munit(valVector args, ValueCalc *calc, FuncExtra *)
{
    const int dim = calc->conv()->asInteger(args[0]).asInteger();
    if (dim < 1)
        return Value::errorVALUE();
    Value result(Value::Array);
    for (int row = 0; row < dim; ++row)
        for (int col = 0; col < dim; ++col)
            result.setElement(col, row, Value(col == row ? 1 : 0));
    return result;
}

// Function: SUBTOTAL
// This function requires access to the Sheet and so on, because
// it needs to check whether cells contain the SUBTOTAL formula or not ...
// Cells containing a SUBTOTAL formula must be ignored.
Value func_subtotal(valVector args, ValueCalc *calc, FuncExtra *e)
{
    int function = calc->conv()->asInteger(args[0]).asInteger();
    Value range = args[1];
    int r1 = -1, c1 = -1, r2 = -1, c2 = -1;
    if (e) {
        r1 = e->ranges[1].row1;
        c1 = e->ranges[1].col1;
        r2 = e->ranges[1].row2;
        c2 = e->ranges[1].col2;
    }

    // exclude manually hidden rows. http://tools.oasis-open.org/issues/browse/OFFICE-2030
    bool excludeHiddenRows = false;
    if (function > 100) {
        excludeHiddenRows = true;
        function = function % 100; // translate e.g. 106 to 6.
    }

    // run through the cells in the selected range
    Value empty;
    SheetBase *rangeSheet = e && e->regions.size() > 1 ? e->regions[1].firstSheet() : (e ? e->sheet : nullptr);
    if ((r1 > 0) && (c1 > 0) && (r2 > 0) && (c2 > 0)) {
        for (int r = r1; r <= r2; ++r) {
            const bool setAllEmpty = rangeSheet && (rangeSheet->rowIsFiltered(r) || (excludeHiddenRows && rangeSheet->rowIsHidden(r)));
            for (int c = c1; c <= c2; ++c) {
                // put an empty value to all cells in a hidden row
                if (setAllEmpty) {
                    range.setElement(c - c1, r - r1, empty);
                    continue;
                }
                CellBase cell(rangeSheet ? static_cast<SheetBase *>(rangeSheet) : e->sheet, c, r);
                // put an empty value to the place of all occurrences of the SUBTOTAL function
                if (cell.isFormula() && cell.userInput().indexOf("SUBTOTAL", 0, Qt::CaseInsensitive) != -1)
                    range.setElement(c - c1, r - r1, empty);
            }
        }
    }

    // Good. Now we can execute the necessary function on the range.
    Value res;
    QSharedPointer<Function> f;
    valVector a;
    switch (function) {
    case 1: // Average
        res = calc->avg(range, false);
        break;
    case 2: // Count
        res = Value(calc->count(range, false));
        break;
    case 3: // CountA
        res = Value(calc->count(range));
        break;
    case 4: // MAX
        res = calc->max(range, false);
        break;
    case 5: // Min
        res = calc->min(range, false);
        break;
    case 6: // Product
        res = calc->product(range, Value(0.0), false);
        break;
    case 7: // StDev
        res = calc->stddev(range, false);
        break;
    case 8: // StDevP
        res = calc->stddevP(range, false);
        break;
    case 9: // Sum
        res = calc->sum(range, false);
        break;
    case 10: // Var
        f = FunctionRepository::self()->function("VAR");
        if (!f)
            return Value::errorVALUE();
        a.resize(1);
        a[0] = range;
        res = f->exec(a, calc, nullptr);
        break;
    case 11: // VarP
        f = FunctionRepository::self()->function("VARP");
        if (!f)
            return Value::errorVALUE();
        a.resize(1);
        a[0] = range;
        res = f->exec(a, calc, nullptr);
        break;
    default:
        return Value::errorVALUE();
    }
    return res;
}

// Function: TRANSPOSE
Value func_transpose(valVector args, ValueCalc *calc, FuncExtra *)
{
    Q_UNUSED(calc);
    Value matrix = args[0];
    const int cols = matrix.columns();
    const int rows = matrix.rows();

    Value transpose(Value::Array);
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            transpose.setElement(row, col, matrix.element(col, row));
        }
    }
    return transpose;
}

/*
Commented out.
Absolutely no idea what this thing is supposed to do.
To anyone who would enable this code: it still uses koscript calls - you need
to convert it to the new style prior to uncommenting.

// Function: MULTIPLEOPERATIONS
Value func_multipleOP (valVector args, ValueCalc *calc, FuncExtra *)
{
  if (gCell)
  {
    context.setValue( new KSValue( ((Interpreter *) context.interpreter() )->cell()->value().asFloat() ) );
    return true;
  }

  gCell = ((Interpreter *) context.interpreter() )->cell();

  QValueList<KSValue::Ptr>& args = context.value()->listValue();
  QValueList<KSValue::Ptr>& extra = context.extraData()->listValue();

  if ( !KSUtil::checkArgumentsCount( context, 5, "MULTIPLEOPERATIONS", true ) )
  {
    gCell = 0;
    return false;
  }

  // 0: cell must contain formula with double/int result
  // 0, 1, 2, 3, 4: must contain integer/double
  for (int i = 0; i < 5; ++i)
  {
    if ( !KSUtil::checkType( context, args[i], KSValue::DoubleType, true ) )
    {
      gCell = 0;
      return false;
    }
  }

  //  ((Interpreter *) context.interpreter() )->document()->emitBeginOperation();

  double oldCol = args[1]->doubleValue();
  double oldRow = args[3]->doubleValue();
  debugSheets <<"Old values: Col:" << oldCol <<", Row:" << oldRow;

  Cell * cell;
  Sheet * sheet = ((Interpreter *) context.interpreter() )->sheet();

  Point point( extra[1]->stringValue() );
  Point point2( extra[3]->stringValue() );
  Point point3( extra[0]->stringValue() );

  if ( ( args[1]->doubleValue() != args[2]->doubleValue() )
       || ( args[3]->doubleValue() != args[4]->doubleValue() ) )
  {
    cell = Cell( sheet, point.pos.x(), point.pos.y() );
    cell->setValue( args[2]->doubleValue() );
    debugSheets <<"Setting value" << args[2]->doubleValue() <<" on cell" << point.pos.x()
              << ", " << point.pos.y() << Qt::endl;

    cell = Cell( sheet, point2.pos.x(), point.pos.y() );
    cell->setValue( args[4]->doubleValue() );
    debugSheets <<"Setting value" << args[4]->doubleValue() <<" on cell" << point2.pos.x()
              << ", " << point2.pos.y() << Qt::endl;
  }

  Cell * cell1 = Cell( sheet, point3.pos.x(), point3.pos.y() );
  cell1->calc( false );

  double d = cell1->value().asFloat();
  debugSheets <<"Cell:" << point3.pos.x() <<";" << point3.pos.y() <<" with value"
            << d << Qt::endl;

  debugSheets <<"Resetting old values";

  cell = Cell( sheet, point.pos.x(), point.pos.y() );
  cell->setValue( oldCol );

  cell = Cell( sheet, point2.pos.x(), point2.pos.y() );
  cell->setValue( oldRow );

  cell1->calc( false );

  // ((Interpreter *) context.interpreter() )->document()->emitEndOperation();

  context.setValue( new KSValue( (double) d ) );

  gCell = 0;
  return true;
}

*/

#include "math.moc"
