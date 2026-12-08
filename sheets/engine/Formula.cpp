// This file is part of the KDE project
// SPDX-FileCopyrightText: 2008-2010 Marijn Kruisselbrink <mkruisselbrink@kde.org>
// SPDX-FileCopyrightText: 2003, 2004 Ariya Hidayat <ariya@kde.org>
// SPDX-FileCopyrightText: 2005 Tomas Mecir <mecirt@gmail.com>
// SPDX-License-Identifier: LGPL-2.0-only

#include "Formula.h"

#include "CalculationSettings.h"
#include "CellBaseStorage.h"
#include "Function.h"
#include "FunctionRepository.h"
#include "Localization.h"
#include "Region.h"
#include "Util.h"
#include "Value.h"

#include "CellBase.h"
#include "MapBase.h"
#include "SheetBase.h"

#include "ValueCalc.h"
#include "ValueConverter.h"

#include <QRegularExpression>
#include <QStack>

#include <memory>

using namespace Qt::StringLiterals;

#define CALLIGRA_SHEETS_UNICODE_OPERATORS

/*
  To understand how this formula engine works, please refer to the documentation
  in file DESIGN.html.

  Useful references:
   - "Principles of Compiler Design", A.V.Aho, J.D.Ullman, Addison Wesley, 1978
   - "Writing Interactive Compilers and Interpreters", P.J. Brown,
     John Wiley and Sons, 1979.
   - "The Theory and Practice of Compiler Writing", J.Tremblay, P.G.Sorenson,
     McGraw-Hill, 1985.
   - "The Java(TM) Virtual Machine Specification", T.Lindholm, F.Yellin,
     Addison-Wesley, 1997.
   - "Java Virtual Machine", J.Meyer, T.Downing, O'Reilly, 1997.

 */

/*
TODO - features:
- handle Intersection
- cell reference is made relative (absolute now)
- shared formula (different owner, same data)
- relative internal representation (independent of owner)
- OASIS support
TODO - optimizations:
- handle initial formula marker = (and +)
- reuse constant already in the pool
- reuse references already in the pool
- expression optimization (e.g. 1+2+A1 becomes 3+A1)
*/

namespace Calligra
{
namespace Sheets
{

class Opcode
{
public:
    enum {
        Nop = 0,
        Load,
        Ref,
        Cell,
        Range,
        Function,
        Add,
        Sub,
        Neg,
        Mul,
        Div,
        Pow,
        Concat,
        Intersect,
        Not,
        Equal,
        Less,
        Greater,
        Array,
        Union,
        LogicalAnd,
        LogicalOr,
        Let,
        MakeRange,
        Lambda,
        Conditional
    };

    unsigned type;
    unsigned index;

    Opcode()
        : type(Nop)
        , index(0)
    {
    }
    Opcode(unsigned t)
        : type(t)
        , index(0)
    {
    }
    Opcode(unsigned t, unsigned i)
        : type(t)
        , index(i)
    {
    }
};

struct FormulaClosure;

// used when evaluating formulas
struct stackEntry {
    stackEntry() = default;
    stackEntry(const Value &value)
        : val(value)
    {
    }

    void reset()
    {
        row1 = col1 = row2 = col2 = -1;
        reg = Calligra::Sheets::Region();
        closure.reset();
    }
    Value val;
    Calligra::Sheets::Region reg;
    int row1 = -1;
    int col1 = -1;
    int row2 = -1;
    int col2 = -1;
    QSharedPointer<const FormulaClosure> closure;
};

struct FormulaEvaluationContext {
    QList<QHash<QString, stackEntry>> scopes;
    int callDepth = 0;
};

struct FormulaClosure {
    QStringList parameters;
    Formula body;
    FormulaEvaluationContext context;
};

struct LetProgram {
    QList<QPair<QString, Formula>> bindings;
    Formula body;
};

class Q_DECL_HIDDEN Formula::Private : public QSharedData
{
public:
    CellBase cell;
    SheetBase *sheet;
    mutable bool dirty;
    mutable bool valid;
    QString expression;
    mutable QVector<Opcode> codes;
    mutable QVector<Value> constants;
    mutable QList<LetProgram> lets;
    mutable QList<QPair<QStringList, Formula>> lambdas;
    mutable QList<QList<Formula>> conditionals;

    Value valueOrElement(FuncExtra &fe, const stackEntry &entry) const;
};

class TokenStack : public QVector<Token>
{
public:
    TokenStack();
    unsigned itemCount() const;
    void push(const Token &token);
    Token pop();
    const Token &top();
    const Token &top(unsigned index);
};

} // namespace Sheets
} // namespace Calligra

using namespace Calligra::Sheets;

// for null token
const Token Token::null;

// helper function: give operator precedence
// e.g. '+' is 1 while '*' is 3
static QString localName(const QString &name)
{
    const QString folded = name.toCaseFolded();
    return folded.startsWith(u"_xlpm."_s) ? folded.mid(6) : folded;
}

static int opPrecedence(Token::Op op)
{
    if (op == Token::LogicalOr)
        return 1;
    if (op == Token::LogicalAnd)
        return 2;
    int prec = -1;
    switch (op) {
    case Token::RangeSeparator:
        prec = 9;
        break;
    case Token::Percent:
        prec = 8;
        break;
    case Token::Caret:
        prec = 7;
        break;
    case Token::Asterisk:
        prec = 5;
        break;
    case Token::Slash:
        prec = 5;
        break;
    case Token::Plus:
        prec = 3;
        break;
    case Token::Minus:
        prec = 3;
        break;
    case Token::Union:
        prec = 2;
        break;
    case Token::Ampersand:
        prec = 2;
        break;
    case Token::Intersect:
        prec = 2;
        break;
    case Token::Equal:
        prec = 1;
        break;
    case Token::NotEqual:
        prec = 1;
        break;
    case Token::Less:
        prec = 1;
        break;
    case Token::Greater:
        prec = 1;
        break;
    case Token::LessEqual:
        prec = 1;
        break;
    case Token::GreaterEqual:
        prec = 1;
        break;
#ifdef CALLIGRA_SHEETS_INLINE_ARRAYS
        // FIXME Stefan: I don't know whether zero is right for this case. :-(
    case Token::CurlyBra:
        prec = 0;
        break;
    case Token::CurlyKet:
        prec = 0;
        break;
    case Token::Pipe:
        prec = 0;
        break;
#endif
    case Token::Semicolon:
        prec = 0;
        break;
    case Token::RightPar:
        prec = 0;
        break;
    case Token::LeftPar:
        prec = -1;
        break;
    default:
        prec = -1;
        break;
    }
    return prec > 0 ? prec + 2 : prec;
}

// helper function
static Value tokenAsValue(const Token &token)
{
    Value value;
    if (token.isBoolean())
        value = Value(token.asBoolean());
    else if (token.isInteger())
        value = Value(token.asInteger());
    else if (token.isFloat())
        value = Value(token.asFloat());
    else if (token.isString())
        value = Value(token.asString());
    else if (token.isError()) {
        const QString error = token.asError();
        if (error == Value::errorCIRCLE().errorMessage())
            value = Value::errorCIRCLE();
        else if (error == Value::errorDEPEND().errorMessage())
            value = Value::errorDEPEND();
        else if (error == Value::errorDIV0().errorMessage())
            value = Value::errorDIV0();
        else if (error == Value::errorNA().errorMessage())
            value = Value::errorNA();
        else if (error == Value::errorNAME().errorMessage())
            value = Value::errorNAME();
        else if (error == Value::errorNUM().errorMessage())
            value = Value::errorNUM();
        else if (error == Value::errorNULL().errorMessage())
            value = Value::errorNULL();
        else if (error == Value::errorPARSE().errorMessage())
            value = Value::errorPARSE();
        else if (error == Value::errorREF().errorMessage())
            value = Value::errorREF();
        else if (error == Value::errorVALUE().errorMessage())
            value = Value::errorVALUE();
        else {
            value = Value(Value::Error);
            value.setError(error);
        }
    }
    return value;
}

/**********************
    Token
 **********************/

// creates a token
Token::Token(Type type, const QString &text, int pos)
    : m_type(type)
    , m_text(text)
    , m_pos(pos)
{
    // the detach is needed as we manipulate the string we use as input afterwards
    // by writing to QChar * data point which does nto detach automatically.
    m_text.detach();
}

// copy constructor
Token::Token(const Token &token)

    = default;

// assignment operator
Token &Token::operator=(const Token &token) = default;

bool Token::asBoolean() const
{
    if (!isBoolean())
        return false;
    return m_text.toLower() == "true";
    // FIXME check also for i18n version
}

int64_t Token::asInteger() const
{
    if (isInteger())
        return (int64_t)m_text.toLongLong();
    else
        return 0;
}

double Token::asFloat() const
{
    if (isFloat())
        return m_text.toDouble();
    else
        return 0.0;
}

QString Token::asString() const
{
    if (!isString())
        return QString();
    QString res = m_text.mid(1, m_text.length() - 2);
    res = res.replace("\"\"", "\""); // double quotes to single quotes
    return res;
}

QString Token::asError() const
{
    if (isError())
        return m_text;
    else
        return QString();
}

Token::Op Token::asOperator() const
{
    if (isOperator())
        return Formula::matchOperator(m_text);
    else
        return InvalidOp;
}

QString Token::sheetName() const
{
    if (!isCell() && !isRange())
        return QString();
    int i = m_text.indexOf('!');
    if (i < 0)
        return QString();
    QString sheet = m_text.left(i);
    return sheet;
}

QString Token::description() const
{
    QString desc;

    switch (m_type) {
    case Boolean:
        desc = "Boolean";
        break;
    case Integer:
        desc = "Integer";
        break;
    case Float:
        desc = "Float";
        break;
    case String:
        desc = "String";
        break;
    case Identifier:
        desc = "Identifier";
        break;
    case Cell:
        desc = "Cell";
        break;
    case Range:
        desc = "Range";
        break;
    case Operator:
        desc = "Operator";
        break;
    case Error:
        desc = "Error";
        break;
    default:
        desc = "Unknown";
        break;
    }

    while (desc.length() < 10)
        desc.prepend(' ');
    desc.prepend("  ");
    desc.prepend(QString::number(m_pos));
    desc.append(" : ").append(m_text);

    return desc;
}

