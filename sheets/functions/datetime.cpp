// This file is part of the KDE project
// SPDX-FileCopyrightText: 1998-2003 The KSpread Team <calligra-devel@kde.org>
// SPDX-FileCopyrightText: 2005 Tomas Mecir <mecirt@gmail.com>
// SPDX-License-Identifier: LGPL-2.0-only

// built-in date/time functions

#include "DateTimeModule.h"
#include <QTimeZone>

#include "engine/CalculationSettings.h"
#include "engine/Function.h"
// #include "FunctionModuleRegistry.h"
#include "engine/CS_Time.h"
#include "engine/Localization.h"
#include "engine/ValueCalc.h"
#include "engine/ValueConverter.h"

#include <QRegularExpression>

// #include <kcalendarsystem.h>

using namespace Calligra::Sheets;
using namespace Qt::StringLiterals;

// prototypes, sorted
Value func_currentDate(valVector args, ValueCalc *calc, FuncExtra *);
Value func_currentDateTime(valVector args, ValueCalc *calc, FuncExtra *);
Value func_currentTime(valVector args, ValueCalc *calc, FuncExtra *);
Value func_date(valVector args, ValueCalc *calc, FuncExtra *);
Value func_date2unix(valVector args, ValueCalc *calc, FuncExtra *);
Value func_dateDif(valVector args, ValueCalc *calc, FuncExtra *);
Value func_datevalue(valVector args, ValueCalc *calc, FuncExtra *);
Value func_day(valVector args, ValueCalc *calc, FuncExtra *);
Value func_dayname(valVector args, ValueCalc *calc, FuncExtra *);
Value func_dayOfYear(valVector args, ValueCalc *calc, FuncExtra *);
Value func_days(valVector args, ValueCalc *calc, FuncExtra *);
Value func_days360(valVector args, ValueCalc *calc, FuncExtra *);
Value func_daysInMonth(valVector args, ValueCalc *calc, FuncExtra *);
Value func_daysInYear(valVector args, ValueCalc *calc, FuncExtra *);
Value func_easterSunday(valVector args, ValueCalc *calc, FuncExtra *);
Value func_edate(valVector args, ValueCalc *calc, FuncExtra *);
Value func_eomonth(valVector args, ValueCalc *calc, FuncExtra *);
Value func_hour(valVector args, ValueCalc *calc, FuncExtra *);
Value func_hours(valVector args, ValueCalc *calc, FuncExtra *);
Value func_isLeapYear(valVector args, ValueCalc *calc, FuncExtra *);
Value func_isoWeekNum(valVector args, ValueCalc *calc, FuncExtra *);
Value func_minute(valVector args, ValueCalc *calc, FuncExtra *);
Value func_minutes(valVector args, ValueCalc *calc, FuncExtra *);
Value func_month(valVector args, ValueCalc *calc, FuncExtra *);
Value func_monthname(valVector args, ValueCalc *calc, FuncExtra *);
Value func_months(valVector args, ValueCalc *calc, FuncExtra *);
Value func_networkday(valVector args, ValueCalc *calc, FuncExtra *);
Value func_second(valVector args, ValueCalc *calc, FuncExtra *);
Value func_seconds(valVector args, ValueCalc *calc, FuncExtra *);
Value func_time(valVector args, ValueCalc *calc, FuncExtra *);
Value func_timevalue(valVector args, ValueCalc *calc, FuncExtra *);
Value func_today(valVector args, ValueCalc *calc, FuncExtra *);
Value func_unix2date(valVector args, ValueCalc *calc, FuncExtra *);
Value func_weekday(valVector args, ValueCalc *calc, FuncExtra *);
Value func_weekNum(valVector args, ValueCalc *calc, FuncExtra *);
Value func_weeks(valVector args, ValueCalc *calc, FuncExtra *);
Value func_weeksInYear(valVector args, ValueCalc *calc, FuncExtra *);
Value func_workday(valVector args, ValueCalc *calc, FuncExtra *);
Value func_year(valVector args, ValueCalc *calc, FuncExtra *);
Value func_yearFrac(valVector args, ValueCalc *calc, FuncExtra *);
Value func_years(valVector args, ValueCalc *calc, FuncExtra *);

CALLIGRA_SHEETS_EXPORT_FUNCTION_MODULE("kspreaddatetimemodule.json", DateTimeModule)

DateTimeModule::DateTimeModule(QObject *parent, const QVariantList &)
    : FunctionModule(parent)
{
    Function *f;

    f = new Function("CURRENTDATE", func_currentDate);
    f->setParamCount(0);
    add(f);
    f = new Function("CURRENTDATETIME", func_currentDateTime);
    f->setParamCount(0);
    add(f);
    f = new Function("CURRENTTIME", func_currentTime);
    f->setParamCount(0);
    add(f);
    f = new Function("DATE", func_date);
    f->setParamCount(3);
    add(f);
    f = new Function("DATE2UNIX", func_date2unix);
    f->setParamCount(1);
    add(f);
    f = new Function("DATEDIF", func_dateDif);
    f->setParamCount(3);
    add(f);
    f = new Function("DATEVALUE", func_datevalue);
    add(f);
    f = new Function("DAY", func_day);
    add(f);
    f = new Function("DAYNAME", func_dayname);
    add(f);
    f = new Function("DAYOFYEAR", func_dayOfYear);
    f->setParamCount(3);
    add(f);
    f = new Function("DAYS", func_days);
    f->setParamCount(2);
    add(f);
    f = new Function("DAYS360", func_days360);
    f->setParamCount(2, 3);
    add(f);
    f = new Function("DAYSINMONTH", func_daysInMonth);
    f->setAlternateName("COM.SUN.STAR.SHEET.ADDIN.DATEFUNCTIONS.GETDAYSINMONTH");
    f->setParamCount(2);
    add(f);
    f = new Function("DAYSINYEAR", func_daysInYear);
    f->setAlternateName("COM.SUN.STAR.SHEET.ADDIN.DATEFUNCTIONS.GETDAYSINYEAR");
    add(f);
    f = new Function("EASTERSUNDAY", func_easterSunday);
    add(f);
    f = new Function("EDATE", func_edate);
    f->setAlternateName("COM.SUN.STAR.SHEET.ADDIN.ANALYSIS.GETEDATE");
    f->setParamCount(2);
    add(f);
    f = new Function("EOMONTH", func_eomonth);
    f->setAlternateName("COM.SUN.STAR.SHEET.ADDIN.ANALYSIS.GETEOMONTH");
    f->setParamCount(2);
    add(f);
    f = new Function("HOUR", func_hour);
    f->setParamCount(0, 1);
    add(f);
    f = new Function("HOURS", func_hour); // same as HOUR
    f->setParamCount(0, 1);
    add(f);
    f = new Function("ISLEAPYEAR", func_isLeapYear);
    f->setAlternateName("COM.SUN.STAR.SHEET.ADDIN.DATEFUNCTIONS.GETISLEAPYEAR");
    add(f);
    f = new Function("ISOWEEKNUM", func_isoWeekNum);
    f->setParamCount(1, 2);
    add(f);
    f = new Function("MINUTE", func_minute);
    f->setParamCount(0, 1);
    add(f);
    f = new Function("MINUTES", func_minute); // same as MINUTE
    f->setParamCount(0, 1);
    add(f);
    f = new Function("MONTH", func_month);
    add(f);
    f = new Function("MONTHNAME", func_monthname);
    add(f);
    f = new Function("MONTHS", func_months);
    f->setAlternateName("COM.SUN.STAR.SHEET.ADDIN.DATEFUNCTIONS.GETDIFFMONTHS");
    f->setParamCount(3);
    add(f);
    f = new Function("NETWORKDAY", func_networkday);
    // OpenFormula/Excel spell this with a trailing "S"; keep NETWORKDAY as the primary
    // name for backwards compatibility and expose the standard spelling as an alias.
    f->setAlternateName("NETWORKDAYS");
    f->setParamCount(2, 3);
    f->setAcceptArray();
    add(f);
    f = new Function("NOW", func_currentDateTime);
    f->setParamCount(0);
    add(f);
    f = new Function("SECOND", func_second);
    f->setParamCount(0, 1);
    add(f);
    f = new Function("SECONDS", func_second); // same as SECOND
    f->setParamCount(0, 1);
    add(f);
    f = new Function("TIME", func_time);
    f->setParamCount(3);
    add(f);
    f = new Function("TIMEVALUE", func_timevalue);
    add(f);
    f = new Function("TODAY", func_currentDate);
    f->setParamCount(0);
    add(f);
    f = new Function("UNIX2DATE", func_unix2date);
    f->setParamCount(1);
    add(f);
    f = new Function("WEEKDAY", func_weekday);
    f->setParamCount(1, 2);
    add(f);
    f = new Function("WEEKNUM", func_weekNum);
    f->setAlternateName("COM.SUN.STAR.SHEET.ADDIN.ANALYSIS.GETWEEKNUM");
    f->setParamCount(1, 2);
    add(f);
    f = new Function("WEEKS", func_weeks);
    f->setAlternateName("COM.SUN.STAR.SHEET.ADDIN.DATEFUNCTIONS.GETDIFFWEEKS");
    f->setParamCount(3);
    add(f);
    f = new Function("WEEKSINYEAR", func_weeksInYear);
    f->setAlternateName("COM.SUN.STAR.SHEET.ADDIN.DATEFUNCTIONS.GETWEEKSINYEAR");
    add(f);
    f = new Function("WORKDAY", func_workday);
    f->setAlternateName("COM.SUN.STAR.SHEET.ADDIN.ANALYSIS.GETWORKDAY");
    f->setParamCount(2, 3);
    f->setAcceptArray();
    add(f);
    f = new Function("YEAR", func_year);
    add(f);
    f = new Function("YEARFRAC", func_yearFrac);
    f->setAlternateName("COM.SUN.STAR.SHEET.ADDIN.ANALYSIS.GETYEARFRAC");
    f->setParamCount(2, 3);
    add(f);
    f = new Function("YEARS", func_years);
    f->setAlternateName("COM.SUN.STAR.SHEET.ADDIN.DATEFUNCTIONS.GETDIFFYEARS");
    f->setParamCount(3);
    add(f);
}

QString DateTimeModule::descriptionFileName() const
{
    return QString("datetime.xml");
}

// Function: EDATE
Value func_edate(valVector args, ValueCalc *calc, FuncExtra *)
{
    if (args[0].isString()) {
        const QString text = args[0].asString();
        if (!text.contains(u'-') && !text.contains(u'/') && !text.contains(u'.')) {
            return Value::errorVALUE();
        }
    }
    const Value dateValue = args[0].isEmpty() ? Value(0) : args[0];
    QDate date = calc->conv()->asDate(dateValue).asDate(calc->settings());
    int months = calc->conv()->asInteger(args[1]).asInteger();

    date = date.addMonths(months);

    if (!date.isValid())
        return Value::errorVALUE();

    return Value(date, calc->settings());
}