/**********************
    TokenStack
 **********************/

TokenStack::TokenStack()
    : QVector<Token>()
{
}

unsigned TokenStack::itemCount() const
{
    return size();
}

void TokenStack::push(const Token &token)
{
    append(token);
}

Token TokenStack::pop()
{
    if (!isEmpty()) {
        Token token = last();
        pop_back();
        return token;
    }
    return Token();
}

const Token &TokenStack::top()
{
    return top(0);
}

const Token &TokenStack::top(unsigned index)
{
    unsigned top = size();
    if (top > index)
        return at(top - index - 1);
    return Token::null;
}

/**********************
    FormulaPrivate
 **********************/

/**********************
    Formula
 **********************/

// Constructor

Formula::Formula(SheetBase *sheet, const CellBase &cell)
    : d(new Private)
{
    d->cell = cell;
    d->sheet = sheet;
    clear();
}

Formula::Formula(SheetBase *sheet)
    : d(new Private)
{
    d->cell = CellBase();
    d->sheet = sheet;
    clear();
}

Formula::Formula()
    : d(new Private)
{
    d->cell = CellBase();
    d->sheet = nullptr;
    clear();
}

Formula Formula::empty()
{
    static Formula f;
    return f;
}

Formula::Formula(const Formula &other)

    = default;

// Destructor

Formula::~Formula() = default;

const CellBase &Formula::cell() const
{
    return d->cell;
}

SheetBase *Formula::sheet() const
{
    return d->sheet;
}

bool Formula::isEmpty() const
{
    return d->expression.isEmpty();
}

// Sets a new expression for this formula.
// note that both the real lex and parse processes will happen later on
// when needed (i.e. "lazy parse"), for example during formula evaluation.

void Formula::setExpression(const QString &expr)
{
    d->expression = expr;
    // For unavailable external documents, retain the referenced coordinates
    // so metadata-only functions can still evaluate the reference.
    static const QRegularExpression externalRef(u"\\[[^\\]]*#[^.]+\\.([A-Za-z]+\\d+(?::\\.?[A-Za-z]+\\d+)?)\\]"_s);
    d->expression.replace(externalRef, u"\\1"_s);
    // ODF encodes 3D references in brackets; keep the range visible to the
    // scanner so both endpoint sheets reach regionFromName().
    static const QRegularExpression threeD(u"\\[([^\\]]*:[^\\]]*)\\]"_s);
    d->expression.replace(threeD, u"\\1"_s);
    d->dirty = true;
    d->valid = false;
}

// Returns the expression associated with this formula.

QString Formula::expression() const
{
    return d->expression;
}

// Returns the validity of the formula.
// note: empty formula is always invalid.

bool Formula::isValid() const
{
    if (d->dirty) {
        Tokens tokens = scan(d->expression, locale());

        if (tokens.valid())
            compile(tokens);
        else
            d->valid = false;
    }
    return d->valid;
}

// Clears everything, also mark the formula as invalid.

void Formula::clear()
{
    d->expression.clear();
    d->dirty = true;
    d->valid = false;
    d->constants.clear();
    d->codes.clear();
}

Localization *Formula::locale() const
{
    SheetBase *sheet = d->sheet;
    if ((!sheet) && (!d->cell.isNull()))
        sheet = d->cell.sheet();
    return sheet ? sheet->map()->calculationSettings()->locale() : nullptr;
}

// Returns list of token for the expression.
// this triggers again the lexical analysis step. it is however preferable
// (even when there's small performance penalty) because otherwise we need to
// store parsed tokens all the time which serves no good purpose.
Tokens Formula::tokens() const
{
    return scan(d->expression, locale());
}

static bool startsReference(const QChar *p, const QChar *end)
{
    if (p >= end)
        return false;
    return p->isLetter() || p->isDigit() || *p == QChar('$') || *p == QChar('\'');
}

Tokens Formula::scan(const QString &expr, const Localization *locale) const
{
    // parsing state
    enum {
        Start,
        Finish,
        InNumber,
        InDecimal,
        InExpIndicator,
        InExponent,
        InString,
        InIdentifier,
        InCell,
        InRange,
        InSheetOrAreaName,
        InError
    } state;

    // use locale settings if specified
    QString thousand = locale ? locale->thousandsSeparator() : "";
    QString decimal = locale ? locale->decimalSymbol() : ".";

    const QChar *data = expr.constData();

    Tokens tokens;
    if (data->isNull() || *data != QChar('=', 0)) {
        return tokens;
    }
    tokens.reserve(50);

    ++data;
    const QChar *const start = data;
    const QChar *const end = start + expr.length();
    const QChar *tokenStart = data;
    const QChar *cellStart = data;

    state = Start;
    bool parseError = false;

    int length = expr.length() * 1.1; // TODO check if that is needed at all
    QString token(length, QChar());
    token.reserve(length); // needed to not realloc at the resize at the end
    QChar *out = token.data();
    QChar *const outStart = token.data();

    while (state != Finish && data < end) {
        switch (state) {
        case Start:
            tokenStart = data;
            // Whitespaces can be used as intersect-operator for two arrays.
            if (data->isSpace() && !((!tokens.isEmpty()) && (tokens.last().type() == Token::Cell || tokens.last().type() == Token::Range) && [&] {
                    const QChar *p = data;
                    while (p < end && p->isSpace())
                        ++p;
                    return startsReference(p, end);
                }())) {
                ++data;
            }
            // check for number
            else if (data->isDigit()) {
                state = InNumber;
                *out++ = *data++;
            }
            // terminator character
            else if (data->isNull()) {
                state = Finish;
            } else {
                switch (data->unicode()) {
                case '"': // a string ?
                    *out++ = *data++;
                    state = InString;
                    break;
                case '\'': // aposthrophe (') marks sheet name for 3-d cell, e.g 'Sales Q3'!A4, or a named range
                    ++data;
                    state = InSheetOrAreaName;
                    break;
                case '#': // error value?
                    *out++ = *data++;
                    state = InError;
                    break;
                default:
                    // decimal dot ?
                    if (*data == decimal[0]) {
                        *out++ = *data++;
                        state = InDecimal;
                    }
                    // beginning with alphanumeric ?
                    // could be identifier, cell, range, or function...
                    else if (isIdentifier(*data)) {
                        *out++ = *data++;
                        state = InIdentifier;
                    } else {
                        // look for operator match
                        if (parseOperator(data, out)) {
                            token.resize(out - outStart);
                            tokens.append(Token(Token::Operator, token, tokenStart - start));
                            token.resize(length);
                            out = outStart;
                        } else {
                            // not matched an operator, add an Unknown token and remember we had a parse error
                            parseError = true;
                            *out++ = *data++;
                            token.resize(out - outStart);
                            tokens.append(Token(Token::Unknown, token, tokenStart - start));
                            token.resize(length);
                            out = outStart;
                        }
                    }
                    break;
                }
            }
            break;
        case InIdentifier:
            // consume as long as alpha, dollar sign, underscore, or digit
            if (isIdentifier(*data) || data->isDigit()) {
                *out = *data;
                ++out;
                ++data;
            }
            // a '!' ? then this must be sheet name, e.g "Sheet4!", unless the next character is '='
            else if (*data == QChar('.', 0) && (data + 1)->isLetter()) {
                *out++ = *data++;
            } else if (*data == QChar('!', 0) && !(data + 1)->isNull() && *(data + 1) != QChar('=', 0)) {
                *out++ = *data++;
                cellStart = out;
                state = InCell;
            }
            // a '(' ? then this must be a function identifier
            else if (*data == QChar('(', 0)) {
                token.resize(out - outStart);
                tokens.append(Token(Token::Identifier, token, tokenStart - start));
                token.resize(length);
                out = outStart;
                state = Start;
            }
            // we're done with identifier
            else {
                *out = QChar();
                // check for cell reference,  e.g A1, VV123, ...
                if (Util::isCellReference(token)) {
                    // so up to now we've got something like A2 or Sheet2!F4
                    // check for range reference
                    if (*data == QChar(':', 0)) {
                        *out++ = *data++;
                        state = InRange;
                    }
                    // we're done with cell reference
                    else {
                        token.resize(out - outStart);
                        tokens.append(Token(Token::Cell, token, tokenStart - start));
                        token.resize(length);
                        out = outStart;
                        state = Start;
                    }
                } else {
                    token.resize(out - outStart);
                    if (isNamedArea(token)) {
                        tokens.append(Token(Token::Range, token, tokenStart - start));
                    } else {
                        tokens.append(Token(Token::Identifier, token, tokenStart - start));
                    }
                    token.resize(length);
                    out = outStart;
                    state = Start;
                }
            }
            break;
        case InCell:
            // consume as long as alpha, dollar sign, underscore, or digit
            if (isIdentifier(*data) || data->isDigit()) {
                *out++ = *data++;
            } else {
                *out = QChar();
                // check if it's a cell ref like A32, not named area
                if (!Util::isCellReference(token, cellStart - outStart)) {
                    // test failed, means we have something like "Sheet2!TotalSales"
                    // and not "Sheet2!A2"
                    // thus, assume so far that it's a named area
                    token.resize(out - outStart);
                    tokens.append(Token(Token::Range, token, tokenStart - start));
                    token.resize(length);
                    out = outStart;
                    state = Start;
                } else {
                    // so up to now we've got something like A2 or Sheet2!F4
                    // check for range reference
                    if (*data == QChar(':', 0)) {
                        *out++ = *data++;
                        state = InRange;
                    } else {
                        // we're done with cell reference
                        token.resize(out - outStart);
                        tokens.append(Token(Token::Cell, token, tokenStart - start));
                        token.resize(length);
                        out = outStart;
                        state = Start;
                    }
                }
            }
            break;
        case InRange:
            // consume as long as alpha, dollar sign, underscore, digit or !
            if (isIdentifier(*data) || data->isDigit() || *data == QChar('!', 0)) {
                *out++ = *data++;
            }
            // we're done with range reference
            else {
                token.resize(out - outStart);
                tokens.append(Token(Token::Range, token, tokenStart - start));
                token.resize(length);
                out = outStart;
                state = Start;
            }
            break;
        case InSheetOrAreaName:
            // consume until '
            if (data->isNull()) {
                parseError = true;
                token.resize(out - outStart);
                tokens.append(Token(Token::Unknown, '\'' + token + '\'', tokenStart - start));
                state = Start;
            } else if (*data != QChar('\'', 0)) {
                *out++ = *data++;
            } else {
                // eat the aposthrophe itself
                ++data;
                // must be followed by '!' to be sheet name
                if (!data->isNull() && *data == QChar('!', 0)) {
                    *out++ = *data++;
                    cellStart = out;
                    state = InCell;
                } else {
                    token.resize(out - outStart);
                    if (isNamedArea(token)) {
                        tokens.append(Token(Token::Range, token, tokenStart - start));
                    } else {
                        // for compatibility with oocalc (and the openformula spec), don't parse single-quoted
                        // text as an identifier, instead add an Unknown token and remember we had an error
                        parseError = true;
                        tokens.append(Token(Token::Unknown, '\'' + token + '\'', tokenStart - start));
                    }
                    token.resize(length);
                    out = outStart;
                    state = Start;
                }
            }
            break;
        case InNumber:
            // consume as long as it's digit
            if (data->isDigit()) {
                *out++ = *data++;
            }
            // skip thousand separator
            else if (!thousand.isEmpty() && (*data == thousand[0])) {
                ++data;
            }
            // convert decimal separator to '.', also support '.' directly
            // we always support '.' because of bug #98455
            else if ((!decimal.isEmpty() && (*data == decimal[0])) || *data == QChar('.', 0)) {
                *out++ = QChar('.', 0);
                ++data;
                state = InDecimal;
            }
            // exponent ?
            else if (*data == QChar('E', 0) || *data == QChar('e', 0)) {
                *out++ = QChar('E', 0);
                ++data;
                state = InExpIndicator;
            }
            // reference sheet delimiter?
            else if (*data == QChar('!', 0)) {
                *out++ = *data++;
                cellStart = out;
                state = InCell;
            }
            // identifier?
            else if (isIdentifier(*data)) {
                // has to be a sheet or area name then
                *out++ = *data++;
                state = InIdentifier;
            }
            // we're done with integer number
            else {
                token.resize(out - outStart);

                Token::Type ttype = Token::Integer;
                // Is the number too big to be represented as an integer? Use a float instead.
                int64_t token_int = (int64_t)token.toLongLong();
                double token_dbl = (double)token.toDouble();
                if ((double)token_int != token_dbl)
                    ttype = Token::Float;

                tokens.append(Token(ttype, token, tokenStart - start));
                token.resize(length);
                out = outStart;
                state = Start;
            }
            break;
        case InDecimal:
            // consume as long as it's digit
            if (data->isDigit()) {
                *out++ = *data++;
            }
            // exponent ?
            else if (*data == QChar('E', 0) || *data == QChar('e', 0)) {
                *out++ = QChar('E', 0);
                ++data;
                state = InExpIndicator;
            }
            // we're done with floating-point number
            else {
                token.resize(out - outStart);
                tokens.append(Token(Token::Float, token, tokenStart - start));
                token.resize(length);
                out = outStart;
                state = Start;
            }
            break;
        case InExpIndicator:
            // possible + or - right after E, e.g 1.23E+12 or 4.67E-8
            if (*data == QChar('+', 0) || *data == QChar('-', 0)) {
                *out++ = *data++;
            }
            // consume as long as it's digit
            else if (data->isDigit()) {
                *out++ = *data++;
                state = InExponent;
            }
            // invalid thing here
            else {
                parseError = true;
                token.resize(out - outStart);
                tokens.append(Token(Token::Unknown, token, tokenStart - start));
                token.resize(length);
                out = outStart;
                state = Start;
            }
            break;
        case InExponent:
            // consume as long as it's digit
            if (data->isDigit()) {
                *out++ = *data++;
            }
            // we're done with floating-point number
            else {
                token.resize(out - outStart);
                tokens.append(Token(Token::Float, token, tokenStart - start));
                token.resize(length);
                out = outStart;
                state = Start;
            }
            break;
        case InString:
            // consume until "
            if (*data != QChar('"', 0)) {
                *out++ = *data++;
            } else {
                *out++ = *data++;
                // check for escaped ""
                if ((!data->isNull()) && (*data == QChar('"', 0))) {
                    *out++ = *data++;
                } else {
                    token.resize(out - outStart);
                    tokens.append(Token(Token::String, token, tokenStart - start));
                    token.resize(length);
                    out = outStart;
                    state = Start;
                }
            }
            break;
        case InError: {
            ushort c = data->unicode();
            switch (c) {
            case '!':
            case '?':
                // TODO check if there is at least one char that needs to be there
                *out++ = *data++;
                token.resize(out - outStart);
                tokens.append(Token(Token::Error, token, tokenStart - start));
                token.resize(length);
                out = outStart;
                state = Start;
                break;
            case '/':
                *out++ = *data++;
                if (!data->isNull()) {
                    bool error = false;
                    if (*data >= 'A' && *data <= 'Z') {
                        *out++ = *data++;
                    } else if (*data >= '0' && *data <= '9') {
                        *out++ = *data++;
                        if (!data->isNull() && (*data == QChar('!', 0) || *data == QChar('?', 0))) {
                            *out++ = *data++;
                        }
                    } else {
                        error = true;
                    }
                    if (error) {
                        parseError = true;
                        token.resize(out - outStart);
                        tokens.append(Token(Token::Unknown, token, tokenStart - start));
                        token.resize(length);
                        out = outStart;
                        state = Start;
                    } else {
                        token.resize(out - outStart);
                        tokens.append(Token(Token::Error, token, tokenStart - start));
                        token.resize(length);
                        out = outStart;
                        state = Start;
                    }
                }
                break;
            default:
                if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) {
                    *out++ = *data++;
                } else {
                    parseError = true;
                    token.resize(out - outStart);
                    tokens.append(Token(Token::Unknown, token, tokenStart - start));
                    token.resize(length);
                    out = outStart;
                    state = Start;
                }
                break;
            }
        } break;
        default:
            break;
        }
    }

    // parse error if any text remains
    if (data + 1 < end) {
        tokens.append(Token(Token::Unknown, expr.mid(tokenStart - start), tokenStart - start));
        parseError = true;
    }

    for (qsizetype i = 1; i < tokens.size(); ++i) {
        const Token &token = tokens[i];
        if (!token.isIdentifier() || tokens[i - 1].asOperator() != Token::RightPar)
            continue;
        const auto op = matchOperator(token.text());
        if (op == Token::LogicalAnd || op == Token::LogicalOr)
            tokens[i] = Token(Token::Operator, token.text(), token.pos());
    }

    if (parseError)
        tokens.setValid(false);
    return tokens;
}

static int functionArguments(const Tokens &tokens, int firstArgument, QList<QPair<int, int>> &arguments)
{
    int start = firstArgument;
    int depth = 0;
    int end = start;
    for (; end < tokens.size(); ++end) {
        const auto op = tokens[end].asOperator();
        if (depth == 0 && (op == Token::RightPar || op == Token::Semicolon)) {
            arguments.append({start, end});
            start = end + 1;
            if (op == Token::RightPar)
                break;
        } else if (op == Token::LeftPar || op == Token::CurlyBra) {
            ++depth;
        } else if (op == Token::RightPar || op == Token::CurlyKet) {
            --depth;
        }
    }
    return end == tokens.size() ? -1 : end;
}

int Formula::compileLambda(const Tokens &tokens, int firstArgument) const
{
    QList<QPair<int, int>> arguments;
    const int end = functionArguments(tokens, firstArgument, arguments);
    if (end < 0 || arguments.isEmpty() || arguments.size() > 254)
        return -1;

    QStringList parameters;
    for (qsizetype i = 0; i + 1 < arguments.size(); ++i) {
        const auto [begin, finish] = arguments[i];
        if (finish != begin + 1 || !tokens[begin].isIdentifier())
            return -1;
        const QString name = localName(tokens[begin].text());
        if (parameters.contains(name))
            return -1;
        parameters.append(name);
    }

    Tokens bodyTokens;
    for (int i = arguments.last().first; i < arguments.last().second; ++i)
        bodyTokens.append(tokens[i]);
    Formula body(d->sheet, d->cell);
    body.compile(bodyTokens, true);
    if (!body.d->valid)
        return -1;
    d->codes.append(Opcode(Opcode::Lambda, d->lambdas.size()));
    d->lambdas.append({parameters, body});
    return end;
}

// A scalar IF in a lambda must evaluate only the chosen branch for
// recursive functions to reach their base case.
int Formula::compileConditional(const Tokens &tokens, int firstArgument) const
{
    QList<QPair<int, int>> arguments;
    const int end = functionArguments(tokens, firstArgument, arguments);
    if (end < 0 || arguments.size() < 2 || arguments.size() > 3)
        return -1;
    QList<Formula> programs;
    for (const auto &[begin, finish] : arguments) {
        Tokens expression;
        for (int i = begin; i < finish; ++i)
            expression.append(tokens[i]);
        if (expression.isEmpty()) {
            if (programs.isEmpty())
                return -1;
            expression.append(Token(Token::Integer, u"0"_s));
        }
        Formula program(d->sheet, d->cell);
        program.compile(expression, true);
        if (!program.d->valid)
            return -1;
        programs.append(program);
    }
    d->codes.append(Opcode(Opcode::Conditional, d->conditionals.size()));
    d->conditionals.append(programs);
    return end;
}