// Function: EOMONTH
Value func_eomonth(valVector args, ValueCalc *calc, FuncExtra *)
{
    // add months to date using EDATE
    Value modDate = func_edate(args, calc, nullptr);
    if (modDate.isError())
        return modDate;

    // modDate is currently in Date format
    QDate date = modDate.asDate(calc->settings());
    date.setDate(date.year(), date.month(), date.daysInMonth());

    return Value(date, calc->settings());
}

// internal helper function
static int func_days360_helper(const QDate &_date1, const QDate &_date2, bool european)
{
    int day1, day2;
    int month1, month2;
    int year1, year2;
    QDate date1(_date1);
    QDate date2(_date2);

    if (date1.daysTo(date2) < 0) {
        QDate tmp(date1);
        date1 = date2;
        date2 = tmp;
    }

    day1 = date1.day();
    day2 = date2.day();
    month1 = date1.month();
    month2 = date2.month();
    year1 = date1.year();
    year2 = date2.year();

    if (european) {
        if (day1 == 31)
            day1 = 30;
        if (day2 == 31)
            day2 = 30;
    } else {
        // thanks to the Gnumeric developers for this...
        if (month1 == 2 && month2 == 2 && date1.daysInMonth() == day1 && date2.daysInMonth() == day2)
            day2 = 30;

        if (month1 == 2 && date1.daysInMonth() == day1)
            day1 = 30;

        if (day2 == 31 && day1 >= 30)
            day2 = 30;

        if (day1 == 31)
            day1 = 30;
    }

    return ((year2 - year1) * 12 + (month2 - month1)) * 30 + (day2 - day1);
}

// Function: DAYS360
// algorithm adapted from gnumeric
Value func_days360(valVector args, ValueCalc *calc, FuncExtra *)
{
    QDate date1 = calc->conv()->asDate(args[0]).asDate(calc->settings());
    QDate date2 = calc->conv()->asDate(args[1]).asDate(calc->settings());
    bool european = false;
    if (args.size() == 3)
        european = calc->conv()->asBoolean(args[2]).asBoolean();

    return Value(func_days360_helper(date1, date2, european));
}

// Function: YEAR
Value func_year(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value v = calc->conv()->asDate(args[0]);
    if (v.isError())
        return v;
    QDate date = v.asDate(calc->settings());
    return Value(date.year());
}

// Function: MONTH
Value func_month(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value v = calc->conv()->asDate(args[0]);
    if (v.isError())
        return v;
    QDate date = v.asDate(calc->settings());
    return Value(date.month());
}

// Function: DAY
Value func_day(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value v = calc->conv()->asDate(args[0]);
    if (v.isError())
        return v;
    QDate date = v.asDate(calc->settings());
    return Value(date.day());
}

// Function: HOUR
Value func_hour(valVector args, ValueCalc *calc, FuncExtra *)
{
    Time time;
    if (args.size() == 1) {
        Value v = calc->conv()->asTime(args[0]);
        if (v.isError())
            return v;
        time = v.asTime();
    } else
        time = Time::currentTime();
    return Value(time.hours() % 24); // FIXME: Review: this is the old QTime behaviour, is that correct?
}

// Function: MINUTE
Value func_minute(valVector args, ValueCalc *calc, FuncExtra *)
{
    Time time;
    if (args.size() == 1) {
        Value v = calc->conv()->asTime(args[0]);
        if (v.isError())
            return v;
        time = v.asTime();
    } else
        time = Time::currentTime();
    return Value(time.minute());
}

// Function: SECOND
Value func_second(valVector args, ValueCalc *calc, FuncExtra *)
{
    Time time;
    if (args.size() == 1) {
        Value v = calc->conv()->asTime(args[0]);
        if (v.isError())
            return v;
        time = v.asTime();
    } else
        time = Time::currentTime();
    return Value(time.second() + qRound(time.msec() * 0.001));
}

// Function: WEEKDAY
Value func_weekday(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value v(calc->conv()->asDate(args[0]));
    if (v.isError())
        return v;
    QDate date = v.asDate(calc->settings());
    int method = 1;
    if (args.size() == 2)
        method = calc->conv()->asInteger(args[1]).asInteger();

    if (method < 1 || method > 3)
        return Value::errorVALUE();

    int result = date.dayOfWeek();

    if (method == 3)
        --result;
    else if (method == 1) {
        ++result;
        if (result > 7)
            result = result % 7;
    }

    return Value(result);
}

// Function: DATEVALUE
// same result would be obtained by applying number format on a date value
Value func_datevalue(valVector args, ValueCalc *calc, FuncExtra *)
{
    if (args[0].isString()) {
        Value v = calc->conv()->asDate(args[0]);
        if (!v.isError())
            return calc->conv()->asFloat(v);
    }
    return Value::errorVALUE();
}

// Function: timevalue
// same result would be obtained by applying number format on a time value
Value func_timevalue(valVector args, ValueCalc *calc, FuncExtra *)
{
    if (args[0].isString()) {
        if (args[0].asString().trimmed() == "24:00"_L1 || args[0].asString().trimmed() == "24:00:00"_L1)
            return Value(0.0);
        Value v = calc->conv()->asTime(args[0]);
        if (!v.isError())
            return calc->conv()->asFloat(v);
    }
    return Value::errorVALUE();
}

// Function: YEARS
Value func_years(valVector args, ValueCalc *calc, FuncExtra *)
{
    QDate date1 = calc->conv()->asDate(args[0]).asDate(calc->settings());
    QDate date2 = calc->conv()->asDate(args[1]).asDate(calc->settings());
    if (!date1.isValid() || !date2.isValid())
        return Value::errorVALUE();

    int type = calc->conv()->asInteger(args[2]).asInteger();
    if (type == 0) {
        // max. possible years between both dates
        int years = date2.year() - date1.year();

        if (date2.month() < date1.month())
            --years;
        else if ((date2.month() == date1.month()) && (date2.day() < date1.day()))
            --years;

        return Value(years);
    }

    // type is non-zero now
    // the number of full years in between, starting on 1/1/XXXX
    if (date1.year() == date2.year())
        return Value(0);

    if ((date1.month() != 1) || (date1.day() != 1))
        date1.setDate(date1.year() + 1, 1, 1);
    date2.setDate(date2.year(), 1, 1);

    return Value(date2.year() - date1.year());
}

// Function: MONTHS
Value func_months(valVector args, ValueCalc *calc, FuncExtra *)
{
    QDate date1 = calc->conv()->asDate(args[0]).asDate(calc->settings());
    QDate date2 = calc->conv()->asDate(args[1]).asDate(calc->settings());
    if (!date1.isValid() || !date2.isValid())
        return Value::errorVALUE();

    int type = calc->conv()->asInteger(args[2]).asInteger();
    if (type == 0) {
        int months = (date2.year() - date1.year()) * 12;
        months += date2.month() - date1.month();

        if (date2.day() < date1.day())
            if (date2.day() != date2.daysInMonth())
                --months;

        return Value(months);
    }

    // type is now non-zero
    // the number of full months in between, starting on 1/XX/XXXX
    if (date1.month() == 12)
        date1.setDate(date1.year() + 1, 1, 1);
    else
        date1.setDate(date1.year(), date1.month() + 1, 1);
    date2.setDate(date2.year(), date2.month(), 1);

    int months = (date2.year() - date1.year()) * 12;
    months += date2.month() - date1.month();

    return Value(months);
}

// Function: WEEKS
Value func_weeks(valVector args, ValueCalc *calc, FuncExtra *)
{
    QDate date1 = calc->conv()->asDate(args[0]).asDate(calc->settings());
    QDate date2 = calc->conv()->asDate(args[1]).asDate(calc->settings());
    if (!date1.isValid() || !date2.isValid())
        return Value::errorVALUE();

    int type = calc->conv()->asInteger(args[2]).asInteger();
    int days = date1.daysTo(date2);
    if (type == 0)
        // just the number of full weeks between
        return Value((int)(days / 7));

    // the number of full weeks between starting on mondays
    int weekStartDay = calc->settings()->locale()->firstDayOfWeek();

    int dow1 = date1.dayOfWeek();
    int dow2 = date2.dayOfWeek();

    days -= (7 + (weekStartDay % 7) - dow1);
    days -= ((dow2 - weekStartDay) % 7);

    return Value((int)(days / 7));
}

// Function: DAYS
Value func_days(valVector args, ValueCalc *calc, FuncExtra *)
{
    // Preserve the fractional part when the arguments are date/time values.
    // QDate::daysTo() intentionally discards the time of day.
    if (!args[0].isString() && !args[1].isString()) {
        return Value(args[0].asFloat() - args[1].asFloat());
    }

    // Accept the common English "Jan1, 1990" spelling used by Excel.
    auto parseDate = [&](const Value &value) {
        if (!value.isString())
            return calc->conv()->asDate(value).asDate(calc->settings());
        if (value.asString().contains(u',')) {
            const QString text = value.asString();
            for (const QString &format : {u"MMM d, yyyy"_s, u"MMM d,yyyy"_s}) {
                const QDate date = QDate::fromString(text, format);
                if (date.isValid())
                    return date;
            }
            const auto match = QRegularExpression(u"^([A-Za-z]+)(\\d+),\\s*(\\d+)$"_s).match(text);
            if (match.hasMatch()) {
                const QDate monthDate = QDate::fromString(match.captured(1) + u" 1 2000"_s, "MMM d yyyy"_L1);
                bool ok = false;
                const int day = match.captured(2).toInt(&ok);
                const int year = match.captured(3).toInt(&ok);
                if (monthDate.isValid() && ok)
                    return QDate(year, monthDate.month(), day);
            }
        }
        QDate date = calc->conv()->asDate(value).asDate(calc->settings());
        if (!date.isValid())
            date = QDate::fromString(value.asString(), "MMM d, yyyy"_L1);
        return date;
    };
    if (args[0].isString() || args[1].isString()) {
        const QDate d1 = parseDate(args[0]);
        const QDate d2 = parseDate(args[1]);
        if (d1.isValid() && d2.isValid())
            return Value((int64_t)d2.daysTo(d1));
    }

    QDate date1 = calc->conv()->asDate(args[0]).asDate(calc->settings());
    QDate date2 = calc->conv()->asDate(args[1]).asDate(calc->settings());
    if (!date1.isValid() || !date2.isValid())
        return Value::errorVALUE();

    return Value((int64_t)date2.daysTo(date1));
}