// LET evaluates each binding once, in order, and makes it visible to
// subsequent bindings and the result expression in this call.
int Formula::compileLet(const Tokens &tokens, int firstArgument, bool inLambda) const
{
    QList<QPair<int, int>> arguments;
    const int end = functionArguments(tokens, firstArgument, arguments);
    if (end < 0)
        return -1;

    const auto appendError = [&] {
        d->constants.append(Value::errorVALUE());
        d->codes.append(Opcode(Opcode::Load, d->constants.size() - 1));
    };
    if (arguments.size() > 253 || arguments.size() % 2 == 0) {
        appendError();
        return end;
    }

    LetProgram program;
    for (qsizetype i = 0; i < arguments.size(); i += 2) {
        const auto [begin, finish] = arguments[i];
        if (i + 1 == arguments.size()) {
            Tokens expression;
            for (int j = begin; j < finish; ++j)
                expression.append(tokens[j]);
            program.body = Formula(d->sheet, d->cell);
            program.body.compile(expression, inLambda);
            if (!program.body.d->valid)
                return -1;
            break;
        }
        if (finish != begin + 1 || !tokens[begin].isIdentifier()) {
            appendError();
            return end;
        }

        const auto [valueStart, valueEnd] = arguments[i + 1];
        Tokens expression;
        for (int j = valueStart; j < valueEnd; ++j)
            expression.append(tokens[j]);
        if (expression.isEmpty())
            expression.append(Token(Token::Integer, u"0"_s));

        Formula binding(d->sheet, d->cell);
        binding.compile(expression, inLambda);
        if (!binding.d->valid)
            return -1;
        program.bindings.append({localName(tokens[begin].text()), binding});
    }
    d->codes.append(Opcode(Opcode::Let, d->lets.size()));
    d->lets.append(std::move(program));
    return end;
}

// will affect: dirty, valid, codes, constants
void Formula::compile(const Tokens &tokens, bool inLambda) const
{
    // initialize variables
    d->dirty = false;
    d->valid = false;
    d->codes.clear();
    d->constants.clear();
    d->lets.clear();
    d->lambdas.clear();
    d->conditionals.clear();

    // sanity check
    if (tokens.count() == 0)
        return;

    TokenStack syntaxStack;
    QStack<int> argStack;
    unsigned argCount = 1;

    for (int i = 0; i <= tokens.count(); i++) {
        // helper token: InvalidOp is end-of-formula
        Token token = (i < tokens.count()) ? tokens[i] : Token(Token::Operator);
        Token::Type tokenType = token.type();
        if (token.isCell() && d->sheet && !d->sheet->map()->namedExpression(token.text()).expression.isEmpty()) {
            token = Token(Token::Identifier, token.text(), token.pos());
            tokenType = Token::Identifier;
        }

        // unknown token is invalid
        if (tokenType == Token::Unknown)
            break;

        // are we entering a function ?
        // if stack already has: id (
        if (syntaxStack.itemCount() >= 2) {
            Token par = syntaxStack.top();
            Token id = syntaxStack.top(1);
            if (par.asOperator() == Token::LeftPar)
                if (id.isIdentifier()) {
                    argStack.push(argCount);
                    argCount = 1;
                }
        }

#ifdef CALLIGRA_SHEETS_INLINE_ARRAYS
        // are we entering an inline array ?
        // if stack already has: {
        if (syntaxStack.itemCount() >= 1) {
            Token bra = syntaxStack.top();
            if (bra.asOperator() == Token::CurlyBra) {
                argStack.push(argCount);
                argStack.push(1); // row count
                argCount = 1;
            }
        }
#endif

        // for constants, push immediately to stack
        // generate code to load from a constant
        if ((tokenType == Token::Integer) || (tokenType == Token::Float) || (tokenType == Token::String) || (tokenType == Token::Boolean)
            || (tokenType == Token::Error)) {
            syntaxStack.push(token);
            d->constants.append(tokenAsValue(token));
            d->codes.append(Opcode(Opcode::Load, d->constants.count() - 1));
        }

        if (token.isIdentifier() && i + 1 < tokens.size() && tokens[i + 1].asOperator() == Token::LeftPar) {
            QString name = token.text().toUpper();
            constexpr auto microsoftPrefix = "COM.MICROSOFT."_L1;
            if (name.startsWith(microsoftPrefix))
                name.remove(0, microsoftPrefix.size());
            if (name == u"LET"_s || name == u"LAMBDA"_s || (inLambda && name == u"IF"_s)) {
                int end;
                if (name == u"LET"_s)
                    end = compileLet(tokens, i + 2, inLambda);
                else if (name == u"LAMBDA"_s)
                    end = compileLambda(tokens, i + 2);
                else
                    end = compileConditional(tokens, i + 2);
                if (end < 0)
                    return;
                syntaxStack.push(Token(Token::Integer));
                i = end;
                continue;
            }
        }

        // for cell, range, or identifier, push immediately to stack
        // generate code to load from reference
        if ((tokenType == Token::Cell) || (tokenType == Token::Range) || (tokenType == Token::Identifier)) {
            syntaxStack.push(token);
            d->constants.append(Value(token.text()));
            if (tokenType == Token::Cell)
                d->codes.append(Opcode(Opcode::Cell, d->constants.count() - 1));
            else if (tokenType == Token::Range)
                d->codes.append(Opcode(Opcode::Range, d->constants.count() - 1));
            else if (i + 1 < tokens.size() && tokens[i + 1].asOperator() == Token::LeftPar)
                d->codes.append(Opcode(Opcode::Load, d->constants.count() - 1));
            else
                d->codes.append(Opcode(Opcode::Ref, d->constants.count() - 1));
        }

        // special case for percentage
        if (tokenType == Token::Operator)
            if (token.asOperator() == Token::Percent)
                if (syntaxStack.itemCount() >= 1)
                    if (!syntaxStack.top().isOperator()) {
                        d->constants.append(Value(0.01));
                        d->codes.append(Opcode(Opcode::Load, d->constants.count() - 1));
                        d->codes.append(Opcode(Opcode::Mul));
                    }

        // for any other operator, try to apply all parsing rules
        if (tokenType == Token::Operator)
            if (token.asOperator() != Token::Percent) {
                // repeat until no more rule applies
                for (;;) {
                    bool ruleFound = false;

                    // rule for a leading empty function argument, if token is ;
                    // id ( ; -> id ( arg
                    if (!ruleFound)
                        if (syntaxStack.itemCount() >= 2)
                            if (token.asOperator() == Token::Semicolon) {
                                Token par = syntaxStack.top();
                                Token id = syntaxStack.top(1);
                                if (par.asOperator() == Token::LeftPar)
                                    if (id.isIdentifier()) {
                                        ruleFound = true;
                                        syntaxStack.push(Token(Token::Integer));
                                        d->constants.append(Value::null());
                                        d->codes.append(Opcode(Opcode::Load, d->constants.count() - 1));
                                    }
                            }

                    // rule for function arguments, if token is ; or )
                    // id ( arg1 ; arg2 -> id ( arg
                    if (!ruleFound)
                        if (syntaxStack.itemCount() >= 5)
                            if ((token.asOperator() == Token::RightPar) || (token.asOperator() == Token::Semicolon)) {
                                Token arg2 = syntaxStack.top();
                                Token sep = syntaxStack.top(1);
                                Token arg1 = syntaxStack.top(2);
                                Token par = syntaxStack.top(3);
                                Token id = syntaxStack.top(4);
                                if (!arg2.isOperator())
                                    if (sep.asOperator() == Token::Semicolon)
                                        if (!arg1.isOperator())
                                            if (par.asOperator() == Token::LeftPar)
                                                if (id.isIdentifier()) {
                                                    ruleFound = true;
                                                    syntaxStack.pop();
                                                    syntaxStack.pop();
                                                    argCount++;
                                                }
                            }

                    // rule for empty function arguments, if token is ; or )
                    // id ( arg ; -> id ( arg
                    if (!ruleFound)
                        if (syntaxStack.itemCount() >= 4)
                            if ((token.asOperator() == Token::RightPar) || (token.asOperator() == Token::Semicolon)) {
                                Token sep = syntaxStack.top();
                                Token arg = syntaxStack.top(1);
                                Token par = syntaxStack.top(2);
                                Token id = syntaxStack.top(3);
                                if (sep.asOperator() == Token::Semicolon)
                                    if (!arg.isOperator())
                                        if (par.asOperator() == Token::LeftPar)
                                            if (id.isIdentifier()) {
                                                ruleFound = true;
                                                syntaxStack.pop();
                                                d->constants.append(Value::null());
                                                d->codes.append(Opcode(Opcode::Load, d->constants.count() - 1));
                                                argCount++;
                                            }
                            }

                    // rule for function last argument:
                    //  id ( arg ) -> arg
                    if (!ruleFound)
                        if (syntaxStack.itemCount() >= 4) {
                            Token par2 = syntaxStack.top();
                            Token arg = syntaxStack.top(1);
                            Token par1 = syntaxStack.top(2);
                            Token id = syntaxStack.top(3);
                            if (par2.asOperator() == Token::RightPar)
                                if (!arg.isOperator())
                                    if (par1.asOperator() == Token::LeftPar)
                                        if (id.isIdentifier()) {
                                            ruleFound = true;
                                            syntaxStack.pop();
                                            syntaxStack.pop();
                                            syntaxStack.pop();
                                            syntaxStack.pop();
                                            syntaxStack.push(arg);
                                            d->codes.append(Opcode(Opcode::Function, argCount));
                                            Q_ASSERT(!argStack.empty());
                                            argCount = argStack.empty() ? 0 : argStack.pop();
                                        }
                        }

                    // rule for function call with parentheses, but without argument
                    // e.g. "2*PI()"
                    if (!ruleFound)
                        if (syntaxStack.itemCount() >= 3) {
                            Token par2 = syntaxStack.top();
                            Token par1 = syntaxStack.top(1);
                            Token id = syntaxStack.top(2);
                            if (par2.asOperator() == Token::RightPar)
                                if (par1.asOperator() == Token::LeftPar)
                                    if (id.isIdentifier()) {
                                        ruleFound = true;
                                        syntaxStack.pop();
                                        syntaxStack.pop();
                                        syntaxStack.pop();
                                        syntaxStack.push(Token(Token::Integer));
                                        d->codes.append(Opcode(Opcode::Function, 0));
                                        Q_ASSERT(!argStack.empty());
                                        argCount = argStack.empty() ? 0 : argStack.pop();
                                    }
                        }

#ifdef CALLIGRA_SHEETS_INLINE_ARRAYS
                    // rule for inline array elements, if token is ; or | or }
                    // { arg1 ; arg2 -> { arg
                    if (!ruleFound)
                        if (syntaxStack.itemCount() >= 4)
                            if ((token.asOperator() == Token::Semicolon) || (token.asOperator() == Token::CurlyKet) || (token.asOperator() == Token::Pipe)) {
                                Token arg2 = syntaxStack.top();
                                Token sep = syntaxStack.top(1);
                                Token arg1 = syntaxStack.top(2);
                                Token bra = syntaxStack.top(3);
                                if (!arg2.isOperator())
                                    if (sep.asOperator() == Token::Semicolon)
                                        if (!arg1.isOperator())
                                            if (bra.asOperator() == Token::CurlyBra) {
                                                ruleFound = true;
                                                syntaxStack.pop();
                                                syntaxStack.pop();
                                                argCount++;
                                            }
                            }

                    // rule for last array row element, if token is ; or | or }
                    //  { arg1 | arg2 -> { arg
                    if (!ruleFound)
                        if (syntaxStack.itemCount() >= 4)
                            if ((token.asOperator() == Token::Semicolon) || (token.asOperator() == Token::CurlyKet) || (token.asOperator() == Token::Pipe)) {
                                Token arg2 = syntaxStack.top();
                                Token sep = syntaxStack.top(1);
                                Token arg1 = syntaxStack.top(2);
                                Token bra = syntaxStack.top(3);
                                if (!arg2.isOperator())
                                    if (sep.asOperator() == Token::Pipe)
                                        if (!arg1.isOperator())
                                            if (bra.asOperator() == Token::CurlyBra) {
                                                ruleFound = true;
                                                syntaxStack.pop();
                                                syntaxStack.pop();
                                                int rowCount = argStack.pop();
                                                argStack.push(++rowCount);
                                                argCount = 1;
                                            }
                            }

                    // rule for last array element:
                    //  { arg } -> arg
                    if (!ruleFound)
                        if (syntaxStack.itemCount() >= 3) {
                            Token ket = syntaxStack.top();
                            Token arg = syntaxStack.top(1);
                            Token bra = syntaxStack.top(2);
                            if (ket.asOperator() == Token::CurlyKet)
                                if (!arg.isOperator())
                                    if (bra.asOperator() == Token::CurlyBra) {
                                        ruleFound = true;
                                        syntaxStack.pop();
                                        syntaxStack.pop();
                                        syntaxStack.pop();
                                        syntaxStack.push(arg);
                                        const int rowCount = argStack.pop();
                                        d->constants.append(Value((int)argCount)); // cols
                                        d->constants.append(Value(rowCount));
                                        d->codes.append(Opcode(Opcode::Array, d->constants.count() - 2));
                                        Q_ASSERT(!argStack.empty());
                                        argCount = argStack.empty() ? 0 : argStack.pop();
                                    }
                        }
#endif
                    // rule for parenthesis:  ( Y ) -> Y
                    if (!ruleFound)
                        if (syntaxStack.itemCount() >= 3) {
                            Token right = syntaxStack.top();
                            Token y = syntaxStack.top(1);
                            Token left = syntaxStack.top(2);
                            if (right.isOperator())
                                if (!y.isOperator())
                                    if (left.isOperator())
                                        if (right.asOperator() == Token::RightPar)
                                            if (left.asOperator() == Token::LeftPar) {
                                                ruleFound = true;
                                                syntaxStack.pop();
                                                syntaxStack.pop();
                                                syntaxStack.pop();
                                                syntaxStack.push(y);
                                            }
                        }

                    // rule for binary operator:  A (op) B -> A
                    // conditions: precedence of op >= precedence of token
                    // action: push (op) to result
                    // e.g. "A * B" becomes 'A' if token is operator '+'
                    if (!ruleFound)
                        if (syntaxStack.itemCount() >= 3) {
                            Token b = syntaxStack.top();
                            Token op = syntaxStack.top(1);
                            Token a = syntaxStack.top(2);
                            if (!a.isOperator())
                                if (!b.isOperator())
                                    if (op.isOperator())
                                        if (token.asOperator() != Token::LeftPar)
                                            if (opPrecedence(op.asOperator()) >= opPrecedence(token.asOperator())) {
                                                ruleFound = true;
                                                syntaxStack.pop();
                                                syntaxStack.pop();
                                                syntaxStack.pop();
                                                syntaxStack.push(b);
                                                switch (op.asOperator()) {
                                                    // simple binary operations
                                                case Token::Plus:
                                                    d->codes.append(Opcode::Add);
                                                    break;
                                                case Token::Minus:
                                                    d->codes.append(Opcode::Sub);
                                                    break;
                                                case Token::Asterisk:
                                                    d->codes.append(Opcode::Mul);
                                                    break;
                                                case Token::Slash:
                                                    d->codes.append(Opcode::Div);
                                                    break;
                                                case Token::Caret:
                                                    d->codes.append(Opcode::Pow);
                                                    break;
                                                case Token::Ampersand:
                                                    d->codes.append(Opcode::Concat);
                                                    break;
                                                case Token::Intersect:
                                                    d->codes.append(Opcode::Intersect);
                                                    break;
                                                case Token::Union:
                                                    d->codes.append(Opcode::Union);
                                                    break;
                                                case Token::RangeSeparator:
                                                    d->codes.append(Opcode::MakeRange);
                                                    break;

                                                case Token::LogicalAnd:
                                                    d->codes.append(Opcode::LogicalAnd);
                                                    break;
                                                case Token::LogicalOr:
                                                    d->codes.append(Opcode::LogicalOr);
                                                    break;

                                                    // simple value comparisons
                                                case Token::Equal:
                                                    d->codes.append(Opcode::Equal);
                                                    break;
                                                case Token::Less:
                                                    d->codes.append(Opcode::Less);
                                                    break;
                                                case Token::Greater:
                                                    d->codes.append(Opcode::Greater);
                                                    break;

                                                    // NotEqual is Equal, followed by Not
                                                case Token::NotEqual:
                                                    d->codes.append(Opcode::Equal);
                                                    d->codes.append(Opcode::Not);
                                                    break;

                                                    // LessOrEqual is Greater, followed by Not
                                                case Token::LessEqual:
                                                    d->codes.append(Opcode::Greater);
                                                    d->codes.append(Opcode::Not);
                                                    break;

                                                    // GreaterOrEqual is Less, followed by Not
                                                case Token::GreaterEqual:
                                                    d->codes.append(Opcode::Less);
                                                    d->codes.append(Opcode::Not);
                                                    break;
                                                default:
                                                    break;
                                                };
                                            }
                        }

                    // rule for unary operator:  (op1) (op2) X -> (op1) X
                    // conditions: op2 is unary, token is not '('
                    // action: push (op2) to result
                    // e.g.  "* - 2" becomes '*'
                    if (!ruleFound)
                        if (token.asOperator() != Token::LeftPar)
                            if (syntaxStack.itemCount() >= 3) {
                                Token x = syntaxStack.top();
                                Token op2 = syntaxStack.top(1);
                                Token op1 = syntaxStack.top(2);
                                if (!x.isOperator())
                                    if (op1.isOperator())
                                        if (op2.isOperator())
                                            if ((op2.asOperator() == Token::Plus) || (op2.asOperator() == Token::Minus)) {
                                                ruleFound = true;
                                                syntaxStack.pop();
                                                syntaxStack.pop();
                                                syntaxStack.push(x);
                                                if (op2.asOperator() == Token::Minus)
                                                    d->codes.append(Opcode(Opcode::Neg));
                                            }
                            }

                    // auxiliary rule for unary operator:  (op) X -> X
                    // conditions: op is unary, op is first in syntax stack, token is not '('
                    // action: push (op) to result
                    if (!ruleFound)
                        if (token.asOperator() != Token::LeftPar)
                            if (syntaxStack.itemCount() == 2) {
                                Token x = syntaxStack.top();
                                Token op = syntaxStack.top(1);
                                if (!x.isOperator())
                                    if (op.isOperator())
                                        if ((op.asOperator() == Token::Plus) || (op.asOperator() == Token::Minus)) {
                                            ruleFound = true;
                                            syntaxStack.pop();
                                            syntaxStack.pop();
                                            syntaxStack.push(x);
                                            if (op.asOperator() == Token::Minus)
                                                d->codes.append(Opcode(Opcode::Neg));
                                        }
                            }

                    if (!ruleFound)
                        break;
                }

                // A parenthesized argument list can also call the value
                // produced by the preceding expression, as in LAMBDA(...)(3).
                if (token.asOperator() == Token::LeftPar && i > 0 && tokens[i - 1].asOperator() == Token::RightPar && syntaxStack.itemCount()
                    && !syntaxStack.top().isOperator()) {
                    syntaxStack.pop();
                    syntaxStack.push(Token(Token::Identifier));
                }

                // can't apply rules anymore, push the token
                if (token.asOperator() != Token::Percent)
                    syntaxStack.push(token);
            }
    }

    // syntaxStack must left only one operand and end-of-formula (i.e. InvalidOp)
    d->valid = false;
    if (syntaxStack.itemCount() == 2)
        if (syntaxStack.top().isOperator())
            if (syntaxStack.top().asOperator() == Token::InvalidOp)
                if (!syntaxStack.top(1).isOperator())
                    d->valid = true;

    // bad parsing ? clean-up everything
    if (!d->valid) {
        d->constants.clear();
        d->codes.clear();
    }
}

bool Formula::isNamedArea(const QString &expr) const
{
    return d->sheet ? d->sheet->map()->isNamedArea(expr) : false;
}

// Evaluates the formula, returns the result.

// evaluate the cellIndirections
Value Formula::eval(CellIndirection cellIndirections) const
{
    QHash<CellBase, Value> values;
    Value result = evalRecursive(cellIndirections, values);
    const bool directCellReference = d->codes.size() == 1 && d->codes.constFirst().type == Opcode::Cell;
    return directCellReference && result.isEmpty() && result.isReference() ? Value(0) : result;
}