// Function: DATE
Value func_date(valVector args, ValueCalc *calc, FuncExtra *)
{
    if (args[0].isNull()) {
        return Value::errorVALUE();
    }
    int y = calc->conv()->asInteger(args[0]).asInteger();
    int m = calc->conv()->asInteger(args[1]).asInteger();
    int d = calc->conv()->asInteger(args[2]).asInteger();

    if (y >= 0 && y < 100)
        y += 2000;
    QDate tmpDate(y, 1, 1);
    if (!tmpDate.isValid() || (y >= 100 && y < 1583))
        return Value::errorVALUE();
    else {
        tmpDate = tmpDate.addMonths(m - 1);
        tmpDate = tmpDate.addDays(d - 1);

        // debugSheetsFormula <<"func_date:: date =" << tmpDate;
        return Value(tmpDate, calc->settings());
    }
}

// Function: DAY
Value func_dayname(valVector args, ValueCalc *calc, FuncExtra *)
{
    int number = calc->conv()->asInteger(args[0]).asInteger();

    QString weekName = calc->settings()->locale()->dayName(number);
    if (weekName.isNull())
        return Value::errorVALUE();
    return Value(weekName);
}

// Function: MONTHNAME
Value func_monthname(valVector args, ValueCalc *calc, FuncExtra *)
{
    int number = calc->conv()->asInteger(args[0]).asInteger();

    QString monthName = calc->settings()->locale()->monthName(number);
    if (monthName.isNull())
        return Value::errorVALUE();
    return Value(monthName);
}

// Function: TIME
Value func_time(valVector args, ValueCalc *calc, FuncExtra *)
{
    int h = calc->conv()->asInteger(args[0]).asInteger();
    int m = calc->conv()->asInteger(args[1]).asInteger();
    int s = calc->conv()->asFloat(args[2]).asFloat();

    if (h < 0) {
        return Value::errorVALUE();
    }

    // Normalize overflow in all three components, as Excel does.
    const int totalSeconds = (h * 3600 + m * 60 + s) % (24 * 3600);
    const int normalizedHours = totalSeconds / 3600;
    const int normalizedMinutes = (totalSeconds / 60) % 60;
    const int normalizedSeconds = totalSeconds % 60;
    Time res(normalizedHours, normalizedMinutes, normalizedSeconds);
    return Value(res);
}

// Function: CURRENTDATE
Value func_currentDate(valVector, ValueCalc *calc, FuncExtra *)
{
    return Value(QDate::currentDate(), calc->settings());
}

// Function: CURRENTTIME
Value func_currentTime(valVector, ValueCalc *calc, FuncExtra *)
{
    Q_UNUSED(calc);
    return Value(Time::currentTime());
}

// Function: CURRENTDATETIME
Value func_currentDateTime(valVector, ValueCalc *calc, FuncExtra *)
{
    return Value(QDateTime::currentDateTime(), calc->settings());
}

// Function: DAYOFYEAR
Value func_dayOfYear(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value date = func_date(args, calc, nullptr);
    if (date.isError())
        return date;
    return Value(date.asDate(calc->settings()).dayOfYear());
}

// Function: DAYSINMONTH
Value func_daysInMonth(valVector args, ValueCalc *calc, FuncExtra *)
{
    int y = calc->conv()->asInteger(args[0]).asInteger();
    int m = calc->conv()->asInteger(args[1]).asInteger();
    QDate date(y, m, 1);
    return Value(date.daysInMonth());
}

// Function: ISLEAPYEAR
Value func_isLeapYear(valVector args, ValueCalc *calc, FuncExtra *)
{
    int y = calc->conv()->asInteger(args[0]).asInteger();
    return Value(QDate::isLeapYear(y));
}

// Function: DAYSINYEAR
Value func_daysInYear(valVector args, ValueCalc *calc, FuncExtra *)
{
    int y = calc->conv()->asInteger(args[0]).asInteger();
    return Value(QDate::isLeapYear(y) ? 366 : 365);
}

// Function: WEEKSINYEAR
Value func_weeksInYear(valVector args, ValueCalc *calc, FuncExtra *)
{
    int y = calc->conv()->asInteger(args[0]).asInteger();
    QDate date(y, 12, 31); // last day of the year
    int yearNumber;
    int weekNumber = date.weekNumber(&yearNumber);
    // day assigned to first week of next year?
    if (yearNumber != y) {
        // take weekday the week before then
        date = date.addDays(-7);
        weekNumber = date.weekNumber();
    }
    return Value(weekNumber);
}

// Function: EASTERSUNDAY
Value func_easterSunday(valVector args, ValueCalc *calc, FuncExtra *)
{
    int nDay, nMonth;
    int nYear = calc->conv()->asInteger(args[0]).asInteger();

    // (Tomas) the person who wrote this should be hanged :>
    int B, C, D, E, F, G, H, I, K, L, M, N, O;
    N = nYear % 19;
    B = int(nYear / 100);
    C = nYear % 100;
    D = int(B / 4);
    E = B % 4;
    F = int((B + 8) / 25);
    G = int((B - F + 1) / 3);
    H = (19 * N + B - D - G + 15) % 30;
    I = int(C / 4);
    K = C % 4;
    L = (32 + 2 * E + 2 * I - H - K) % 7;
    M = int((N + 11 * H + 22 * L) / 451);
    O = H + L - 7 * M + 114;
    nDay = O % 31 + 1;
    nMonth = int(O / 31);

    return Value(QDate(nYear, nMonth, nDay), calc->settings());
}