// We need to unroll arrays.
Value Formula::Private::valueOrElement(FuncExtra &fe, const stackEntry &entry) const
{
    const Value &v = entry.val;
    const Region &region = entry.reg;
    if (!v.isArray())
        return v;
    if (!region.isValid())
        return v;

    // Range - only the first one is supported.
    QPoint topLeft = region.firstRange().topLeft();
    int x = fe.mycol - topLeft.x();
    int y = fe.myrow - topLeft.y();
    if ((x >= 0) && (x < (int)v.columns()) && (y >= 0) && (y < (int)v.rows()))
        return v.element(x, y);
    return Value::errorVALUE();
}

// Arithmetic operators reject non-numeric values, unlike functions such as SUM.
Value numericOrError(const ValueConverter *converter, const Value &v)
{
    if (v.isArray()) {
        Value result(Value::Array);
        for (unsigned row = 0; row < v.rows(); ++row) {
            for (unsigned col = 0; col < v.columns(); ++col) {
                const Value element = v.element(col, row);
                result.setElement(col, row, element.isString() && element.asString().isEmpty() ? Value::errorVALUE() : numericOrError(converter, element));
            }
        }
        return result;
    }
    switch (v.type()) {
    case Value::Empty:
    case Value::Boolean:
    case Value::Integer:
    case Value::Float:
    case Value::Complex:
    case Value::Error:
        return v;
    case Value::String: {
        if (v.asString().isEmpty())
            return v;
        bool ok;
        converter->asNumeric(v, &ok);
        if (ok)
            return v;
    } break;
    case Value::Array:
    case Value::CellRange:
        return v;
    }
    return Value::errorVALUE();
}

static Value compareValues(ValueCalc *calc, const Value &a, const Value &b, int op)
{
    if (a.isArray() || b.isArray()) {
        Value result(Value::Array);
        const unsigned rows = qMax(a.rows(), b.rows());
        const unsigned cols = qMax(a.columns(), b.columns());
        for (unsigned row = 0; row < rows; ++row)
            for (unsigned col = 0; col < cols; ++col)
                result.setElement(col, row, compareValues(calc, a.element(col, row), b.element(col, row), op));
        return result;
    }
    if (a.isError())
        return a;
    if (b.isError())
        return b;
    const Value left = a.isEmpty() && b.isNumber() ? Value(0) : a;
    const Value right = b.isEmpty() && a.isNumber() ? Value(0) : b;
    bool value = false;
    switch (op) {
    case 0:
        value = calc->naturalEqual(left, right, calc->settings()->caseSensitiveComparisons());
        break;
    case 1:
        value = calc->naturalLower(left, right, calc->settings()->caseSensitiveComparisons());
        break;
    default:
        value = calc->naturalGreater(left, right, calc->settings()->caseSensitiveComparisons());
        break;
    }
    return Value(value);
}

Value Formula::evalRecursive(CellIndirection cellIndirections, QHash<CellBase, Value> &values) const
{
    const Value result = evalProgram(std::move(cellIndirections), values, {}).val;
    return result.isArray() && result.columns() == 1 && result.rows() == 1 ? result.element(0, 0) : result;
}