// Function: ISOWEEKNUM
//
//              method  startday name of day
// default:     1       1        sunday
//              2       0        monday
//
Value func_isoWeekNum(valVector args, ValueCalc *calc, FuncExtra *)
{
    if (args[0].isString() && !args[0].asString().contains(u'-') && !args[0].asString().contains(u'/'))
        return Value::errorVALUE();
    const Value dateValue = args[0].isEmpty() ? Value(0) : args[0];
    QDate date = calc->conv()->asDate(dateValue).asDate(calc->settings());
    if (!date.isValid())
        return Value::errorVALUE();

    int isoYear = 0;
    const int isoWeek = date.weekNumber(&isoYear);
    if (args.size() < 2 || calc->conv()->asInteger(args[1]).asInteger() == 2)
        return Value(isoWeek);
    if (calc->conv()->asInteger(args[1]).asInteger() == 1) {
        const int jan1Offset = QDate(date.year(), 1, 1).dayOfWeek() % 7;
        return Value((date.dayOfYear() + jan1Offset - 1) / 7 + 1);
    }

    int method = 2; // default method = 2
    if (args.size() > 1)
        method = calc->conv()->asInteger(args[1]).asInteger();

    if (method < 1 || method > 2)
        return Value::errorVALUE();

    int startday = 1;
    if (method != 1)
        startday = 0;

    int weeknum;
    int day; // current date
    int day4; // 4th of jan.
    int day0; // offset to 4th of jan.

    // date to find
    day = date.toJulianDay();

    // 4th of jan. of current year
    day4 = QDate(date.year(), 1, 4).toJulianDay();

    // difference in days to the 4th of jan including correction of startday
    day0 = QDate::fromJulianDay(day4 - 1 + startday).dayOfWeek();

    // do we need to count from last year?
    if (day < day4 - day0) { // recalculate day4 and day0
        day4 = QDate(date.year() - 1, 1, 4).toJulianDay(); // 4th of jan. last year
        day0 = QDate::fromJulianDay(day4 - 1 + startday).dayOfWeek();
    }

    // calc weeeknum
    weeknum = (day - (day4 - day0)) / 7 + 1;

    // if weeknum is greater 51, we have to do some extra checks
    if (weeknum >= 52) {
        day4 = QDate(date.year() + 1, 1, 4).toJulianDay(); // 4th of jan. next year
        day0 = QDate::fromJulianDay(day4 - 1 + startday).dayOfWeek();

        if (day >= day4 - day0) { // recalculate weeknum
            weeknum = (day - (day4 - day0)) / 7 + 1;
        }
    }

    return Value(weeknum);
}

// Function: WEEKNUM
//
//   method  startday name of day
// default:  1  0  sunday
//  2 -1  monday
//
// weeknum = (startday + 7 + dayOfWeek of New Year + difference in days) / 7
//
Value func_weekNum(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value v(calc->conv()->asDate(args[0]));
    if (v.isError())
        return v;
    QDate date = v.asDate(calc->settings());

    if (!date.isValid())
        return Value::errorVALUE();

    int method = 1;
    if (args.size() > 1)
        method = calc->conv()->asInteger(args[1]).asInteger();

    if (method < 1 || method > 2)
        return Value::errorVALUE();

    QDate date1(date.year(), 1, 1);
    int days = date1.daysTo(date);

    int startday = 0;
    if (method == 2)
        startday = -1;

    int res = (int)((startday + 7 + date1.dayOfWeek() + days) / 7);

    if (date1.dayOfWeek() == 7 && method == 1)
        res--;

    // debugSheetsFormula <<"weeknum = [startday(" << startday <<") + base(7) + New Year(" << date1.dayOfWeek() <<") + days(" << days <<")] / 7 =" << res;

    return Value(res);
}