stackEntry Formula::evalProgram(CellIndirection cellIndirections, QHash<CellBase, Value> &values, FormulaEvaluationContext context) const
{
    QStack<stackEntry> stack;
    auto &localScopes = context.scopes;
    stackEntry entry;
    int index;
    Value val1, val2;
    QString c;
    QVector<Value> args;

    std::unique_ptr<MapBase> temporaryMap;
    const MapBase *map = d->sheet ? d->sheet->map() : (temporaryMap = std::make_unique<MapBase>()).get();
    const ValueConverter *converter = map->converter();
    ValueCalc *calc = map->calc();

    if (context.callDepth >= 128)
        return Value::errorNUM();

    const auto resolveLocal = [&](const QString &name) -> const stackEntry * {
        const QString normalized = localName(name);
        for (auto scope = localScopes.crbegin(); scope != localScopes.crend(); ++scope) {
            const auto local = scope->constFind(normalized);
            if (local != scope->cend())
                return &local.value();
        }
        return nullptr;
    };
    const auto resolveNamed = [&](const QString &name) -> stackEntry {
        const auto named = map->namedExpression(name);
        if (named.expression.isEmpty())
            return Value::errorNAME();
        const Region base = map->regionFromName(named.baseCell, d->sheet);
        SheetBase *sheet = base.isValid() && base.firstSheet() ? base.firstSheet() : d->sheet;
        const CellBase cell = sheet && base.isValid() ? CellBase(sheet, base.firstRange().topLeft()) : d->cell;
        Formula formula(sheet, cell);
        formula.setExpression(named.expression);
        return formula.evalProgram(cellIndirections, values, {{}, context.callDepth + 1});
    };

    QSharedPointer<Function> function;
    FuncExtra fe;
    fe.mycol = fe.myrow = 0;
    if (!d->cell.isNull()) {
        fe.mycol = d->cell.column();
        fe.myrow = d->cell.row();
    }

    if (d->dirty) {
        Tokens tokens = scan(d->expression, locale());
        d->valid = tokens.valid();
        if (tokens.valid())
            compile(tokens);
    }

    if (!d->valid)
        return Value::errorPARSE();

    for (int pc = 0; pc < d->codes.count(); pc++) {
        Value ret; // for the function caller
        Opcode &opcode = d->codes[pc];
        index = opcode.index;
        switch (opcode.type) {
            // no operation
        case Opcode::Nop:
            break;

            // load a constant, push to stack
        case Opcode::Load:
            entry.reset();
            entry.val = d->constants[index];
            stack.push(entry);
            break;

            // unary operation
        case Opcode::Neg:
            entry.reset();
            entry.val = d->valueOrElement(fe, stack.pop());
            if (!entry.val.isError()) // do nothing if we got an error
                entry.val = calc->mul(entry.val, -1);
            stack.push(entry);
            break;

            // binary operation: take two values from stack, do the operation,
            // push the result to stack
        case Opcode::Add:
            entry.reset();
            val2 = numericOrError(converter, stack.pop().val);
            val1 = numericOrError(converter, stack.pop().val);
            val2 = val1.isArray() || val2.isArray() ? calc->twoArrayMap(val1, &ValueCalc::add, val2) : calc->add(val1, val2);
            entry.reset();
            entry.val = val2;
            stack.push(entry);
            break;

        case Opcode::Sub:
            val2 = numericOrError(converter, d->valueOrElement(fe, stack.pop()));
            val1 = numericOrError(converter, d->valueOrElement(fe, stack.pop()));
            val2 = calc->sub(val1, val2);
            entry.reset();
            entry.val = val2;
            stack.push(entry);
            break;

        case Opcode::Mul: {
            val2 = numericOrError(converter, stack.pop().val);
            val1 = numericOrError(converter, stack.pop().val);
            val2 = val1.isArray() || val2.isArray() ? calc->twoArrayMap(val1, &ValueCalc::mul, val2) : calc->mul(val1, val2);
            entry.reset();
            entry.val = val2;
            stack.push(entry);
            break;
        }

        case Opcode::Div:
            val2 = numericOrError(converter, stack.pop().val);
            val1 = numericOrError(converter, stack.pop().val);
            val2 = val1.isArray() || val2.isArray() ? calc->twoArrayMap(val1, &ValueCalc::div, val2) : calc->div(val1, val2);
            entry.reset();
            entry.val = val2;
            stack.push(entry);
            break;

        case Opcode::Pow:
            val2 = numericOrError(converter, stack.pop().val);
            val1 = numericOrError(converter, stack.pop().val);
            val2 = val1.isArray() || val2.isArray() ? calc->twoArrayMap(val1, &ValueCalc::pow, val2) : calc->pow(val1, val2);
            entry.reset();
            entry.val = val2;
            stack.push(entry);
            break;

        // string concatenation
        case Opcode::Concat:
            val1 = stack.pop().val;
            val2 = stack.pop().val;
            if (val1.isError() || val2.isError()) {
                val1 = Value::errorVALUE();
            } else {
                val1 = converter->asString(val1);
                val2 = converter->asString(val2);
                if (val1.isError() || val2.isError()) {
                    val1 = Value::errorVALUE();
                } else {
                    val1 = Value(val2.asString().append(val1.asString()));
                }
            }
            entry.reset();
            entry.val = val1;
            stack.push(entry);
            break;

            // array intersection
        case Opcode::Intersect: {
            Region r2 = stack.pop().reg;
            Region r1 = stack.pop().reg;
            if (!r1.isValid() || !r2.isValid()) {
                val1 = Value::errorNULL();
            } else {
                Region r = r1.intersected(r2);
                QRect rect = r.boundingRect();
                CellBase cell;
                if (rect.top() == rect.bottom() && rect.left() == rect.right())
                    // a single cell: no disambiguation needed
                    cell = CellBase(r.firstSheet(), rect.left(), rect.top());
                else if (rect.top() == rect.bottom())
                    // a whole row: pick this formula's own column out of it
                    cell = CellBase(r.firstSheet(), fe.mycol, rect.top());
                else if (rect.left() == rect.right())
                    // a whole column: pick this formula's own row out of it
                    cell = CellBase(r.firstSheet(), rect.left(), fe.myrow);
                if (cell.isNull())
                    val1 = Value::errorNULL();
                else if (cell.isEmpty())
                    val1 = Value::errorNULL();
                else
                    val1 = cell.value();
            }
            entry.reset();
            entry.val = val1;
            stack.push(entry);
        } break;

            // region union
        case Opcode::Union: {
            const Region r2 = stack.pop().reg;
            Region r = stack.pop().reg;
            entry.reset();
            if (!r.isValid() || !r2.isValid()) {
                val1 = Value::errorVALUE();
                r = Region();
            } else {
                r.add(r2);
                val1 = r.firstSheet()->cellStorage()->valueRegion(r);
                // store the reference, so we can use it within functions (not entirely correct)
                entry.col1 = r.boundingRect().left();
                entry.row1 = r.boundingRect().top();
                entry.col2 = r.boundingRect().right();
                entry.row2 = r.boundingRect().bottom();
            }
            entry.val = val1;
            entry.reg = r;
            stack.push(entry);
        } break;

        case Opcode::MakeRange: {
            const stackEntry right = stack.pop();
            const stackEntry left = stack.pop();
            entry.reset();
            if ((!left.reg.isValid() && left.val.isString()) || (!right.reg.isValid() && right.val.isString())) {
                entry.val = Value::errorNAME();
            } else if (!left.reg.isValid() && left.val.isError()) {
                entry.val = left.val;
            } else if (!right.reg.isValid() && right.val.isError()) {
                entry.val = right.val;
            } else if (!left.reg.isValid() || !right.reg.isValid() || !left.reg.firstSheet() || left.reg.firstSheet() != right.reg.firstSheet()) {
                entry.val = Value::errorREF();
            } else {
                const QRect rect = left.reg.boundingRect().united(right.reg.boundingRect());
                entry.col1 = rect.left();
                entry.col2 = rect.right();
                entry.row1 = rect.top();
                entry.row2 = rect.bottom();
                entry.reg = Region(rect, left.reg.firstSheet());
                entry.val = left.reg.firstSheet()->cellStorage()->valueRegion(entry.reg);
            }
            stack.push(entry);
            break;
        }

            // logical not
        case Opcode::Not:
            val1 = d->valueOrElement(fe, stack.pop());
            if (!val1.isError()) {
                val1 = converter->asBoolean(val1);
                if (val1.isError())
                    val1 = Value::errorVALUE();
                else
                    val1 = Value(!val1.asBoolean());
            }
            entry.reset();
            entry.val = val1;
            stack.push(entry);
            break;

        case Opcode::Equal:
        case Opcode::Less:
        case Opcode::Greater: {
            const Value right = stack.pop().val;
            const Value left = stack.pop().val;
            entry.reset();
            entry.val = compareValues(calc, left, right, opcode.type - Opcode::Equal);
            stack.push(entry);
            break;
        }

        // cell in a sheet
        case Opcode::Cell: {
            c = d->constants[index].asString();
            val1 = Value::empty();
            entry.reset();

            Region region = map->regionFromName(c, d->sheet);
            if (!region.isValid()) {
                val1 = Value::errorREF();
                static const QRegularExpression rangePattern(u"([A-Za-z]+\\d+):[^:]*([A-Za-z]+\\d+)"_s);
                const auto match = rangePattern.match(c);
                if (match.hasMatch()) {
                    const Region::Point first(match.captured(1));
                    const Region::Point last(match.captured(2));
                    if (first.isValid() && last.isValid()) {
                        entry.col1 = first.pos().x();
                        entry.row1 = first.pos().y();
                        entry.col2 = last.pos().x();
                        entry.row2 = last.pos().y();
                        entry.reg = Region(QRect(first.pos(), last.pos()), d->sheet);
                        val1 = Value(Value::Array);
                    }
                }
            } else if (region.isSingular()) {
                const QPoint position = region.firstRange().topLeft();
                if (cellIndirections.isEmpty())
                    val1 = CellBase(region.firstSheet(), position).value();
                else {
                    CellBase cell(region.firstSheet(), position);
                    cell = cellIndirections.value(cell, cell);
                    if (values.contains(cell))
                        val1 = values.value(cell);
                    else {
                        values[cell] = Value::errorCIRCLE();
                        if (cell.isFormula())
                            val1 = cell.formula().evalRecursive(cellIndirections, values);
                        else
                            val1 = cell.value();
                        values[cell] = val1;
                    }
                }
                if (val1.isEmpty()) {
                    val1.setReference();
                }
                // store the reference, so we can use it within functions
                entry.col1 = entry.col2 = position.x();
                entry.row1 = entry.row2 = position.y();
                entry.reg = region;
            } else {
                val1 = region.firstSheet()->cellStorage()->valueRegion(region);
                entry.col1 = region.firstRange().left();
                entry.row1 = region.firstRange().top();
                entry.col2 = region.firstRange().right();
                entry.row2 = region.firstRange().bottom();
                entry.reg = region;
            }
            entry.val = val1;
            stack.push(entry);
        } break;

        // selected range in a sheet
        case Opcode::Range: {
            c = d->constants[index].asString();
            val1 = Value::empty();
            entry.reset();

            Region region = map->regionFromName(c, d->sheet);
            if (region.isValid()) {
                val1 = region.firstSheet()->cellStorage()->valueRegion(region);
                // store the reference, so we can use it within functions
                entry.col1 = region.firstRange().left();
                entry.row1 = region.firstRange().top();
                entry.col2 = region.firstRange().right();
                entry.row2 = region.firstRange().bottom();
                entry.reg = region;
            } else {
                // Keep the dimensions of unresolved external ranges so
                // metadata-only functions such as ROW can still evaluate.
                static const QRegularExpression rangePattern(u"([A-Za-z]+\\d+):[^:]*([A-Za-z]+\\d+)"_s);
                const auto match = rangePattern.match(c);
                if (match.hasMatch()) {
                    const Region::Point first(match.captured(1));
                    const Region::Point last(match.captured(2));
                    if (first.isValid() && last.isValid()) {
                        entry.col1 = first.pos().x();
                        entry.row1 = first.pos().y();
                        entry.col2 = last.pos().x();
                        entry.row2 = last.pos().y();
                        entry.reg = Region(QRect(first.pos(), last.pos()), d->sheet);
                    }
                }
            }

            entry.val = val1; // any array is valid here
            stack.push(entry);
        } break;

        // reference
        case Opcode::Ref: {
            val1 = d->constants[index];
            if (const auto *local = resolveLocal(val1.asString())) {
                stack.push(*local);
                break;
            }
            const auto named = resolveNamed(val1.asString());
            if (named.val != Value::errorNAME()) {
                stack.push(named);
                break;
            }
            if (index >= 0 && index < d->constants.size() && val1.isString() && val1.asString().startsWith(u"undefined"_s, Qt::CaseInsensitive)
                && !FunctionRepository::self()->function(val1.asString())) {
                val1 = Value::errorVALUE();
            }
            entry.reset();
            entry.val = val1;
            stack.push(entry);
            break;
        }

        case Opcode::Lambda: {
            const auto &[parameters, body] = d->lambdas[index];
            entry.reset();
            entry.val = Value::errorVALUE();
            entry.closure = QSharedPointer<FormulaClosure>::create(FormulaClosure{parameters, body, context});
            stack.push(entry);
            break;
        }
        case Opcode::Conditional: {
            const auto &programs = d->conditionals[index];
            const Value condition = programs[0].evalProgram(cellIndirections, values, context).val;
            if (condition.isError()) {
                stack.push(condition);
                break;
            }
            const auto evaluateBranch = [&](qsizetype branch) {
                return branch < programs.size() ? programs[branch].evalProgram(cellIndirections, values, context).val : Value(0);
            };
            const auto ifFunction = FunctionRepository::self()->function(u"IF"_s);
            if (!ifFunction) {
                stack.push(Value::errorNAME());
                break;
            }
            FuncExtra conditionalExtra;
            conditionalExtra.ranges.fill({-1, -1, -1, -1}, 3);
            conditionalExtra.regions.resize(3);
            conditionalExtra.sheet = d->sheet;
            conditionalExtra.myrow = fe.myrow;
            conditionalExtra.mycol = fe.mycol;
            Value whenTrue;
            Value whenFalse;
            if (condition.isArray()) {
                whenTrue = evaluateBranch(1);
                whenFalse = evaluateBranch(2);
            } else {
                if (converter->asBoolean(condition).asBoolean())
                    whenTrue = evaluateBranch(1);
                else
                    whenFalse = evaluateBranch(2);
            }
            stack.push(ifFunction->exec({condition, whenTrue, whenFalse}, calc, &conditionalExtra));
            break;
        }
        case Opcode::Let: {
            const LetProgram &program = d->lets[index];
            FormulaEvaluationContext scope = context;
            scope.scopes.append(QHash<QString, stackEntry>());
            for (const auto &[name, value] : program.bindings) {
                const auto binding = value.evalProgram(cellIndirections, values, scope);
                scope.scopes.last().insert(name, binding);
            }
            stack.push(program.body.evalProgram(cellIndirections, values, std::move(scope)));
            break;
        }
        case Opcode::LogicalAnd:
        case Opcode::LogicalOr: {
            const Value right = converter->asBoolean(stack.pop().val);
            const Value left = converter->asBoolean(stack.pop().val);
            entry.reset();
            if (left.isError())
                entry.val = left;
            else if (right.isError())
                entry.val = right;
            else if (opcode.type == Opcode::LogicalAnd)
                entry.val = Value(left.asBoolean() && right.asBoolean());
            else
                entry.val = Value(left.asBoolean() || right.asBoolean());
            stack.push(entry);
            break;
        }

            // calling function
        case Opcode::Function: {
            if (stack.count() <= index)
                return Value::errorVALUE();

            stackEntry callable = stack.at(stack.size() - index - 1);
            function.clear();
            if (callable.val.isString() && !callable.closure) {
                const QString name = callable.val.asString();
                function = FunctionRepository::self()->function(name);
                if (!function) {
                    if (const auto *local = resolveLocal(name))
                        callable = *local;
                    else
                        callable = resolveNamed(name);
                }
            }
            if (callable.closure) {
                const auto &closure = *callable.closure;
                if (index != closure.parameters.size()) {
                    stack.resize(stack.size() - index - 1);
                    stack.push(Value::errorVALUE());
                    break;
                }
                FormulaEvaluationContext invocation = closure.context;
                invocation.callDepth = context.callDepth + 1;
                QHash<QString, stackEntry> bindings;
                for (int i = index; i > 0; --i)
                    bindings.insert(closure.parameters[i - 1], stack.pop());
                stack.pop();
                invocation.scopes.append(bindings);
                stack.push(closure.body.evalProgram(cellIndirections, values, std::move(invocation)));
                break;
            }

            args.clear();
            fe.ranges.clear();
            fe.ranges.resize(index);
            fe.regions.clear();
            fe.regions.resize(index);
            fe.sheet = d->sheet;
            for (; index; index--) {
                stackEntry e = stack.pop();
                args.insert(args.begin(), e.val);
                // fill the FunctionExtra object
                fe.ranges[index - 1].col1 = e.col1;
                fe.ranges[index - 1].row1 = e.row1;
                fe.ranges[index - 1].col2 = e.col2;
                fe.ranges[index - 1].row2 = e.row2;
                fe.regions[index - 1] = e.reg;
            }

            stack.pop();
            if (!function) {
                val1 = converter->asString(callable.val);
                if (!val1.isError())
                    function = FunctionRepository::self()->function(val1.asString());
            }
            if (!function) {
                stack.push(val1.isError() ? val1 : Value::errorNAME());
                break;
            }

            ret = function->exec(args, calc, &fe);
            entry.reset();
            entry.val = ret;
            if (fe.resultRegion.isValid()) {
                const QRect rect = fe.resultRegion.boundingRect();
                entry.col1 = rect.left();
                entry.col2 = rect.right();
                entry.row1 = rect.top();
                entry.row2 = rect.bottom();
                entry.reg = fe.resultRegion;
            }
            stack.push(entry);
            break;
        }

#ifdef CALLIGRA_SHEETS_INLINE_ARRAYS
            // creating an array
        case Opcode::Array: {
            const int cols = d->constants[index].asInteger();
            const int rows = d->constants[index + 1].asInteger();
            // check if enough array elements are available
            if (stack.count() < cols * rows)
                return Value::errorVALUE();
            Value array(Value::Array);
            for (int row = rows - 1; row >= 0; --row) {
                for (int col = cols - 1; col >= 0; --col) {
                    array.setElement(col, row, stack.pop().val);
                }
            }
            entry.reset();
            entry.val = array;
            stack.push(entry);
            break;
        }
#endif
        default:
            break;
        }
    }

    // more than one value in stack ? unsuccessful execution...
    if (stack.count() != 1)
        return Value::errorVALUE();

    return stack.pop();
}

Formula &Formula::operator=(const Formula &other) = default;

bool Formula::operator==(const Formula &other) const
{
    return (d->expression == other.d->expression);
}

// Debugging aid

QString Formula::dump() const
{
    QString result;

    if (d->dirty) {
        Tokens tokens = scan(d->expression);
        compile(tokens);
    }

    result = QString("Expression: [%1]\n").arg(d->expression);
#if 0
    Value value = eval();
    result.append(QString("Result: %1\n").arg(
                      converter->asString(value).asString()));
#endif

    result.append("  Constants:\n");
    for (int c = 0; c < d->constants.count(); c++) {
        QString vtext;
        Value val = d->constants[c];
        if (val.isString())
            vtext = QString("[%1]").arg(val.asString());
        else if (val.isNumber())
            vtext = QString("%1").arg((double)numToDouble(val.asFloat()));
        else if (val.isBoolean())
            vtext = QString("%1").arg(val.asBoolean() ? "True" : "False");
        else if (val.isError())
            vtext = "error";
        else
            vtext = "???";
        result += QString("    #%1 = %2\n").arg(c).arg(vtext);
    }

    result.append("\n");
    result.append("  Code:\n");
    for (int i = 0; i < d->codes.count(); i++) {
        QString ctext;
        switch (d->codes[i].type) {
        case Opcode::Load:
            ctext = QString("Load #%1").arg(d->codes[i].index);
            break;
        case Opcode::Ref:
            ctext = QString("Ref #%1").arg(d->codes[i].index);
            break;
        case Opcode::Function:
            ctext = QString("Function (%1)").arg(d->codes[i].index);
            break;
        case Opcode::Add:
            ctext = "Add";
            break;
        case Opcode::Sub:
            ctext = "Sub";
            break;
        case Opcode::Mul:
            ctext = "Mul";
            break;
        case Opcode::Div:
            ctext = "Div";
            break;
        case Opcode::Neg:
            ctext = "Neg";
            break;
        case Opcode::Concat:
            ctext = "Concat";
            break;
        case Opcode::Pow:
            ctext = "Pow";
            break;
        case Opcode::Intersect:
            ctext = "Intersect";
            break;
        case Opcode::Equal:
            ctext = "Equal";
            break;
        case Opcode::Not:
            ctext = "Not";
            break;
        case Opcode::Less:
            ctext = "Less";
            break;
        case Opcode::Greater:
            ctext = "Greater";
            break;
        case Opcode::Array:
            ctext = QString("Array (%1x%2)").arg(d->constants[d->codes[i].index].asInteger()).arg(d->constants[d->codes[i].index + 1].asInteger());
            break;
        case Opcode::Let:
            ctext = QStringLiteral("Let");
            break;
        case Opcode::Lambda:
            ctext = QStringLiteral("Lambda");
            break;
        case Opcode::Conditional:
            ctext = QStringLiteral("Conditional");
            break;
        case Opcode::LogicalAnd:
            ctext = QStringLiteral("LogicalAnd");
            break;
        case Opcode::LogicalOr:
            ctext = QStringLiteral("LogicalOr");
            break;
        case Opcode::MakeRange:
            ctext = QStringLiteral("MakeRange");
            break;
        case Opcode::Nop:
            ctext = "Nop";
            break;
        case Opcode::Cell:
            ctext = "Cell";
            break;
        case Opcode::Range:
            ctext = "Range";
            break;
        default:
            ctext = "Unknown";
            break;
        }
        result.append("   ").append(ctext).append("\n");
    }

    return result;
}

// helper function: return true for valid identifier character
bool Formula::isIdentifier(QChar ch)
{
    switch (ch.unicode()) {
    case '_':
    case '$':
    case '.':
        return true;
    default:
        return ch.isLetter();
    }
}

// helper function: return operator of given token text
// e.g. '*' yields Operator::Asterisk, and so on
Token::Op Formula::matchOperator(const QString &text)
{
    Token::Op result = Token::InvalidOp;

    if (text.length() == 1) {
        QChar p = text[0];
        switch (p.unicode()) {
        case '+':
            result = Token::Plus;
            break;
        case '-':
            result = Token::Minus;
            break;
        case '*':
            result = Token::Asterisk;
            break;
        case '/':
            result = Token::Slash;
            break;
        case '^':
            result = Token::Caret;
            break;
        case ',':
            result = Token::Comma;
            break;
        case ';':
            result = Token::Semicolon;
            break;
        case ' ':
            result = Token::Intersect;
            break;
        case '(':
            result = Token::LeftPar;
            break;
        case ')':
            result = Token::RightPar;
            break;
        case '&':
            result = Token::Ampersand;
            break;
        case '=':
            result = Token::Equal;
            break;
        case '<':
            result = Token::Less;
            break;
        case '>':
            result = Token::Greater;
            break;
        case '%':
            result = Token::Percent;
            break;
        case ':':
            result = Token::RangeSeparator;
            break;
        case '~':
            result = Token::Union;
            break;
#ifdef CALLIGRA_SHEETS_INLINE_ARRAYS
        case '{':
            result = Token::CurlyBra;
            break;
        case '}':
            result = Token::CurlyKet;
            break;
        case '|':
            result = Token::Pipe;
            break;
#endif
#ifdef CALLIGRA_SHEETS_UNICODE_OPERATORS
        case 0x2212:
            result = Token::Minus;
            break;
        case 0x00D7:
            result = Token::Asterisk;
            break;
        case 0x00F7:
            result = Token::Slash;
            break;
        case 0x2215:
            result = Token::Slash;
            break;
#endif
        default:
            result = Token::InvalidOp;
            break;
        }
    }

    if (text.compare(u"AND"_s, Qt::CaseInsensitive) == 0)
        return Token::LogicalAnd;
    if (text.compare(u"OR"_s, Qt::CaseInsensitive) == 0)
        return Token::LogicalOr;

    if (text.length() == 2) {
        if (text == "<>")
            result = Token::NotEqual;
        if (text == "!=")
            result = Token::NotEqual;
        if (text == "<=")
            result = Token::LessEqual;
        if (text == ">=")
            result = Token::GreaterEqual;
        if (text == "==")
            result = Token::Equal;
    }

    return result;
}

bool Formula::parseOperator(const QChar *&data, QChar *&out)
{
    bool retval = true;
    switch (data->unicode()) {
    case '+':
    case '-':
    case '*':
    case '/':
    case '^':
    case ',':
    case ';':
    case ' ':
    case '(':
    case ')':
    case '&':
    case '%':
    case '~':
    case ':':
#ifdef CALLIGRA_SHEETS_INLINE_ARRAYS
    case '{':
    case '}':
    case '|':
#endif
#ifdef CALLIGRA_SHEETS_UNICODE_OPERATORS
    case 0x2212:
    case 0x00D7:
    case 0x00F7:
    case 0x2215:
#endif
        *out = *data;
        ++out;
        ++data;
        break;
    case '<':
        *out = *data;
        ++out;
        ++data;
        if (!data->isNull()) {
            if (*data == QChar('>', 0) || *data == QChar('=', 0)) {
                *out = *data;
                ++out;
                ++data;
            }
        }
        break;
    case '>':
        *out = *data;
        ++out;
        ++data;
        if (!data->isNull() && *data == QChar('=', 0)) {
            *out = *data;
            ++out;
            ++data;
        }
        break;
    case '=':
        *out++ = *data++;
        if (!data->isNull() && *data == QChar('=', 0)) {
            *out++ = *data++;
        }
        break;
    case '!': {
        const QChar *next = data + 1;
        if (!next->isNull() && *next == QChar('=', 0)) {
            *out = *data;
            ++out;
            ++data;
            *out = *data;
            ++out;
            ++data;
        } else {
            retval = false;
        }
    } break;
    default:
        retval = false;
        break;
    }
    return retval;
}

QTextStream &operator<<(QTextStream &ts, Formula formula)
{
    ts << formula.dump();
    return ts;
}