// Function: DATEDIF
//
// interval difference |  type description
// --------------------|----------------------------------
// default: m          |  months
//              d      |  days
//              y      |  complete years
//              ym     |  months excluding years
//              yd     |  days excluding years
//              md     |  days excluding months and years
//
Value func_dateDif(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value v1(calc->conv()->asDate(args[0]));
    if (v1.isError())
        return v1;
    QDate date1 = v1.asDate(calc->settings());

    if (!date1.isValid())
        return Value::errorVALUE();

    Value v2(calc->conv()->asDate(args[1]));
    if (v2.isError())
        return v2;
    QDate date2 = v2.asDate(calc->settings());

    if (!date2.isValid())
        return Value::errorVALUE();

    // check if interval is valid
    QString interval = calc->conv()->asString(args[2]).asString();
    if (!(interval == "m" || interval == "d" || interval == "y" || interval == "ym" || interval == "yd" || interval == "md"))
        return Value::errorVALUE();

    // local vars
    int y, m, d;
    int sign = 1; // default
    int res = 0;

    QDate Temp1, Temp2;

    // QDate date0(1899,12,30); // referenceDate
    QDate date0 = calc->settings()->referenceDate();

    if (date2 < date1) {
        // exchange values and set sign
        Temp1 = date1;
        date1 = date2;
        date2 = Temp1;
        sign = -1;
    }
    // The residual month/day units are reported as non-negative magnitudes
    // even when the date arguments are reversed.
    if (interval == "ym" || interval == "md" || interval == "yd")
        sign = 1;

    //
    // calculate
    //

    // Temp1 = DateSerial(Year(Date2), Month(Date1), Day(Date1))
    Temp1.setDate(date2.year(), date1.month(), date1.day());

    // Y = Year(Date2) - Year(Date1) + (Temp1 > Date2)
    y = date2.year() - date1.year() + (date0.daysTo(Temp1) > date0.daysTo(date2) ? -1 : 0);

    // M = Month(Date2) - Month(Date1) - (12 * (Temp1 > Date2))
    m = date2.month() - date1.month() - (12 * (Temp1 > date2 ? -1 : 0));

    // D = Day(Date2) - Day(Date1)
    d = date2.day() - date1.day();

    if (d < 0) {
        // M = M - 1
        m--;
        // D = Day(DateSerial(Year(date2), Month(date2), 0)) + D
        Temp2.setDate(date2.year(), date2.month() - 1, 1);
        d = Temp2.daysInMonth() + d;
    }

    //
    // output
    //

    if (interval == "y") {
        // year
        res = y * sign;
    } else if (interval == "m") {
        // month
        res = (12 * y + m) * sign;
    } else if (interval == "d") {
        // days
        int days = date0.daysTo(date2) - date0.daysTo(date1);
        res = days * sign;
    } else if (interval == "ym") {
        // month excl. years
        res = (m % 12 + 12) % 12;
    } else if (interval == "yd") {
        // days excl. years
        QDate anchor(date2.year(), date1.month(), date1.day());
        if (!anchor.isValid() && date1.month() == 2 && date1.day() == 29)
            anchor = QDate(date2.year(), 2, 28);
        if (anchor > date2)
            anchor = anchor.addYears(-1);
        res = anchor.daysTo(date2);
    } else if (interval == "md") {
        // days excl. month and years
        if (date1.day() <= date2.day())
            res = date2.day() - date1.day();
        else {
            QDate anchor(date2.year(), date2.month(), 1);
            anchor = anchor.addMonths(-1);
            res = anchor.daysInMonth() - date1.day() + date2.day();
        }
    }
    return Value(res);
}

// Function: YEARFRAC
//
//            | basis  |  description day-count
// -----------|--------|--------------------------------------------------------
// default:   |   0    |  US (NASD) system. 30 days/month, 360 days/year (30/360)
//            |   1    |  Actual/actual (Euro), also known as AFB
//            |   2    |  Actual/360
//            |   3    |  Actual/365
//            |   4    |  European 30/360
//
Value func_yearFrac(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value v1(calc->conv()->asDate(args[0]));
    if (v1.isError())
        return v1;
    QDate date1 = v1.asDate(calc->settings());

    if (!date1.isValid())
        return Value::errorVALUE();

    Value v2(calc->conv()->asDate(args[1]));
    if (v2.isError())
        return v2;
    QDate date2 = v2.asDate(calc->settings());

    if (!date2.isValid())
        return Value::errorVALUE();

    // check if basis is valid
    int basis = 0;
    if (args.size() > 2)
        basis = calc->conv()->asInteger(args[2]).asInteger();
    if (basis < 0 || basis > 4)
        return Value::errorVALUE();

    return Value(calc->yearFrac(date1, date2, basis));
}

// Function: WORKDAY
//
// - negative days count backwards
// - if holidays is not an array it is only added to days (neg. are not allowed)
//
Value func_workday(valVector args, ValueCalc *calc, FuncExtra *e)
{
    Value v(calc->conv()->asDate(args[0]));

    if (v.isError())
        return v;
    QDate startdate = v.asDate(calc->settings());

    if (!startdate.isValid())
        return Value::errorVALUE();

    //
    // vars
    //
    int days = calc->conv()->asInteger(args[1]).asInteger();

    QDate date0 = calc->settings()->referenceDate(); // referenceDate
    QDate enddate = startdate; // enddate
    valVector holidays; // stores holidays
    int sign = 1; // sign 1 = forward, -1 = backward

    if (days < 0) {
        // change sign and set count to ccw
        days = days * -1;
        sign = -1;
    }

    //
    // check for holidays
    //
    if (args.size() > 2) {
        if (args[2].type() == Value::Array) { // parameter is array
            unsigned int row1, col1, rows, cols;

            row1 = e->ranges[2].row1;
            col1 = e->ranges[2].col1;
            rows = e->ranges[2].row2 - row1 + 1;
            cols = e->ranges[2].col2 - col1 + 1;

            Value holiargs = args[2];
            for (unsigned r = 0; r < rows; ++r) {
                for (unsigned c = 0; c < cols; ++c) {
                    // only append if element is a valid date
                    if (!holiargs.element(c, r).isEmpty()) {
                        Value v(calc->conv()->asDate(holiargs.element(c, r)));
                        if (v.isError())
                            return Value::errorVALUE();

                        if (v.asDate(calc->settings()).isValid())
                            holidays.append(Value((int64_t)date0.daysTo(v.asDate(calc->settings()))));
                    }
                } // cols
            } // rows
        } else {
            // no array parameter
            if (args[2].isString()) {
                // isString
                Value v(calc->conv()->asDate(args[2]));
                if (v.isError())
                    return Value::errorVALUE();

                if (v.asDate(calc->settings()).isValid())
                    holidays.append(Value((int64_t)date0.daysTo(v.asDate(calc->settings()))));
            } else {
                // isNumber
                if (args[2].format() == Value::fmt_Date) {
                    Value v(calc->conv()->asDate(args[2]));
                    if (!v.isError() && v.asDate(calc->settings()).isValid())
                        holidays.append(v);
                    else
                        return Value::errorVALUE();
                } else {
                    int hdays = calc->conv()->asInteger(args[2]).asInteger();
                    if (hdays < 0)
                        return Value::errorVALUE();
                    days = days + hdays;
                }
            }
        }
    }

    //
    // count days
    //
    while (days) {
        // exclude weekends and holidays
        do {
            enddate = enddate.addDays(1 * sign);
        } while (enddate.dayOfWeek() > 5 || holidays.contains(Value((int64_t)date0.daysTo(enddate))));

        days--;
    }

    return Value(enddate, calc->settings());
}

// Function: NETWORKDAY
//
// - if holidays is not an array it is only added to days (neg. are not allowed)
//
Value func_networkday(valVector args, ValueCalc *calc, FuncExtra *e)
{
    Value v1(calc->conv()->asDate(args[0]));

    if (v1.isError())
        return v1;
    QDate startdate = v1.asDate(calc->settings());

    Value v2(calc->conv()->asDate(args[1]));

    if (v2.isError())
        return v2;
    QDate enddate = v2.asDate(calc->settings());

    if (!startdate.isValid() || !enddate.isValid())
        return Value::errorVALUE();

    int days = 0; // workdays
    QDate date0 = calc->settings()->referenceDate(); // referenceDate
    valVector holidays; // stores holidays
    int sign = 1; // sign 1 = forward, -1 = backward
    bool weekend[7] = {false, false, false, false, false, true, true};
    if (args.size() > 3 && args[3].isArray() && args[3].count() >= 7) {
        for (int i = 0; i < 7; ++i)
            weekend[i] = calc->conv()->asInteger(args[3].element(i)).asInteger() != 0;
    }

    if (enddate < startdate) {
        // change sign and set count to ccw
        sign = -1;
    }

    //
    // check for holidays
    //
    if (args.size() > 2) {
        if (args[2].type() == Value::Array || args[2].type() == Value::CellRange) {
            // parameter is array
            unsigned int row1, col1, rows, cols;

            row1 = e->ranges[2].row1;
            col1 = e->ranges[2].col1;
            rows = e->ranges[2].row2 - row1 + 1;
            cols = e->ranges[2].col2 - col1 + 1;

            Value holiargs = args[2];
            row1 = col1 = 0;
            rows = holiargs.rows();
            cols = holiargs.columns();

            for (unsigned r = 0; r < rows; ++r) {
                for (unsigned c = 0; c < cols; ++c) {
                    // only append if element is a valid date
                    if (!holiargs.element(c, r).isEmpty()) {
                        Value v(calc->conv()->asDate(holiargs.element(c, r)));
                        if (v.isError())
                            return Value::errorVALUE();

                        if (v.asDate(calc->settings()).isValid())
                            holidays.append(Value((int64_t)date0.daysTo(v.asDate(calc->settings()))));
                    }
                } // cols
            } // rows
        } else {
            // no array parameter
            if (args[2].isString()) {
                Value v(calc->conv()->asDate(args[2]));
                if (v.isError())
                    return Value::errorVALUE();

                if (v.asDate(calc->settings()).isValid())
                    holidays.append(Value((int64_t)date0.daysTo(v.asDate(calc->settings()))));

            } else {
                // isNumber
                if (args[2].format() == Value::fmt_Date) {
                    Value v(calc->conv()->asDate(args[2]));
                    if (!v.isError() && v.asDate(calc->settings()).isValid())
                        holidays.append(Value((int64_t)date0.daysTo(v.asDate(calc->settings()))));
                    else
                        return Value::errorVALUE();
                } else {
                    int hdays = calc->conv()->asInteger(args[2]).asInteger();

                    if (hdays < 0)
                        return Value::errorVALUE();
                    days = days - hdays;
                }
            }
        }
    }

    //
    // count days
    //
    while (startdate != enddate) {
        if (weekend[startdate.dayOfWeek() - 1] || holidays.contains(Value((int64_t)date0.daysTo(startdate)))) {
            startdate = startdate.addDays(1 * sign);
            continue;
        }

        startdate = startdate.addDays(1 * sign);
        days++;
    }
    return Value(sign * days);
}

// Function: DATE2UNIX
//
// Gnumeric docs says 01/01/2000 = 946656000
// TODO:
// - create FormatType mm/dd/yyyy hh:mm:ss
// - add method tryParseDateTime
Value func_unix2date(valVector args, ValueCalc *calc, FuncExtra *)
{
    const Value v(calc->conv()->asInteger(args[0]));
    if (v.isError())
        return v;

    QDateTime datetime;
    datetime.setTimeZone(QTimeZone::UTC);
    datetime.setSecsSinceEpoch(v.asInteger());

    return Value(datetime, calc->settings());
}

// Function: UNIX2DATE
Value func_date2unix(valVector args, ValueCalc *calc, FuncExtra *)
{
    const Value v(calc->conv()->asDateTime(args[0]));
    if (v.isError())
        return v;

    const QDateTime datetime(v.asDateTime(calc->settings()));

    return Value(static_cast<int>(datetime.toSecsSinceEpoch()));
}

#include "datetime.moc"
