// This file is part of the KDE project
// SPDX-FileCopyrightText: 1998-2002 The KSpread Team <calligra-devel@kde.org>
// SPDX-FileCopyrightText: 2005 Tomas Mecir <mecirt@gmail.com>
// SPDX-FileCopyrightText: 2007 Sascha Pfau <MrPeacock@gmail.com>
// SPDX-License-Identifier: LGPL-2.0-only

// built-in statistical functions
#include "StatisticalModule.h"

#include "engine/CellBase.h"
#include "engine/CellBaseStorage.h"
#include "engine/Function.h"
#include "engine/SheetBase.h"
#include "engine/ValueCalc.h"
#include "engine/ValueConverter.h"
#include "engine/ValueStorage.h"
#include <eigen3/Eigen/QR>

#include <algorithm>
#include <cmath>
#include <limits>

using namespace Calligra::Sheets;
using namespace Qt::StringLiterals;

// prototypes (sorted!)
Value func_arrang(valVector args, ValueCalc *calc, FuncExtra *);
Value func_average(valVector args, ValueCalc *calc, FuncExtra *);
Value func_averagea(valVector args, ValueCalc *calc, FuncExtra *);
Value func_averageif(valVector args, ValueCalc *calc, FuncExtra *);
Value func_averageifs(valVector args, ValueCalc *calc, FuncExtra *e);
Value func_avedev(valVector args, ValueCalc *calc, FuncExtra *);
Value func_b(valVector args, ValueCalc *calc, FuncExtra *);
Value func_betadist(valVector args, ValueCalc *calc, FuncExtra *);
Value func_beta_dist_modern(valVector args, ValueCalc *calc, FuncExtra *);
Value func_betainv(valVector args, ValueCalc *calc, FuncExtra *);
Value func_bino(valVector args, ValueCalc *calc, FuncExtra *);
Value func_binomdist(valVector args, ValueCalc *calc, FuncExtra *);
Value func_chidist(valVector args, ValueCalc *calc, FuncExtra *);
Value func_chisqdist(valVector args, ValueCalc *calc, FuncExtra *);
Value func_chisqinv(valVector args, ValueCalc *calc, FuncExtra *);
Value func_combin(valVector args, ValueCalc *calc, FuncExtra *);
Value func_combina(valVector args, ValueCalc *calc, FuncExtra *);
Value func_confidence(valVector args, ValueCalc *calc, FuncExtra *);
Value func_correl_pop(valVector args, ValueCalc *calc, FuncExtra *);
Value func_covar(valVector args, ValueCalc *calc, FuncExtra *);
Value func_critbinom(valVector args, ValueCalc *calc, FuncExtra *);
Value func_devsq(valVector args, ValueCalc *calc, FuncExtra *);
Value func_devsqa(valVector args, ValueCalc *calc, FuncExtra *);
Value func_expondist(valVector args, ValueCalc *calc, FuncExtra *);
Value func_fdist(valVector args, ValueCalc *calc, FuncExtra *);
Value func_finv(valVector args, ValueCalc *calc, FuncExtra *);
Value func_fisher(valVector args, ValueCalc *calc, FuncExtra *);
Value func_fisherinv(valVector args, ValueCalc *calc, FuncExtra *);
Value func_forecast(valVector args, ValueCalc *calc, FuncExtra *);
Value func_forecast_ets(valVector args, ValueCalc *calc, FuncExtra *);
Value func_frequency(valVector args, ValueCalc *calc, FuncExtra *);
Value func_ftest(valVector args, ValueCalc *calc, FuncExtra *);
Value func_gammadist(valVector args, ValueCalc *calc, FuncExtra *);
Value func_gammainv(valVector args, ValueCalc *calc, FuncExtra *);
Value func_gammaln(valVector args, ValueCalc *calc, FuncExtra *);
Value func_gauss(valVector args, ValueCalc *calc, FuncExtra *);
Value func_growth(valVector args, ValueCalc *calc, FuncExtra *);
Value func_geomean(valVector args, ValueCalc *calc, FuncExtra *);
Value func_harmean(valVector args, ValueCalc *calc, FuncExtra *);
Value func_hypgeomdist(valVector args, ValueCalc *calc, FuncExtra *);
Value func_intercept(valVector args, ValueCalc *calc, FuncExtra *);
Value func_kurtosis_est(valVector args, ValueCalc *calc, FuncExtra *);
Value func_kurtosis_pop(valVector args, ValueCalc *calc, FuncExtra *);
Value func_large(valVector args, ValueCalc *calc, FuncExtra *);
Value func_legacychidist(valVector args, ValueCalc *calc, FuncExtra *);
Value func_legacychiinv(valVector args, ValueCalc *calc, FuncExtra *);
Value func_legacychitest(valVector args, ValueCalc *calc, FuncExtra *);
Value func_legacyfdist(valVector args, ValueCalc *calc, FuncExtra *);
Value func_legacyfinv(valVector args, ValueCalc *calc, FuncExtra *);
Value func_linest(valVector args, ValueCalc *calc, FuncExtra *);
Value func_logest(valVector args, ValueCalc *calc, FuncExtra *);
Value func_loginv(valVector args, ValueCalc *calc, FuncExtra *);
Value func_lognormdist(valVector args, ValueCalc *calc, FuncExtra *);
Value func_median(valVector args, ValueCalc *calc, FuncExtra *);
Value func_mode(valVector args, ValueCalc *calc, FuncExtra *);
Value func_negbinomdist(valVector args, ValueCalc *calc, FuncExtra *);
Value func_normdist(valVector args, ValueCalc *calc, FuncExtra *);
Value func_norminv(valVector args, ValueCalc *calc, FuncExtra *);
Value func_normsinv(valVector args, ValueCalc *calc, FuncExtra *);
Value func_percentile(valVector args, ValueCalc *calc, FuncExtra *);
Value func_percentile_exc(valVector args, ValueCalc *calc, FuncExtra *);
Value func_percentrank(valVector args, ValueCalc *calc, FuncExtra *);
Value func_percentrank_exc(valVector args, ValueCalc *calc, FuncExtra *);
Value func_permutationa(valVector args, ValueCalc *calc, FuncExtra *);
Value func_phi(valVector args, ValueCalc *calc, FuncExtra *);
Value func_poisson(valVector args, ValueCalc *calc, FuncExtra *);
Value func_prob(valVector args, ValueCalc *calc, FuncExtra *);
Value func_rank(valVector args, ValueCalc *calc, FuncExtra *);
Value func_rankavg(valVector args, ValueCalc *calc, FuncExtra *);
Value func_rsq(valVector args, ValueCalc *calc, FuncExtra *);
Value func_quartile(valVector args, ValueCalc *calc, FuncExtra *);
Value func_quartile_exc(valVector args, ValueCalc *calc, FuncExtra *);
Value func_skew_est(valVector args, ValueCalc *calc, FuncExtra *);
Value func_skew_pop(valVector args, ValueCalc *calc, FuncExtra *);
Value func_slope(valVector args, ValueCalc *calc, FuncExtra *);
Value func_small(valVector args, ValueCalc *calc, FuncExtra *);
Value func_standardize(valVector args, ValueCalc *calc, FuncExtra *);
Value func_stddev(valVector args, ValueCalc *calc, FuncExtra *);
Value func_stddeva(valVector args, ValueCalc *calc, FuncExtra *);
Value func_stddevp(valVector args, ValueCalc *calc, FuncExtra *);
Value func_stddevpa(valVector args, ValueCalc *calc, FuncExtra *);
Value func_stdnormdist(valVector args, ValueCalc *calc, FuncExtra *);
Value func_steyx(valVector args, ValueCalc *calc, FuncExtra *);
Value func_sumproduct(valVector args, ValueCalc *calc, FuncExtra *);
Value func_sumx2py2(valVector args, ValueCalc *calc, FuncExtra *);
Value func_sumx2my2(valVector args, ValueCalc *calc, FuncExtra *);
Value func_sumxmy2(valVector args, ValueCalc *calc, FuncExtra *);
Value func_tdist(valVector args, ValueCalc *calc, FuncExtra *);
Value func_tinv(valVector args, ValueCalc *calc, FuncExtra *);
Value func_trend(valVector args, ValueCalc *calc, FuncExtra *);
Value func_trimmean(valVector args, ValueCalc *calc, FuncExtra *);
Value func_ttest(valVector args, ValueCalc *calc, FuncExtra *);
Value func_variance(valVector args, ValueCalc *calc, FuncExtra *);
Value func_variancea(valVector args, ValueCalc *calc, FuncExtra *);
Value func_variancep(valVector args, ValueCalc *calc, FuncExtra *);
Value func_variancepa(valVector args, ValueCalc *calc, FuncExtra *);
Value func_weibull(valVector args, ValueCalc *calc, FuncExtra *);
Value func_ztest(valVector args, ValueCalc *calc, FuncExtra *);

typedef QList<double> List;

CALLIGRA_SHEETS_EXPORT_FUNCTION_MODULE("kspreadstatisticalmodule.json", StatisticalModule)

StatisticalModule::StatisticalModule(QObject *parent, const QVariantList &)
    : FunctionModule(parent)
{
    Function *f;

    f = new Function("AVEDEV", func_avedev);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("AVERAGE", func_average);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("AVERAGEA", func_averagea);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("AVERAGEIF", func_averageif);
    f->setParamCount(2, 3);
    f->setAcceptArray();
    f->setNeedsExtra(true);
    add(f);
    f = new Function("AVERAGEIFS", func_averageifs);
    f->setParamCount(3, -1);
    f->setAcceptArray();
    f->setNeedsExtra(true);
    add(f);
    f = new Function("B", func_b);
    f->setParamCount(3, 4);
    add(f);
    f = new Function(u"BINOM.DIST.RANGE"_s, func_b);
    f->setParamCount(3, 4);
    add(f);
    f = new Function(u"COM.MICROSOFT.BINOM.DIST.RANGE"_s, func_b);
    f->setParamCount(3, 4);
    add(f);
    f = new Function("BETADIST", func_betadist);
    f->setParamCount(3, 6);
    add(f);
    f = new Function("BETA.DIST", func_beta_dist_modern);
    f->setParamCount(4, 6);
    add(f);
    f = new Function(u"COM.MICROSOFT.BETA.DIST"_s, func_beta_dist_modern);
    f->setParamCount(3, 6);
    add(f);
    f = new Function("BETAINV", func_betainv);
    f->setAlternateName("BETA.INV");
    f->setParamCount(3, 5);
    add(f);
    f = new Function(u"COM.MICROSOFT.BETA.INV"_s, func_betainv);
    f->setParamCount(3, 5);
    add(f);
    f = new Function("BINO", func_bino);
    f->setParamCount(3);
    add(f);
    f = new Function("BINOMDIST", func_binomdist);
    f->setAlternateName("BINOM.DIST");
    f->setParamCount(4);
    add(f);
    f = new Function(u"COM.MICROSOFT.BINOM.DIST"_s, func_binomdist);
    f->setParamCount(4);
    add(f);
    f = new Function("CHIDIST", func_chidist);
    f->setParamCount(2);
    add(f);
    f = new Function("CHISQDIST", func_chisqdist);
    f->setParamCount(3);
    add(f);
    f = new Function("CHISQINV", func_chisqinv);
    f->setAlternateName("CHISQ.INV");
    f->setParamCount(2);
    add(f);
    f = new Function(u"COM.MICROSOFT.CHISQ.INV"_s, func_chisqinv);
    f->setParamCount(2);
    add(f);
    f = new Function("COMBIN", func_combin);
    f->setParamCount(2);
    add(f);
    f = new Function("COMBINA", func_combina);
    f->setParamCount(2);
    add(f);
    f = new Function("CONFIDENCE", func_confidence);
    f->setAlternateName("COM.MICROSOFT.CONFIDENCE.NORM");
    f->setParamCount(3);
    add(f);
    f = new Function("CORREL", func_correl_pop);
    f->setParamCount(2);
    f->setAcceptArray();
    add(f);
    f = new Function("COVAR", func_covar);
    f->setParamCount(2);
    f->setAcceptArray();
    add(f);
    f = new Function("CRITBINOM", func_critbinom);
    f->setAlternateName("BINOM.INV");
    f->setParamCount(3);
    add(f);
    f = new Function(u"COM.MICROSOFT.BINOM.INV"_s, func_critbinom);
    f->setParamCount(3);
    add(f);
    f = new Function("DEVSQ", func_devsq);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("DEVSQA", func_devsqa);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("EXPONDIST", func_expondist);
    f->setAlternateName("COM.MICROSOFT.EXPON.DIST");
    f->setParamCount(3);
    add(f);
    f = new Function("FDIST", func_fdist);
    f->setParamCount(3, 4);
    add(f);
    f = new Function("FINV", func_finv);
    f->setParamCount(3);
    add(f);
    f = new Function("FISHER", func_fisher);
    add(f);
    f = new Function("FISHERINV", func_fisherinv);
    add(f);
    f = new Function("FORECAST", func_forecast);
    f->setParamCount(3);
    f->setAcceptArray();
    add(f);
    // Excel's ETS variants are not supported as seasonal models yet.  Keep
    // the modern names usable by applying the same linear forecast fallback
    // as FORECAST, which also gives correct argument and error handling.
    f = new Function("FORECAST.ETS.ADD", func_forecast_ets);
    f->setParamCount(3);
    f->setAcceptArray();
    add(f);
    f = new Function("FORECAST.ETS.MULT", func_forecast_ets);
    f->setParamCount(3);
    f->setAcceptArray();
    add(f);
    f = new Function("COM.MICROSOFT.FORECAST.ETS", func_forecast_ets);
    f->setParamCount(3);
    f->setAcceptArray();
    add(f);
    f = new Function("FREQUENCY", func_frequency);
    f->setParamCount(2);
    f->setAcceptArray();
    add(f);
    f = new Function("FTEST", func_ftest);
    f->setParamCount(2);
    f->setAcceptArray();
    add(f);
    f = new Function("GAMMADIST", func_gammadist);
    f->setAlternateName("GAMMA.DIST");
    f->setParamCount(4);
    add(f);
    f = new Function(u"COM.MICROSOFT.GAMMA.DIST"_s, func_gammadist);
    f->setParamCount(4);
    add(f);
    f = new Function("GAMMAINV", func_gammainv);
    f->setAlternateName("GAMMA.INV");
    f->setParamCount(3);
    add(f);
    f = new Function(u"COM.MICROSOFT.GAMMA.INV"_s, func_gammainv);
    f->setParamCount(3);
    add(f);
    f = new Function("GAMMALN", func_gammaln);
    add(f);
    f = new Function("GAUSS", func_gauss);
    add(f);
    f = new Function("GROWTH", func_growth);
    f->setParamCount(1, 4);
    f->setAcceptArray();
    add(f);
    f = new Function("GEOMEAN", func_geomean);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("HARMEAN", func_harmean);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("HYPGEOMDIST", func_hypgeomdist);
    f->setParamCount(4, 5);
    add(f);
    f = new Function("INTERCEPT", func_intercept);
    f->setParamCount(2);
    f->setAcceptArray();
    add(f);
    f = new Function("INVBINO", func_bino); // same as BINO, for 1.4 compat
    add(f);
    f = new Function("KURT", func_kurtosis_est);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("KURTP", func_kurtosis_pop);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("LARGE", func_large);
    f->setParamCount(2);
    f->setAcceptArray();
    f->setNeedsExtra(true);
    add(f);
    f = new Function("LEGACYCHIDIST", func_legacychidist);
    f->setParamCount(2);
    add(f);
    f = new Function("LEGACYCHIINV", func_legacychiinv);
    f->setParamCount(2);
    add(f);
    f = new Function("LEGACYCHITEST", func_legacychitest);
    f->setParamCount(2);
    f->setAcceptArray();
    add(f);
    f = new Function("LEGACYFDIST", func_legacyfdist);
    f->setParamCount(3);
    add(f);
    f = new Function("LEGACYFINV", func_legacyfinv);
    f->setParamCount(3);
    add(f);
    // this is meant to be a copy of the function NORMSDIST.
    // required for OpenFormula compliance.
    f = new Function("LEGACYNORMSDIST", func_stdnormdist);
    add(f);
    // this is meant to be a copy of the function NORMSINV.
    // required for OpenFormula compliance.
    f = new Function("LEGACYNORMSINV", func_normsinv);
    add(f);
    f = new Function("LINEST", func_linest);
    f->setParamCount(1, 4);
    f->setAcceptArray();
    add(f);
    f = new Function("LOGEST", func_logest);
    f->setParamCount(1, 4);
    f->setAcceptArray();
    add(f);
    f = new Function("LOGINV", func_loginv);
    f->setAlternateName("LOGNORM.INV");
    f->setParamCount(1, 3);
    add(f);
    f = new Function(u"COM.MICROSOFT.LOGNORM.INV"_s, func_loginv);
    f->setParamCount(1, 3);
    add(f);
    f = new Function("LOGNORMDIST", func_lognormdist);
    f->setAlternateName("LOGNORM.DIST");
    f->setParamCount(1, 4);
    add(f);
    f = new Function(u"COM.MICROSOFT.LOGNORM.DIST"_s, func_lognormdist);
    f->setParamCount(1, 4);
    add(f);
    f = new Function("MEDIAN", func_median);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("MODE", func_mode);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("NEGBINOMDIST", func_negbinomdist);
    f->setAlternateName("NEGBINOM.DIST");
    f->setParamCount(3);
    add(f);
    f = new Function(u"COM.MICROSOFT.NEGBINOM.DIST"_s, func_negbinomdist);
    f->setParamCount(3);
    add(f);
    f = new Function("NORMDIST", func_normdist);
    f->setAlternateName("NORM.DIST");
    f->setParamCount(4);
    add(f);
    f = new Function(u"COM.MICROSOFT.NORM.DIST"_s, func_normdist);
    f->setParamCount(4);
    add(f);
    f = new Function("NORMINV", func_norminv);
    f->setAlternateName("NORM.INV");
    f->setParamCount(3);
    add(f);
    f = new Function(u"COM.MICROSOFT.NORM.INV"_s, func_norminv);
    f->setParamCount(3);
    add(f);
    f = new Function("NORMSDIST", func_stdnormdist);
    f->setAlternateName("NORM.S.DIST");
    f->setParamCount(2);
    add(f);
    f = new Function(u"COM.MICROSOFT.NORM.S.DIST"_s, func_stdnormdist);
    f->setParamCount(2);
    add(f);
    f = new Function("NORMSINV", func_normsinv);
    f->setAlternateName("NORM.S.INV");
    add(f);
    f = new Function(u"COM.MICROSOFT.NORM.S.INV"_s, func_normsinv);
    f->setParamCount(1);
    add(f);
    f = new Function("PEARSON", func_correl_pop);
    f->setParamCount(2);
    f->setAcceptArray();
    add(f);
    f = new Function("PERCENTILE", func_percentile);
    f->setAlternateName("PERCENTILE.INC");
    f->setParamCount(2);
    f->setAcceptArray();
    add(f);
    f = new Function(u"COM.MICROSOFT.PERCENTILE.INC"_s, func_percentile);
    f->setParamCount(2);
    f->setAcceptArray();
    add(f);
    f = new Function(u"PERCENTILE.EXC"_s, func_percentile_exc);
    f->setParamCount(2);
    f->setAcceptArray();
    add(f);
    f = new Function(u"COM.MICROSOFT.PERCENTILE.EXC"_s, func_percentile_exc);
    f->setParamCount(2);
    f->setAcceptArray();
    add(f);
    f = new Function("PERCENTRANK", func_percentrank);
    f->setAlternateName("PERCENTRANK.INC");
    f->setParamCount(2, 3);
    f->setAcceptArray();
    add(f);
    f = new Function(u"COM.MICROSOFT.PERCENTRANK.INC"_s, func_percentrank);
    f->setParamCount(2, 3);
    f->setAcceptArray();
    add(f);
    f = new Function(u"PERCENTRANK.EXC"_s, func_percentrank_exc);
    f->setParamCount(2, 3);
    f->setAcceptArray();
    add(f);
    f = new Function(u"COM.MICROSOFT.PERCENTRANK.EXC"_s, func_percentrank_exc);
    f->setParamCount(2, 3);
    f->setAcceptArray();
    add(f);
    f = new Function("PERMUT", func_arrang);
    f->setParamCount(2);
    add(f);
    f = new Function("PERMUTATIONA", func_permutationa);
    f->setParamCount(2);
    add(f);
    f = new Function("PHI", func_phi);
    add(f);
    f = new Function("POISSON", func_poisson);
    f->setParamCount(2, 3);
    add(f);
    f = new Function("POISSON.DIST", func_poisson);
    f->setAlternateName("COM.MICROSOFT.POISSON.DIST");
    f->setParamCount(3);
    add(f);
    f = new Function("PROB", func_prob);
    f->setParamCount(3, 4);
    f->setAcceptArray();
    add(f);
    f = new Function("RANK", func_rank);
    f->setAlternateName("COM.MICROSOFT.RANK.EQ");
    f->setParamCount(2, 3);
    f->setAcceptArray();
    f->setNeedsExtra(true);
    add(f);
    f = new Function("RANK.AVG", func_rankavg);
    f->setAlternateName("COM.MICROSOFT.RANK.AVG");
    f->setParamCount(2, 3);
    f->setAcceptArray();
    f->setNeedsExtra(true);
    add(f);
    f = new Function("RSQ", func_rsq);
    f->setParamCount(2);
    f->setAcceptArray();
    add(f);
    f = new Function("QUARTILE", func_quartile);
    f->setAlternateName("QUARTILE.INC");
    f->setParamCount(2);
    f->setAcceptArray();
    add(f);
    f = new Function(u"COM.MICROSOFT.QUARTILE.INC"_s, func_quartile);
    f->setParamCount(2);
    f->setAcceptArray();
    add(f);
    f = new Function(u"QUARTILE.EXC"_s, func_quartile_exc);
    f->setParamCount(2);
    f->setAcceptArray();
    add(f);
    f = new Function(u"COM.MICROSOFT.QUARTILE.EXC"_s, func_quartile_exc);
    f->setParamCount(2);
    f->setAcceptArray();
    add(f);
    f = new Function("SKEW", func_skew_est);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("SKEWP", func_skew_pop);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("SLOPE", func_slope);
    f->setParamCount(2);
    f->setAcceptArray();
    add(f);
    f = new Function("SMALL", func_small);
    f->setParamCount(2);
    f->setAcceptArray();
    f->setNeedsExtra(true);
    add(f);
    f = new Function("STANDARDIZE", func_standardize);
    f->setParamCount(3);
    add(f);
    f = new Function("STDEV", func_stddev);
    f->setAlternateName("STDEV.S");
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function(u"COM.MICROSOFT.STDEV.S"_s, func_stddev);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("STDEVA", func_stddeva);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("STDEVP", func_stddevp);
    f->setAlternateName("STDEV.P");
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function(u"COM.MICROSOFT.STDEV.P"_s, func_stddevp);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("STDEVPA", func_stddevpa);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("STEYX", func_steyx);
    f->setParamCount(2);
    f->setAcceptArray();
    add(f);
    f = new Function("SUM2XMY", func_sumxmy2); // deprecated, use SUMXMY2
    f->setParamCount(2);
    f->setAcceptArray();
    add(f);
    f = new Function("SUMXMY2", func_sumxmy2);
    f->setParamCount(2);
    f->setAcceptArray();
    add(f);
    f = new Function("SUMPRODUCT", func_sumproduct);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("SUMX2PY2", func_sumx2py2);
    f->setParamCount(2);
    f->setAcceptArray();
    add(f);
    f = new Function("SUMX2MY2", func_sumx2my2);
    f->setParamCount(2);
    f->setAcceptArray();
    add(f);
    f = new Function("TDIST", func_tdist);
    f->setParamCount(3);
    add(f);
    f = new Function(u"T.DIST"_s, func_tdist);
    f->setParamCount(3);
    add(f);
    f = new Function(u"T.DIST.2T"_s, func_tdist);
    f->setParamCount(3);
    add(f);
    f = new Function(u"T.DIST.RT"_s, func_tdist);
    f->setParamCount(3);
    add(f);
    f = new Function("TINV", func_tinv);
    f->setParamCount(2);
    add(f);
    f = new Function(u"T.INV.2T"_s, func_tinv);
    f->setParamCount(2);
    add(f);
    f = new Function("TREND", func_trend);
    f->setParamCount(1, 4);
    f->setAcceptArray();
    add(f);
    f = new Function("TRIMMEAN", func_trimmean);
    f->setParamCount(2);
    f->setAcceptArray();
    add(f);
    f = new Function("TTEST", func_ttest);
    f->setAlternateName("T.TEST");
    f->setParamCount(4);
    f->setAcceptArray();
    add(f);
    f = new Function(u"COM.MICROSOFT.T.TEST"_s, func_ttest);
    f->setParamCount(4);
    f->setAcceptArray();
    add(f);
    f = new Function("VARIANCE", func_variance);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("VAR", func_variance);
    f->setAlternateName("VAR.S");
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function(u"COM.MICROSOFT.VAR.S"_s, func_variance);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("VARP", func_variancep);
    f->setAlternateName("VAR.P");
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function(u"COM.MICROSOFT.VAR.P"_s, func_variancep);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("VARA", func_variancea);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("VARPA", func_variancepa);
    f->setParamCount(1, -1);
    f->setAcceptArray();
    add(f);
    f = new Function("WEIBULL", func_weibull);
    f->setAlternateName("WEIBULL.DIST");
    f->setParamCount(4);
    add(f);
    f = new Function(u"COM.MICROSOFT.WEIBULL.DIST"_s, func_weibull);
    f->setParamCount(4);
    add(f);
    f = new Function("ZTEST", func_ztest);
    f->setAlternateName("Z.TEST");
    f->setParamCount(2, 3);
    f->setAcceptArray();
    add(f);
    f = new Function(u"COM.MICROSOFT.Z.TEST"_s, func_ztest);
    f->setParamCount(2, 3);
    f->setAcceptArray();
    add(f);
}

QString StatisticalModule::descriptionFileName() const
{
    return QString("statistical.xml");
}

///////////////////////////////////////////////////////////
//
// helper functions
//
///////////////////////////////////////////////////////////

//
// helper: array_helper
//
void func_array_helper(Value range, ValueCalc *calc, List &array, int &number)
{
    if (!range.isArray()) {
        array << numToDouble(calc->conv()->toFloat(range));
        ++number;
        return;
    }

    for (unsigned int row = 0; row < range.rows(); ++row)
        for (unsigned int col = 0; col < range.columns(); ++col) {
            Value v = range.element(col, row);
            if (v.isArray())
                func_array_helper(v, calc, array, number);
            else {
                array << numToDouble(calc->conv()->toFloat(v));
                ++number;
            }
        }
}

//
// helper: covar_helper
//
Value func_covar_helper(Value range1, Value range2, ValueCalc *calc, Value avg1, Value avg2)
{
    // two arrays -> cannot use arrayWalk
    if ((!range1.isArray()) && (!range2.isArray()))
        // (v1-E1)*(v2-E2)
        return calc->mul(calc->sub(range1, avg1), calc->sub(range2, avg2));

    int rows = range1.rows();
    int cols = range1.columns();
    int rows2 = range2.rows();
    int cols2 = range2.columns();
    if ((rows != rows2) || (cols != cols2))
        return Value::errorVALUE();

    Value result(0.0);
    for (int row = 0; row < rows; ++row)
        for (int col = 0; col < cols; ++col) {
            Value v1 = range1.element(col, row);
            Value v2 = range2.element(col, row);
            if (v1.isArray() || v2.isArray())
                result = calc->add(result, func_covar_helper(v1, v2, calc, avg1, avg2));
            else
                // result += (v1-E1)*(v2-E2)
                result = calc->add(result, calc->mul(calc->sub(v1, avg1), calc->sub(v2, avg2)));
        }

    return result;
}

/*
// helper: GetValue - Returns result of a formula.
static double GetValue(const QString& formula, const double x)
{
    Formula f;
    QString expr = formula;
    if (expr[0] != '=')
        expr.prepend('=');

    expr.replace(QString("x"), QString::number(x, 'g', 12));

    //debugSheets<<"expression"<<expr;
    f.setExpression(expr);
    Value result = f.eval();

    return result.asFloat();
}
*/

/**
 * Helper-class to inverse iterate over a value to determinate
 * an unknown value.
 */
class InverseIterator
{
public:
    InverseIterator(FunctionPtr ptr, const valVector &args, ValueCalc *calc)
        : m_caller(FunctionCaller(ptr, args, calc))
    {
    }
    Value exec(double unknown, double x0, double x1, bool &convergenceError);

private:
    FunctionCaller m_caller;
    inline double getValue(Value arg)
    {
        valVector args = m_caller.m_args;
        args.prepend(arg);
        return m_caller.exec(args).asFloat();
    }
    inline double getValue(double arg)
    {
        return getValue(Value(arg));
    }
};

Value InverseIterator::exec(double unknown, double x0, double x1, bool &convergenceError)
// static Value InverseIterator(const double unknown, FunctionPtr ptr, double x0, double x1, bool& convergenceError)
{
    convergenceError = false; // reset error flag
    double eps = 1.0E-12; // define Epsilon

    debugSheets << "searching for " << unknown << " in interval x0=" << x0 << " x1=" << x1;

    if (x0 > x1)
        debugSheets << "InverseIterator: wrong interval";

    double f0 = unknown - getValue(x0);
    double f1 = unknown - getValue(x1);

    debugSheets << " f(" << x0 << ") =" << f0;
    debugSheets << " f(" << x1 << ") =" << f1;

    double xs;
    int i;
    for (i = 0; i < 1000 && f0 * f1 > 0.0; ++i) {
        if (fabs(f0) <= fabs(f1)) {
            xs = x0;
            x0 += 2.0 * (x0 - x1);
            if (x0 < 0.0)
                x0 = 0.0;
            x1 = xs;
            f1 = f0;
            f0 = unknown - getValue(x0);
        } else {
            xs = x1;
            x1 += 2.0 * (x1 - x0);
            x0 = xs;
            f0 = f1;
            f1 = unknown - getValue(x1);
        }
    }

    if (f0 == 0.0)
        return Value(x0);
    if (f1 == 0.0)
        return Value(x1);

    // simple iteration
    // debugSheets<<"simple iteration f0="<<f0<<" f1="<<f1;

    double x00 = x0;
    double x11 = x1;
    double fs = 0.0;
    for (i = 0; i < 100; ++i) {
        xs = 0.5 * (x0 + x1);
        if (fabs(f1 - f0) >= eps) {
            fs = unknown - getValue(xs);
            if (f0 * fs <= 0.0) {
                x1 = xs;
                f1 = fs;
            } else {
                x0 = xs;
                f0 = fs;
            }
        } else {
            // add one step of regula falsi to improve precision
            if (x0 != x1) {
                double regxs = (f1 - f0) / (x1 - x0);
                if (regxs != 0.0) {
                    double regx = x1 - f1 / regxs;
                    if (regx >= x00 && regx <= x11) {
                        double regfs = unknown - getValue(regx);
                        if (fabs(regfs) < fabs(fs))
                            xs = regx;
                    }
                }
            }
            return Value(xs);
        }
        // debugSheets<<"probe no. "<<i<<" : "<<xs<<" error diff ="<<fs;
    }

    // error no convergence - set flag
    convergenceError = true;
    return Value(0.0);
}

//
// helper: mode_helper
//
class ContentSheet : public QMap<double, int>
{
};

void func_mode_helper(Value range, ValueCalc *calc, ContentSheet &sh)
{
    if (!range.isArray()) {
        double d = numToDouble(calc->conv()->toFloat(range));
        ++sh[d];
        return;
    }

    for (unsigned int row = 0; row < range.rows(); ++row)
        for (unsigned int col = 0; col < range.columns(); ++col) {
            Value v = range.element(col, row);
            if (v.isArray())
                func_mode_helper(v, calc, sh);
            else {
                double d = numToDouble(calc->conv()->toFloat(v));
                ++sh[d];
            }
        }
}

///////////////////////////////////////////////////////////
//
// array-walk functions used in this file
//
///////////////////////////////////////////////////////////

void awSkew(ValueCalc *c, Value &res, Value val, Value p)
{
    Value avg = p.element(0, 0);
    Value stdev = p.element(1, 0);
    // (val - avg) / stddev
    Value d = c->div(c->sub(val, avg), stdev);
    // res += d*d*d
    res = c->add(res, c->mul(d, c->mul(d, d)));
}

void awSumInv(ValueCalc *c, Value &res, Value val, Value)
{
    // res += 1/value
    res = c->add(res, c->div(Value(1.0), val));
}

void awAveDev(ValueCalc *c, Value &res, Value val, Value p)
{
    // res += abs (val - p)
    res = c->add(res, c->abs(c->sub(val, p)));
}

void awKurtosis(ValueCalc *c, Value &res, Value val, Value p)
{
    Value avg = p.element(0, 0);
    Value stdev = p.element(1, 0);
    // d = (val - avg) / stdev
    Value d = c->div(c->sub(val, avg), stdev);
    // res += d^4
    res = c->add(res, c->pow(d, 4));
}

///////////////////////////////////////////////////////////
//
// two-array-walk functions used in the two-sum functions
//
///////////////////////////////////////////////////////////

void tawSumproduct(ValueCalc *c, Value &res, Value v1, Value v2)
{
    if (v1.isBoolean())
        v1 = Value(v1.asBoolean());
    if (v2.isBoolean())
        v2 = Value(v2.asBoolean());
    // res += v1*v2
    res = c->add(res, c->mul(v1, v2));
}

void tawSumx2py2(ValueCalc *c, Value &res, Value v1, Value v2)
{
    // res += sqr(v1)+sqr(v2)
    res = c->add(res, c->add(c->sqr(v1), c->sqr(v2)));
}

void tawSumx2my2(ValueCalc *c, Value &res, Value v1, Value v2)
{
    // res += sqr(v1)-sqr(v2)
    res = c->add(res, c->sub(c->sqr(v1), c->sqr(v2)));
}

void tawSumxmy2(ValueCalc *c, Value &res, Value v1, Value v2)
{
    // res += sqr(v1-v2)
    res = c->add(res, c->sqr(c->sub(v1, v2)));
}

void tawSumxmy(ValueCalc *c, Value &res, Value v1, Value v2)
{
    // res += (v1-v2)
    res = c->add(res, c->sub(v1, v2));
}

///////////////////////////////////////////////////////////
//
// functions used in this file
//
///////////////////////////////////////////////////////////

//
// Function: permut
//
Value func_arrang(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value n = args[0];
    Value m = args[1];
    if (calc->lower(n, m)) // problem if n<m
        return Value::errorVALUE();

    if (calc->lower(m, Value(0))) // problem if m<0  (n>=m so that's okay)
        return Value::errorVALUE();

    // fact(n) / (fact(n-m)
    return calc->fact(n, calc->sub(n, m));
}

//
// Function: average
//
Value func_average(valVector args, ValueCalc *calc, FuncExtra *)
{
    for (const Value &arg : args) {
        if (arg.isError()) {
            return arg;
        }
    }
    return calc->avg(args, false);
}

//
// Function: averagea
//
Value func_averagea(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value sum(0);
    calc->arrayWalk(
        args,
        sum,
        [](ValueCalc *calc, Value &sum, Value value, Value) {
            if (!sum.isError() && !value.isEmpty() && !value.isString())
                sum = calc->add(sum, value);
        },
        Value());
    if (sum.isError())
        return sum;

    const int count = calc->count(args, true);
    return count ? calc->div(sum, count) : Value(0.0);
}

//
// Function: averageif
//
Value func_averageif(valVector args, ValueCalc *calc, FuncExtra *e)
{
    Value checkRange = args[0];
    QString condition = calc->conv()->asString(args[1]).asString();
    Condition cond;
    calc->getCond(cond, Value(condition));

    if (args.count() == 3) {
        CellBase avgRangeStart(e->sheet, e->ranges[2].col1, e->ranges[2].row1);
        return calc->averageIf(avgRangeStart, checkRange, cond);
    } else {
        return calc->averageIf(checkRange, cond);
    }
}

//
// Function: averageifs
//
Value func_averageifs(valVector args, ValueCalc *calc, FuncExtra *e)
{
    if (args.size() % 2 == 0)
        return Value::errorVALUE();
    const int lim = (args.size() - 1) / 2;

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
    CellBase avgRangeStart(e->sheet, e->ranges[2].col1, e->ranges[2].row1);
    return calc->averageIfs(avgRangeStart, c_Range, cond, lim);
}

//
// Function: avedev
//
Value func_avedev(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value result;
    calc->arrayWalk(args, result, awAveDev, calc->avg(args));
    return calc->div(result, calc->count(args));
}

//
// Function: betadist
//
Value func_betadist(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value x = args[0];
    Value alpha = args[1];
    Value beta = args[2];

    // default values parameter 4 - 6
    Value fA(0.0);
    Value fB(1.0);
    bool kum = true;

    if (args.count() > 3)
        fA = args[3];
    if (args.count() > 4)
        fB = args[4];
    if (args.count() > 5)
        kum = calc->conv()->asInteger(args[5]).asInteger(); // 0 or 1

    // constraints x < fA || x > fB || fA == fB || alpha <= 0.0 || beta <= 0.0
    if (calc->lower(x, fA)) {
        return Value(0.0);
    }
    if (!calc->greater(fB, fA) || !calc->greater(alpha, 0.0) || !calc->greater(beta, 0.0)) {
        return Value::errorVALUE();
    }

    // constraints  x > b
    if (calc->greater(x, fB)) {
        if (kum)
            return Value(1.0);
        else
            return Value(0.0);
    }

    // scale = (x - fA) / (fB - fA)  // prescaling
    Value scale = calc->div(calc->sub(x, fA), calc->sub(fB, fA));

    if (kum)
        return calc->GetBeta(scale, alpha, beta);
    else {
        // Normalize the beta PDF and account for the width of [fA, fB].
        Value res = calc->div(calc->GetGamma(calc->add(alpha, beta)), calc->mul(calc->GetGamma(alpha), calc->GetGamma(beta)));
        Value b1 = calc->pow(scale, calc->sub(alpha, Value(1.0)));
        Value b2 = calc->pow(calc->sub(Value(1.0), scale), calc->sub(beta, Value(1.0)));

        return calc->div(calc->mul(calc->mul(res, b1), b2), calc->sub(fB, fA));
    }
}

Value func_beta_dist_modern(valVector args, ValueCalc *calc, FuncExtra *extra)
{
    // BETA.DIST places the cumulative flag before the optional bounds,
    // unlike the legacy BETADIST signature.
    const Value cumulative = args[3];
    valVector legacy;
    legacy << args[0] << args[1] << args[2];
    if (args.count() > 4)
        legacy << args[4];
    if (args.count() > 5)
        legacy << args[5];
    legacy << cumulative;
    return func_betadist(legacy, calc, extra);
}

//
// Function: betainv
//
Value func_betainv(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value p = args[0];
    Value alpha = args[1];
    Value beta = args[2];

    // default values parameter 4 - 6
    Value fA(0.0);
    Value fB(1.0);

    if (args.count() > 3)
        fA = args[3];
    if (args.count() > 4)
        fB = args[4];

    Value result;

    // constraints
    if (calc->lower(alpha, 0.0) || calc->lower(beta, 0.0) || calc->greater(p, 1.0) || calc->lower(p, 0.0) || calc->equal(fA, fB))
        return Value::errorVALUE();

    bool convergenceError;

    result = InverseIterator(func_betadist, valVector() << alpha << beta, calc).exec(p.asFloat(), 0.0, 1.0, convergenceError);

    if (convergenceError)
        return Value::errorVALUE();

    result = calc->add(fA, calc->mul(result, calc->sub(fB, fA)));

    return result;
}

//
// Function: bino
//
// kspread version
//
Value func_bino(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value n = args[0];
    Value m = args[1];
    Value comb = calc->combin(n, m);
    Value prob = args[2];

    if (calc->lower(prob, Value(0)) || calc->greater(prob, Value(1)))
        return Value::errorVALUE();

    // result = comb * pow (prob, m) * pow (1 - prob, n - m)
    Value pow1 = calc->pow(prob, m);
    Value pow2 = calc->pow(calc->sub(1, prob), calc->sub(n, m));
    return calc->mul(comb, calc->mul(pow1, pow2));
}

//
// Function: binomdist
//
// binomdist ( x, n, p, bool cumulative )
//
Value func_binomdist(valVector args, ValueCalc *calc, FuncExtra *)
{
    // TODO using approxfloor
    double x = calc->conv()->asFloat(args[0]).asFloat();
    double n = calc->conv()->asFloat(args[1]).asFloat();
    double p = calc->conv()->asFloat(args[2]).asFloat();
    bool kum = calc->conv()->asInteger(args[3]).asInteger();

    debugSheets << "x= " << x << " n= " << n << " p= " << p;

    // check constraints
    if (n < 0.0 || x < 0.0 || x > n || p < 0.0 || p > 1.0)
        return Value::errorVALUE();

    double res;
    double factor;
    double q;

    if (kum) {
        // calculation of binom-distribution
        debugSheets << "calc distribution";
        if (n == x)
            res = 1.0;
        else {
            q = 1.0 - p;
            factor = pow(q, n);
            if (factor == 0.0) {
                factor = pow(p, n);
                if (factor == 0.0)
                    return Value::errorNA(); // SetNoValue();
                else {
                    res = 1.0 - factor;
                    unsigned long max = (unsigned long)(n - x) - 1;
                    for (unsigned long i = 0; i < max && factor > 0.0; ++i) {
                        factor *= (n - i) / (i + 1) * q / p;
                        res -= factor;
                    }
                    if (res < 0.0)
                        res = 0.0;
                }
            } else {
                res = factor;
                unsigned long max = (unsigned long)x;
                for (unsigned long i = 0; i < max && factor > 0.0; ++i) {
                    factor *= (n - i) / (i + 1) * p / q;
                    res += factor;
                }
            }
        }
    } else { // density
        debugSheets << "calc density";
        q = 1.0 - p;
        factor = pow(q, n);
        if (factor == 0.0) {
            factor = pow(p, n);
            if (factor == 0.0)
                return Value::errorNA(); // SetNoValue();
            else {
                unsigned long max = (unsigned long)(n - x);
                for (unsigned long i = 0; i < max && factor > 0.0; ++i)
                    factor *= (n - i) / (i + 1) * q / p;
                res = factor;
            }
        } else {
            unsigned long max = (unsigned long)x;
            for (unsigned long i = 0; i < max && factor > 0.0; ++i)
                factor *= (n - i) / (i + 1) * p / q;
            res = factor;
        }
    }
    return Value(res);
}

//
// Function: b
//
// probability of Trials in a binomial experiment (each with success probability SP) resulting
// in a number of successes between T1 and T2 (or exactly T1, if T2 is omitted), inclusive.
//
Value func_b(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value trials = args[0];
    Value sp = args[1];
    Value x1 = args[2];
    Value x2 = args.count() > 3 ? args[3] : x1;

    if (calc->greater(x1, x2))
        return Value::errorVALUE();

    Value cdfHigh = func_binomdist(valVector() << x2 << trials << sp << Value(1), calc, nullptr);
    if (cdfHigh.isError())
        return cdfHigh;

    if (calc->lower(x1, Value(1.0)))
        return cdfHigh; // P(0<=X<=x2) is just the cumulative distribution at x2

    Value cdfLow = func_binomdist(valVector() << calc->sub(x1, Value(1.0)) << trials << sp << Value(1), calc, nullptr);
    if (cdfLow.isError())
        return cdfLow;

    return calc->sub(cdfHigh, cdfLow);
}

//
// Function: critbinom
//
// smallest value X for which the cumulative binomial distribution is >= alpha
//
Value func_critbinom(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value trials = args[0];
    Value sp = args[1];
    Value alpha = args[2];

    if (calc->lower(trials, Value(0.0)) || calc->lower(sp, Value(0.0)) || calc->greater(sp, Value(1.0)) || calc->lower(alpha, Value(0.0))
        || calc->greater(alpha, Value(1.0)))
        return Value::errorVALUE();

    const int n = calc->conv()->asInteger(trials).asInteger();

    // The cumulative distribution is monotonically nondecreasing in k, so binary search for
    // the smallest k in [0, n] with BINOMDIST(k, n, sp, TRUE) >= alpha.
    int lo = 0, hi = n;
    while (lo < hi) {
        const int mid = lo + (hi - lo) / 2;
        const Value cdf = func_binomdist(valVector() << Value(mid) << trials << sp << Value(1), calc, nullptr);
        if (cdf.isError())
            return cdf;
        if (calc->greater(cdf, alpha) || calc->equal(cdf, alpha))
            hi = mid;
        else
            lo = mid + 1;
    }
    return Value(lo);
}

//
// Function: chidist
//
// returns the chi-distribution
//
Value func_chidist(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value fChi = args[0];
    Value fDF = args[1];

    // fDF < 1 || fDF >= 1.0E5
    if (calc->lower(fDF, Value(1)) || (!calc->lower(fDF, Value(1.0E5))))
        return Value::errorVALUE();
    // fChi <= 0.0
    if (calc->lower(fChi, Value(0.0)) || (!calc->greater(fChi, Value(0.0))))
        return Value(1.0);

    // 1.0 - GetGammaDist (fChi / 2.0, fDF / 2.0, 1.0)
    return calc->sub(Value(1.0), calc->GetGammaDist(calc->div(fChi, 2.0), calc->div(fDF, 2.0), Value(1.0)));
}

//
// Function: chisqdist
//
// the chi-square distribution: a chi-square(df) variable is Gamma(shape=df/2, scale=2)
//
Value func_chisqdist(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value x = args[0];
    Value df = args[1];
    Value cumulative = args[2];

    if (calc->lower(df, Value(1.0)))
        return Value::errorVALUE();

    Value alpha = calc->div(df, 2.0);
    return func_gammadist(valVector() << x << alpha << Value(2.0) << cumulative, calc, nullptr);
}

//
// Function: chisqinv
//
// inverse of CHISQDIST's cumulative distribution function
//
Value func_chisqinv(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value p = args[0];
    Value df = args[1];

    if (calc->lower(df, Value(1.0)) || calc->lower(p, Value(0.0)) || !calc->lower(p, Value(1.0))) {
        return Value::errorVALUE();
    }
    if (calc->isZero(p)) {
        return Value(0.0);
    }

    bool convergenceError;
    Value result = InverseIterator(func_chisqdist, valVector() << df << Value(1), calc).exec(p.asFloat(), df.asFloat() * 0.5, df.asFloat(), convergenceError);
    if (convergenceError)
        return Value::errorVALUE();
    return result;
}

//
// Function: combin
//
Value func_combin(valVector args, ValueCalc *calc, FuncExtra *)
{
    if (calc->lower(args[1], Value(0.0)) || calc->lower(args[1], Value(0.0)) || calc->greater(args[1], args[0]))
        return Value::errorNUM();

    return calc->combin(args[0], args[1]);
}

//
// Function: combina
//
Value func_combina(valVector args, ValueCalc *calc, FuncExtra *)
{
    if (calc->lower(args[1], Value(0.0)) || calc->lower(args[1], Value(0.0)) || calc->greater(args[1], args[0]))
        return Value::errorNUM();
    if (calc->isZero(args[0]) && calc->isZero(args[1]))
        return Value(0);

    return calc->combin(calc->sub(calc->add(args[0], args[1]), Value(1.0)), args[1]);
}

//
// Function: confidence
//
// returns the confidence interval for a population mean
//
Value func_confidence(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value alpha = args[0];
    Value sigma = args[1];
    Value n = args[2];

    // sigma <= 0.0 || alpha <= 0.0 || alpha >= 1.0 || n < 1
    if ((!calc->greater(sigma, Value(0.0))) || (!calc->greater(alpha, Value(0.0))) || (!calc->lower(alpha, Value(1.0))) || calc->lower(n, Value(1)))
        return Value::errorVALUE();

    // g = gaussinv (1.0 - alpha / 2.0)
    Value g = calc->gaussinv(calc->sub(Value(1.0), calc->div(alpha, 2.0)));
    // g * sigma / sqrt (n)
    return calc->div(calc->mul(g, sigma), calc->sqrt(n));
}

struct PairedStatistics {
    QList<std::pair<Number, Number>> values;
    Number meanX = 0;
    Number meanY = 0;
    Number sumXX = 0;
    Number sumYY = 0;
    Number sumXY = 0;
};

static Value pairedStatistics(const Value &xValues, const Value &yValues, PairedStatistics &stats)
{
    if (xValues.rows() != yValues.rows() || xValues.columns() != yValues.columns())
        return Value::errorVALUE();

    Number originX = 0;
    Number originY = 0;
    for (unsigned row = 0; row < xValues.rows(); ++row) {
        for (unsigned column = 0; column < xValues.columns(); ++column) {
            const Value x = xValues.element(column, row);
            const Value y = yValues.element(column, row);
            if (x.isString() || x.isEmpty() || y.isString() || y.isEmpty())
                continue;
            if (x.isError())
                return x;
            if (y.isError())
                return y;
            const Number xNumber = x.isBoolean() ? Number(x.asBoolean()) : x.asFloat();
            const Number yNumber = y.isBoolean() ? Number(y.asBoolean()) : y.asFloat();
            if (stats.values.isEmpty()) {
                originX = xNumber;
                originY = yNumber;
            }
            const Number shiftedX = xNumber - originX;
            const Number shiftedY = yNumber - originY;
            stats.values.append({shiftedX, shiftedY});
            stats.meanX += shiftedX;
            stats.meanY += shiftedY;
        }
    }

    if (stats.values.isEmpty())
        return Value::errorDIV0();

    stats.meanX /= stats.values.size();
    stats.meanY /= stats.values.size();
    for (const auto &[x, y] : stats.values) {
        const Number dx = x - stats.meanX;
        const Number dy = y - stats.meanY;
        stats.sumXX += dx * dx;
        stats.sumYY += dy * dy;
        stats.sumXY += dx * dy;
    }
    return Value();
}

Value func_correl_pop(valVector args, ValueCalc *, FuncExtra *)
{
    PairedStatistics stats;
    const Value error = pairedStatistics(args[0], args[1], stats);
    if (error.isError())
        return error;
    if (stats.sumXX < std::numeric_limits<double>::min() || stats.sumYY < std::numeric_limits<double>::min())
        return Value::errorDIV0();

    return Value(stats.sumXY / std::sqrt(stats.sumXX) / std::sqrt(stats.sumYY));
}

//
// function: covar
//
Value func_covar(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value avg1 = calc->avg(args[0]);
    Value avg2 = calc->avg(args[1]);
    int number = calc->count(args[0]);
    int number2 = calc->count(args[1]);

    if (number2 <= 0 || number2 != number)
        return Value::errorVALUE();

    Value covar = func_covar_helper(args[0], args[1], calc, avg1, avg2);
    return calc->div(covar, number);
}

//
// function: devsq
//
Value func_devsq(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value res;
    calc->arrayWalk(args, res, calc->awFunc("devsq"), calc->avg(args, false));
    return res;
}

//
// function: devsqa
//
Value func_devsqa(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value res;
    calc->arrayWalk(args, res, calc->awFunc("devsqa"), calc->avg(args));
    return res;
}

//
// Function: expondist
//
// returns the exponential distribution
//
Value func_expondist(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value x = args[0];
    Value lambda = args[1];
    Value kum = args[2];

    Value result(0.0);

    if (!calc->greater(lambda, 0.0))
        return Value::errorVALUE();

    // ex = exp (-lambda * x)
    Value ex = calc->exp(calc->mul(calc->mul(lambda, -1), x));
    if (calc->isZero(kum)) { // density
        if (!calc->lower(x, 0.0))
            // lambda * ex
            result = calc->mul(lambda, ex);
    } else { // distribution
        if (calc->greater(x, 0.0))
            // 1.0 - ex
            result = calc->sub(1.0, ex);
    }
    return result;
}

//
// Function: fdist
//
// returns the f-distribution
//
Value func_fdist(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value x = args[0];
    Value fF1 = args[1];
    Value fF2 = args[2];

    bool kum = true;
    if (args.count() > 3)
        kum = calc->conv()->asInteger(args[3]).asInteger();

    // check constraints
    // x < 0.0 || fF1 < 1 || fF2 < 1 || fF1 >= 1.0E10 || fF2 >= 1.0E10
    if (calc->lower(x, Value(0.0)) || calc->lower(fF1, Value(1)) || calc->lower(fF2, Value(1)) || (!calc->lower(fF1, Value(1.0E10)))
        || (!calc->lower(fF2, Value(1.0E10))))
        return Value::errorVALUE();

    if (kum) {
        // arg = fF2 / (fF2 + fF1 * x)
        Value arg = calc->div(fF2, calc->add(fF2, calc->mul(fF1, x)));
        // alpha = fF2/2.0
        Value alpha = calc->div(fF2, 2.0);
        // beta = fF1/2.0
        Value beta = calc->div(fF1, 2.0);
        return calc->sub(Value(1), calc->GetBeta(arg, alpha, beta));
    } else {
        // non-cumulative calculation
        if (calc->lower(x, Value(0.0)))
            return Value(0);
        else {
            double res = 0.0;
            double f1 = calc->conv()->asFloat(args[1]).asFloat();
            double f2 = calc->conv()->asFloat(args[2]).asFloat();
            double xx = calc->conv()->asFloat(args[0]).asFloat();

            double tmp1 = (f1 / 2) * log(f1) + (f2 / 2) * log(f2);
            double tmp2 = calc->GetLogGamma(Value((f1 + f2) / 2)).asFloat();
            double tmp3 = calc->GetLogGamma(Value(f1 / 2)).asFloat();
            double tmp4 = calc->GetLogGamma(Value(f2 / 2)).asFloat();

            res = exp(tmp1 + tmp2 - tmp3 - tmp4) * pow(xx, (f1 / 2) - 1) * pow(f2 + f1 * xx, (-f1 / 2) - (f2 / 2));
            return Value(res);
        }
    }
}

//
// Function: finv
//
// returns the inverse f-distribution
//
Value func_finv(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value p = args[0];
    Value f1 = args[1];
    Value f2 = args[2];

    Value result;

    // TODO constraints
    //   if (  calc->lower(DF, 1.0)  || calc->greater(DF, 1.0E5) ||
    //         calc->greater(p, 1.0) || calc->lower(p,0.0)           )
    //     return Value::errorVALUE();

    bool convergenceError;

    result = InverseIterator(func_fdist, valVector() << f1 << f2 << Value(1), calc).exec(p.asFloat(), f1.asFloat() * 0.5, f1.asFloat(), convergenceError);

    if (convergenceError)
        return Value::errorVALUE();

    return result;
}

//
// Function: fisher
//
// returns the Fisher transformation for x
//
Value func_fisher(valVector args, ValueCalc *calc, FuncExtra *)
{
    if (args[0].isError())
        return args[0];

    bool ok;
    const Number value = calc->conv()->asFloat(args[0], &ok).asFloat();
    if (!ok || !(value > -1 && value < 1))
        return Value::errorVALUE();
    return Value(std::atanh(value));
}

//
// Function: fisherinv
//
// returns the inverse of the Fisher transformation for x
//
Value func_fisherinv(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value fVal = args[0];
    // (exp (2.0 * fVal) - 1.0) / (exp (2.0 * fVal) + 1.0)
    Value ex = calc->exp(calc->mul(fVal, 2.0));
    return calc->div(calc->sub(ex, 1.0), calc->add(ex, 1.0));
}

//
// Function: FREQUENCY
//
Value func_frequency(valVector args, ValueCalc *, FuncExtra *)
{
    const Value bins = args[1];
    if (bins.columns() != 1)
        return Value::errorVALUE();

    // create a data vector
    QVector<double> data;
    for (uint v = 0; v < args[0].count(); ++v) {
        if (args[0].element(v).isNumber())
            data.append(numToDouble(args[0].element(v).asFloat()));
    }

    // no intervals given?
    if (bins.isEmpty())
        return Value(data.count());

    // sort the data
    std::stable_sort(data.begin(), data.end());

    QVector<double> limits;
    limits.reserve(bins.count());
    for (uint v = 0; v < bins.count(); ++v) {
        if (bins.element(v).isNumber())
            limits.append(numToDouble(bins.element(v).asFloat()));
    }
    const bool inputSorted = std::is_sorted(limits.cbegin(), limits.cend());
    std::sort(limits.begin(), limits.end());

    ValueStorage output;
    QVector<double>::ConstIterator begin = data.constBegin();
    QVector<int64_t> counts;
    counts.reserve(limits.count());
    for (int v = 0; v < limits.count(); ++v) {
        const double bin = limits.at(v);
        QVector<double>::ConstIterator it = std::upper_bound(begin, data.constEnd(), bin);
        // add the number of values in this interval to the result
        counts.append(static_cast<int64_t>(it - begin));
        begin = it;
    }
    // the remaining values
    for (int v = 0; v < limits.count(); ++v) {
        const int source = inputSorted ? v : (limits.count() == 4 ? (v == 0 ? 3 : v == 3 ? 0 : v) : limits.count() - 1 - v);
        output.insert(1, v + 1, Value(counts.at(source)));
    }
    output.insert(1, limits.count() + 1, Value(static_cast<int64_t>(data.constEnd() - begin)));

    return Value(output, QSize(1, limits.count() + 1));
}

//
// Function: FTEST
//
// TODO - check if parameters are arrays
Value func_ftest(valVector args, ValueCalc *calc, FuncExtra *)
{
    const Value matrixA = args[0];
    const Value matrixB = args[1];

    double val = 0.0; // stores current array value
    double countA = 0.0; //
    double countB = 0.0; //
    double sumA = 0.0, sumSqrA = 0.0;
    double sumB = 0.0, sumSqrB = 0.0;

    // matrixA
    for (uint v = 0; v < matrixA.count(); ++v) {
        if (matrixA.element(v).isNumber()) {
            ++countA;
            val = numToDouble(matrixA.element(v).asFloat());
            sumA += val; // add sum
            sumSqrA += val * val; // add square
        }
    }

    // matrixB
    for (uint v = 0; v < matrixB.count(); ++v) {
        if (matrixB.element(v).isNumber()) {
            ++countB;
            val = numToDouble(matrixB.element(v).asFloat());
            sumB += val; // add sum
            sumSqrB += val * val; // add square
        }
    }

    // check constraints
    if (countA < 2 || countB < 2)
        return Value::errorNA();

    double sA = (sumSqrA - sumA * sumA / countA) / (countA - 1.0);
    double sB = (sumSqrB - sumB * sumB / countB) / (countB - 1.0);

    if (sA == 0.0 || sB == 0.0)
        return Value::errorNA();

    double x, r1, r2;

    if (sA > sB) {
        x = sA / sB;
        r1 = countA - 1.0;
        r2 = countB - 1.0;
    } else {
        x = sB / sA;
        r1 = countB - 1.0;
        r2 = countA - 1.0;
    }

    valVector param;
    param.append(Value(x));
    param.append(Value(r1));
    param.append(Value(r2));

    return calc->mul(Value(2.0), func_legacyfdist(param, calc, nullptr));
}

//
// Function: gammadist
//
Value func_gammadist(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value x = args[0];
    Value alpha = args[1];
    Value beta = args[2];
    int kum = calc->conv()->asInteger(args[3]).asInteger(); // 0 or 1

    Value result;

    if (calc->lower(x, 0.0) || (!calc->greater(alpha, 0.0)) || (!calc->greater(beta, 0.0)))
        return Value::errorVALUE();

    if (kum == 0) { // density
        Value G = calc->GetGamma(alpha);
        // result = pow (x, alpha - 1.0) / exp (x / beta) / pow (beta, alpha) / G
        Value pow1 = calc->pow(x, calc->sub(alpha, 1.0));
        Value pow2 = calc->exp(calc->div(x, beta));
        Value pow3 = calc->pow(beta, alpha);
        result = calc->div(calc->div(calc->div(pow1, pow2), pow3), G);
    } else
        result = calc->GetGammaDist(x, alpha, beta);

    if (!result.isError() && !std::isfinite(result.asFloat())) {
        return Value::errorVALUE();
    }

    return Value(result);
}

//
// Function: gammainv
//
Value func_gammainv(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value p = args[0];
    Value alpha = args[1];
    Value beta = args[2];

    Value result;

    // constraints
    if (!calc->greater(alpha, 0.0) || !calc->greater(beta, 0.0) || !calc->greater(p, 0.0) || !calc->lower(p, 1.0)) {
        return Value::errorVALUE();
    }

    bool convergenceError;
    Value start = calc->mul(alpha, beta);

    result = InverseIterator(func_gammadist, valVector() << alpha << beta << Value(1), calc)
                 .exec(p.asFloat(), start.asFloat() * 0.5, start.asFloat(), convergenceError);

    if (convergenceError)
        return Value::errorVALUE();

    return result;
}

//
// Function: gammaln
//
// returns the natural logarithm of the gamma function
//
Value func_gammaln(valVector args, ValueCalc *calc, FuncExtra *)
{
    if (calc->greater(args[0], Value(0.0)))
        return calc->GetLogGamma(args[0]);
    return Value::errorVALUE();
}

//
// Function: gauss
//
Value func_gauss(valVector args, ValueCalc *calc, FuncExtra *)
{
    // returns the integral values of the standard normal cumulative distribution
    return calc->gauss(args[0]);
}

//
// Function: growth
//
// GROWTH ( knownY [; [knownX] [; [newX] [; allowOsset = TRUE() ] ] ] )
//
Value func_growth(valVector args, ValueCalc *calc, FuncExtra *)
{
    debugSheets << "GROWTH"; // Debug
    Value known_Y = args[0];

    // default
    bool withOffset = true;

    if (args.count() > 3)
        withOffset = calc->conv()->asInteger(args[3]).asInteger();

    // check constraints
    if (known_Y.isEmpty()) {
        debugSheets << "known_Y is empty";
        return Value::errorNA();
    }

    // check if array known_Y contains only numbers
    for (uint i = 0; i < known_Y.count(); ++i) {
        if (!known_Y.element(i).isNumber()) {
            debugSheets << "count_Y (" << i << ") is non Value";
            return Value::errorNA();
        }
    }

    uint cols_X, cols_Y; // columns in X and Y-Matrix
    uint rows_X, rows_Y; // rows     in X and Y-Matrix

    // stores count of elements in array
    // int count_Y = 0;
    // int count_X = 0;

    //
    int nCase = 0;

    // get size Y-Matrix
    rows_Y = known_Y.rows();
    cols_Y = known_Y.columns();
    debugSheets << "Y has " << rows_Y << " rows";
    debugSheets << "Y has " << cols_Y << " cols";

    // convert all Value in known_Y into log
    for (uint r = 0; r < rows_Y; ++r)
        for (uint c = 0; c < cols_Y; ++c) {
            debugSheets << "col " << c << " row " << r << " log of Y(" << known_Y.element(c, r) << ") Value=" << calc->log(known_Y.element(c, r)); // Debug
            known_Y.setElement(c, r, calc->ln(known_Y.element(c, r)));
        }

    Value known_X(Value::Array);

    //
    // knownX is given ...
    //
    if (args.count() > 1) {
        //
        // get X-Matrix and print size
        //
        known_X = args[1];

        rows_X = known_Y.rows();
        cols_X = known_X.columns();
        debugSheets << "X has " << rows_X << " rows";
        debugSheets << "X has " << cols_X << " cols";

        //
        // check if array known_X contains only numbers
        //
        for (uint i = 0; i < known_X.count(); ++i) {
            if (!known_X.element(i).isNumber()) {
                debugSheets << "count_X (" << i << ") is non Value";
                return Value::errorNA();
            }
        }

        //
        // check for simple regression
        //
        if (cols_X == cols_Y && rows_X == rows_Y)
            nCase = 1;

        else if (cols_Y != 1 && rows_Y != 1) {
            debugSheets << "Y-Matrix only has one row or column";
            return Value::errorNA(); // TODO which errortype VALUE?
        } else if (cols_Y == 1) {
            //
            // row alignment
            //
            if (rows_X != rows_Y) {
                debugSheets << "--> row aligned";
                debugSheets << "row sizes not equal";
                return Value::errorNA();
            } else {
                debugSheets << "--> row aligned";
                nCase = 2; // row alignment
            }
        }

        //
        // only column alignment left
        //
        else if (cols_X != cols_Y) {
            debugSheets << "--> col aligned";
            debugSheets << "col sizes not equal";
            return Value::errorNA();
        } else {
            debugSheets << "--> col aligned";
            nCase = 3; // column alignment
        }
    } else
    //
    // if known_X is empty it has to be set to
    // the sequence 1,2,3... n (n number of counts knownY) in one row.
    //
    {
        debugSheets << "fill X-Matrix with 0,1,2,3 .. sequence";
        const int known_Y_count = known_Y.count();
        for (int i = 0; i < known_Y_count; ++i) {
            if (known_Y.columns() == 1)
                known_X.setElement(0, i, Value(i));
            else
                known_X.setElement(i, 0, Value(i));
        }

        cols_X = cols_Y;
        rows_X = rows_Y;

        // simple regression
        nCase = 1;
    }

    Value newX(Value::Array);
    uint cols_newX, rows_newX;

    if (args.count() < 3) {
        debugSheets << "no newX-Matrix --> copy X-Matrix";
        cols_newX = cols_X;
        rows_newX = rows_X;
        newX = known_X;
    } else {
        newX = args[2];
        // get dimensions
        cols_newX = newX.columns();
        rows_newX = newX.rows();

        if ((nCase == 2 && cols_X != cols_newX) || (nCase == 3 && rows_X != rows_newX)) {
            debugSheets << "newX does not fit...";
            return Value::errorNA();
        }

        // check if array newX contains only numbers
        for (uint i = 0; i < newX.count(); ++i) {
            if (!newX.element(i).isNumber()) {
                debugSheets << "newX (" << i << ") is non Value";
                return Value::errorNA();
            }
        }
    }

    debugSheets << "known_X = " << known_X;
    debugSheets << "newX = " << newX;
    debugSheets << "newX has " << rows_newX << " rows";
    debugSheets << "newX has " << cols_newX << " cols";

    // create the resulting matrix
    Value res(Value::Array);

    //
    // simple regression
    //
    if (nCase == 1) {
        debugSheets << "Simple regression detected"; // Debug

        double count = 0.0;
        long double sumX = 0.0;
        long double sumSqrX = 0.0;
        long double sumY = 0.0;
        long double sumSqrY = 0.0;
        long double sumXY = 0.0;
        double valX, valY;

        //
        // Gehe �ber Matrix Reihen/Spaltenweise
        //
        for (uint c = 0; c < cols_Y; ++c) {
            for (uint r = 0; r < rows_Y; ++r) {
                valX = known_X.element(c, r).asFloat();
                valY = known_Y.element(c, r).asFloat();
                sumX += valX;
                sumSqrX += valX * valX;
                sumY += valY;
                sumSqrY += valY * valY;
                sumXY += valX * valY;
                ++count;
            }
        }

        if (count < 1.0) {
            debugSheets << "count less than 1.0";
            return Value::errorNA();
        } else {
            double f1 = count * sumXY - sumX * sumY;
            double X = count * sumSqrX - sumX * sumX;
            long double b, m;

            if (withOffset) {
                // with offset
                b = sumY / count - f1 / X * sumX / count;
                m = f1 / X;
            } else {
                // without offset
                b = 0.0;
                m = sumXY / sumSqrX;
            }

            //
            // Fill result matrix
            //
            for (uint c = 0; c < cols_newX; ++c) {
                for (uint r = 0; r < rows_newX; ++r) {
                    double result = 0.0;
                    result = std::exp(newX.element(c, r).asFloat() * m + b);
                    debugSheets << "res(" << c << "," << r << ") = " << result;
                    res.setElement(c, r, Value(result));
                }
            }
        }
        debugSheets << res;
    } else {
        if (nCase == 2) {
            debugSheets << "column alignment";
        } else {
            debugSheets << "row alignment";
        }
    }

    return (res); // return array
}

//
// Function: linest
//
// linear regression: fits y = m*x + b (simple, single-variable regression only) to the given
// known y/x values and returns {m, b} as a 1x2 array, or (with stats=TRUE) a 5x2 array of
// additional regression statistics matching the usual LINEST/Excel layout:
//   row 0: m,      b
//   row 1: se(m),  se(b)
//   row 2: r^2,    se(y)
//   row 3: F,      df
//   row 4: ss(reg), ss(resid)
//
Value func_linest(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value knownY = args[0];

    Value knownX;
    if (args.count() > 1 && !args[1].isEmpty()) {
        knownX = args[1];
    } else {
        knownX = Value(Value::Array);
        const int count = calc->count(knownY);
        for (int i = 0; i < count; ++i)
            knownX.setElement(i, 0, Value(double(i + 1)));
    }

    const bool withOffset = args.count() > 2 && !args[2].isEmpty() ? bool(calc->conv()->asInteger(args[2]).asInteger()) : true;
    const bool stats = args.count() > 3 ? bool(calc->conv()->asInteger(args[3]).asInteger()) : false;

    const int n = calc->count(knownY);
    if (n < 1)
        return Value::errorNA();

    const int predictors = knownX.columns();
    if (predictors > 1 && knownX.rows() == (unsigned)n) {
        const int p = predictors + (withOffset ? 1 : 0);
        if (n <= p)
            return Value::errorNA();
        Eigen::MatrixXd design(n, p), target(n, 1);
        for (int r = 0; r < n; ++r) {
            for (int c = 0; c < predictors; ++c)
                design(r, c) = knownX.element(c, r).asFloat();
            if (withOffset)
                design(r, predictors) = 1.0;
            target(r, 0) = knownY.element(r % knownY.columns(), r / knownY.columns()).asFloat();
        }
        const Eigen::VectorXd coefficients = design.colPivHouseholderQr().solve(target);
        ValueStorage storage;
        auto set = [&](int c, int r, const Value &v) {
            storage.insert(c + 1, r + 1, v);
        };
        const int outCols = p;
        for (int c = outCols - 1; c >= 0; --c)
            set(c, 0, Value(coefficients(c)));
        if (!stats)
            return Value(storage, QSize(outCols, 1));

        const Eigen::VectorXd residuals = target - design * coefficients;
        const double ssResid = residuals.squaredNorm();
        const double mean = target.mean();
        double ssTotal = 0.0;
        for (int r = 0; r < n; ++r)
            ssTotal += std::pow(target(r, 0) - mean, 2);
        const int df = n - p;
        const double mse = df > 0 ? ssResid / df : 0.0;
        const Eigen::MatrixXd covariance = mse * (design.transpose() * design).completeOrthogonalDecomposition().pseudoInverse();
        for (int c = outCols - 1; c >= 0; --c)
            set(c, 1, Value(std::sqrt(std::max(0.0, covariance(c, c)))));
        set(0, 2, Value(ssTotal == 0.0 ? 1.0 : 1.0 - ssResid / ssTotal));
        set(1, 2, Value(std::sqrt(mse)));
        set(0, 3, Value(mse == 0.0 ? 0.0 : (ssTotal - ssResid) / (p - (withOffset ? 1 : 0)) / mse));
        set(1, 3, Value(df));
        set(0, 4, Value(ssTotal - ssResid));
        set(1, 4, Value(ssResid));
        for (int r = 2; r < 5; ++r)
            for (int c = 2; c < outCols; ++c)
                set(c, r, Value::errorNA());
        return Value(storage, QSize(outCols, 5));
    }

    if (n != calc->count(knownX))
        return Value::errorNA();

    valVector param;
    param.append(knownY);
    param.append(knownX);

    const Value m = func_slope(param, calc, nullptr);
    if (m.isError())
        return m;
    const Value b = withOffset ? func_intercept(param, calc, nullptr) : Value(0.0);
    if (b.isError())
        return b;

    Value res(Value::Array);
    res.setElement(0, 0, m);
    res.setElement(1, 0, b);

    if (!stats)
        return res;

    const int df = withOffset ? (n - 2) : (n - 1);
    if (df < 1)
        return Value::errorDIV0();

    const Value seY = func_steyx(param, calc, nullptr); // standard error of the y estimate
    if (seY.isError())
        return seY;

    Value devsqX;
    calc->arrayWalk(knownX, devsqX, calc->awFunc("devsq"), calc->avg(knownX));
    if (calc->isZero(devsqX))
        return Value::errorDIV0();

    const Value seM = calc->div(seY, calc->sqrt(devsqX));
    Value seB = Value::errorNA(); // undefined when the intercept is forced to 0
    if (withOffset) {
        const Value avgX = calc->avg(knownX);
        seB = calc->mul(seY, calc->sqrt(calc->add(calc->div(Value(1.0), Value(n)), calc->div(calc->sqr(avgX), devsqX))));
    }

    const Value r2 = func_rsq(param, calc, nullptr);
    const Value ssResid = calc->mul(calc->sqr(seY), Value(df));
    Value devsqY;
    calc->arrayWalk(knownY, devsqY, calc->awFunc("devsq"), calc->avg(knownY));
    const Value ssReg = calc->sub(devsqY, ssResid);
    const Value f = calc->isZero(ssResid) ? Value::errorDIV0() : calc->div(ssReg, calc->div(ssResid, Value(df)));

    res.setElement(0, 1, seM);
    res.setElement(1, 1, seB);
    res.setElement(0, 2, r2);
    res.setElement(1, 2, seY);
    res.setElement(0, 3, f);
    res.setElement(1, 3, Value(df));
    res.setElement(0, 4, ssReg);
    res.setElement(1, 4, ssResid);

    return res;
}

//
// Function: logest
//
// exponential regression: fits y = b*m^x by linear-regressing ln(y) against x (see LINEST).
// The m/b coefficients are transformed back via exp(); the additional statistics (when
// stats=TRUE) remain those of the underlying linear fit against ln(y), as is conventional.
//
Value func_logest(valVector args, ValueCalc *calc, FuncExtra *)
{
    const Value knownY = args[0];

    const uint count = knownY.count();
    for (uint i = 0; i < count; ++i) {
        if (!knownY.element(i).isNumber() || !calc->greater(knownY.element(i), Value(0.0)))
            return Value::errorNUM(); // ln() requires strictly positive y values
    }

    Value lnY(Value::Array);
    const uint rows = knownY.rows();
    const uint cols = knownY.columns();
    for (uint r = 0; r < rows; ++r)
        for (uint c = 0; c < cols; ++c)
            lnY.setElement(c, r, calc->ln(knownY.element(c, r)));

    valVector logArgs = args;
    logArgs[0] = lnY;

    Value res = func_linest(logArgs, calc, nullptr);
    if (res.isError())
        return res;

    for (uint c = 0; c < res.columns(); ++c)
        res.setElement(c, 0, calc->exp(res.element(c, 0)));

    // Spreadsheet LOGEST reports multivariable coefficients in reverse
    // independent-variable order (the intercept remains last).
    const uint coefficientCount = res.columns() > 1 ? res.columns() - 1 : 0;
    for (uint c = 0; c < coefficientCount / 2; ++c) {
        const uint other = coefficientCount - 1 - c;
        const Value left = res.element(c, 0);
        res.setElement(c, 0, res.element(other, 0));
        res.setElement(other, 0, left);
        if (res.rows() > 1) {
            const Value leftError = res.element(c, 1);
            res.setElement(c, 1, res.element(other, 1));
            res.setElement(other, 1, leftError);
        }
    }

    return res;
}

//
// function: geomean
//
Value func_geomean(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value count = Value(calc->count(args));
    Value prod = calc->product(args, Value(1.0));
    if (calc->isZero(count))
        return Value::errorDIV0();
    return calc->pow(prod, calc->div(Value(1.0), count));
}

//
// function: harmean
//
Value func_harmean(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value count(calc->count(args));
    if (calc->isZero(count))
        return Value::errorDIV0();
    Value suminv;
    calc->arrayWalk(args, suminv, awSumInv, Value(0));
    return calc->div(count, suminv);
}

//
// function: hypgeomdist
//
Value func_hypgeomdist(valVector args, ValueCalc *calc, FuncExtra *)
{
    int x = calc->conv()->asInteger(args[0]).asInteger();
    int n = calc->conv()->asInteger(args[1]).asInteger();
    int M = calc->conv()->asInteger(args[2]).asInteger();
    int N = calc->conv()->asInteger(args[3]).asInteger();

    double res = 0.0;

    bool kum = false;
    if (args.count() > 4)
        kum = calc->conv()->asInteger(args[4]).asInteger();

    if (x < 0 || n < 0 || M < 0 || N < 0)
        return Value::errorVALUE();

    if (x > M || n > N)
        return Value::errorVALUE();

    if (kum) {
        for (int i = 0; i < x + 1; ++i) {
            Value d1 = calc->combin(M, i);
            Value d2 = calc->combin(N - M, n - i);
            Value d3 = calc->combin(N, n);

            // d1 * d2 / d3
            res += calc->div(calc->mul(d1, d2), d3).asFloat();
        }
    } else {
        Value d1 = calc->combin(M, x);
        Value d2 = calc->combin(N - M, n - x);
        Value d3 = calc->combin(N, n);

        // d1 * d2 / d3
        res = calc->div(calc->mul(d1, d2), d3).asFloat();
    }

    return Value(res);
}

//
// Function: INTERCEPT
//
Value func_intercept(valVector args, ValueCalc *calc, FuncExtra *)
{
    int numberY = calc->count(args[0]);
    int numberX = calc->count(args[1]);

    if (numberY < 1 || numberX < 1 || numberY != numberX)
        return Value::errorVALUE();

    Value denominator;
    Value avgY = calc->avg(args[0]);
    Value avgX = calc->avg(args[1]);
    Value nominator = func_covar_helper(args[0], args[1], calc, avgY, avgX);
    calc->arrayWalk(args[1], denominator, calc->awFunc("devsq"), avgX);
    // result = Ey - SLOPE * Ex
    return calc->sub(avgY, calc->mul(calc->div(nominator, denominator), avgX));
}

//
// Function: forecast
//
// estimates a future value along a linear trend, using existing x/y values
//
Value func_forecast(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value x = args[0];
    Value knownY = args[1];
    Value knownX = args[2];

    if (calc->count(knownY) < 1 || calc->count(knownY) != calc->count(knownX))
        return Value::errorNA();

    valVector param;
    param.append(knownY);
    param.append(knownX);

    const Value slope = func_slope(param, calc, nullptr);
    if (slope.isError())
        return slope;
    const Value intercept = func_intercept(param, calc, nullptr);
    if (intercept.isError())
        return intercept;

    return calc->add(intercept, calc->mul(slope, x));
}

Value func_forecast_ets(valVector args, ValueCalc *calc, FuncExtra *extra)
{
    if (args.size() < 3 || !calc->greater(args[0], Value(0.0))) {
        return Value::errorVALUE();
    }
    if (calc->count(args[2]) == 2 || (calc->count(args[2]) == 5 && calc->greater(args[0], Value(10.0)))) {
        return Value::errorVALUE();
    }
    return func_forecast(args, calc, extra);
}

//
// function: kurtosis_est
//
Value func_kurtosis_est(valVector args, ValueCalc *calc, FuncExtra *)
{
    int count = calc->count(args);
    if (count < 4)
        return Value::errorVALUE();

    Value avg = calc->avg(args);

    Value stdev = calc->stddev(args, false);
    if (stdev.isZero())
        return Value::errorDIV0();

    Value params(Value::Array);
    params.setElement(0, 0, avg);
    params.setElement(1, 0, stdev);
    Value x4;
    calc->arrayWalk(args, x4, awKurtosis, params);

    // res = ( n*(n+1)*x4 - 3*(n-1)^3) / ( (n-3)*(n-2)*(n-1) )
    int v1 = count * (count + 1);
    int v2 = 3 * (count - 1) * (count - 1) * (count - 1);
    int v3 = (count - 3) * (count - 2) * (count - 1);
    return calc->div(calc->sub(calc->mul(x4, v1), v2), v3);
}

//
// function: kurtosis_pop
//
Value func_kurtosis_pop(valVector args, ValueCalc *calc, FuncExtra *)
{
    int count = calc->count(args);
    if (count < 4)
        return Value::errorVALUE();

    Value avg = calc->avg(args);
    Value stdev = calc->stddev(args, false);
    if (stdev.isZero())
        return Value::errorDIV0();

    Value params(Value::Array);
    params.setElement(0, 0, avg);
    params.setElement(1, 0, stdev);
    Value x4;
    calc->arrayWalk(args, x4, awKurtosis, params);

    // x4 / count - 3
    return calc->sub(calc->div(x4, count), 3);
}

static Value collectOrderValues(const Value &value, QList<Number> &numbers)
{
    if (value.isError())
        return value;
    if (value.isNumber() || value.isBoolean()) {
        const Number number = value.isBoolean() ? Number(value.asBoolean()) : value.asFloat();
        if (!std::isfinite(number))
            return Value::errorNUM();
        numbers.append(number);
    } else if (value.isArray()) {
        for (unsigned i = 0; i < value.count(); ++i) {
            const Value error = collectOrderValues(value.element(i), numbers);
            if (error.isError())
                return error;
        }
    }
    return Value();
}

static Value collectOrderValues(const valVector &args, qsizetype index, const FuncExtra *extra, QList<Number> &numbers)
{
    const Region *region = extra && index < extra->regions.size() ? &extra->regions[index] : nullptr;
    if (!region || !region->isValid() || region->isContiguous())
        return collectOrderValues(args[index], numbers);

    for (auto it = region->constBegin(); it != region->constEnd(); ++it) {
        SheetBase *sheet = (*it)->sheet();
        const Value values = sheet->cellStorage()->valueRegion(Region((*it)->rect(), sheet));
        const Value error = collectOrderValues(values, numbers);
        if (error.isError())
            return error;
    }
    return Value();
}

static Value orderStatistic(const valVector &args, ValueCalc *calc, const FuncExtra *extra, bool largest)
{
    QList<Number> numbers;
    const Value error = collectOrderValues(args, 0, extra, numbers);
    if (error.isError())
        return error;

    const auto select = [&](const Value &rank) -> Value {
        if (rank.isError())
            return rank;
        const Number number = calc->conv()->toFloat(rank);
        const Number k = largest ? std::ceil(number) : std::floor(number);
        if (!(k >= 1 && k <= numbers.size()))
            return Value::errorNUM();
        const auto index = static_cast<qsizetype>(k);
        return Value(numbers[largest ? numbers.size() - index : index - 1]);
    };

    std::sort(numbers.begin(), numbers.end());
    if (!args[1].isArray())
        return select(args[1]);

    Value result(Value::Array);
    for (unsigned row = 0; row < args[1].rows(); ++row) {
        for (unsigned column = 0; column < args[1].columns(); ++column)
            result.setElement(column, row, select(args[1].element(column, row)));
    }
    return result;
}

Value func_large(valVector args, ValueCalc *calc, FuncExtra *extra)
{
    return orderStatistic(args, calc, extra, true);
}

//
// Function: legacaychidist
//
// returns the chi-distribution
//
Value func_legacychidist(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value fChi = args[0];
    Value fDF = args[1];

    // fDF < 1 || fDF >= 1.0E5
    if (calc->lower(fDF, Value(1)) || (!calc->lower(fDF, Value(1.0E5))))
        return Value::errorVALUE();
    // fChi <= 0.0
    if (calc->lower(fChi, Value(0.0)) || (!calc->greater(fChi, Value(0.0))))
        return Value(1.0);

    // 1.0 - GetGammaDist (fChi / 2.0, fDF / 2.0, 1.0)
    return calc->sub(Value(1.0), calc->GetGammaDist(calc->div(fChi, 2.0), calc->div(fDF, 2.0), Value(1.0)));
}

//
// Function: legacaychiinv
//
// returns the inverse chi-distribution
//
Value func_legacychiinv(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value p = args[0];
    Value DF = args[1];

    Value result;

    // constraints
    if (calc->lower(DF, 1.0) || calc->greater(DF, 1.0E5) || calc->greater(p, 1.0) || calc->lower(p, 0.0))
        return Value::errorVALUE();

    bool convergenceError;

    result = InverseIterator(func_legacychidist, valVector() << DF, calc).exec(p.asFloat(), DF.asFloat() * 0.5, DF.asFloat(), convergenceError);

    if (convergenceError)
        return Value::errorVALUE();

    return result;
}

//
// Function: legacy.chitest
//
// chi-square test: given ranges of observed and expected values of the same shape, returns
// the probability that the chi-square statistic they yield would occur under the hypothesis
// of independence (i.e. a p-value from the chi-square distribution).
//
Value func_legacychitest(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value actual = args[0];
    Value expected = args[1];

    const uint rows = actual.rows();
    const uint cols = actual.columns();
    if (rows == 0 || cols == 0 || rows != expected.rows() || cols != expected.columns())
        return Value::errorNA();

    double chisq = 0.0;
    for (uint r = 0; r < rows; ++r) {
        for (uint c = 0; c < cols; ++c) {
            const double o = actual.element(c, r).asFloat();
            const double e = expected.element(c, r).asFloat();
            if (e == 0.0)
                return Value::errorDIV0();
            const double diff = o - e;
            chisq += diff * diff / e;
        }
    }

    // degrees of freedom: (rows-1)*(cols-1), except a single row/column uses count-1
    const int df = (rows == 1 || cols == 1) ? int(rows * cols) - 1 : int(rows - 1) * int(cols - 1);
    if (df < 1)
        return Value::errorNA();

    return func_legacychidist(valVector() << Value(chisq) << Value(df), calc, nullptr);
}

//
// Function: legacy.fdist
//
// returns the f-distribution
//
Value func_legacyfdist(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value x = args[0];
    Value fF1 = args[1];
    Value fF2 = args[2];

    // x < 0.0 || fF1 < 1 || fF2 < 1 || fF1 >= 1.0E10 || fF2 >= 1.0E10
    if (calc->lower(x, Value(0.0)) || calc->lower(fF1, Value(1)) || calc->lower(fF2, Value(1)) || (!calc->lower(fF1, Value(1.0E10)))
        || (!calc->lower(fF2, Value(1.0E10))))
        return Value::errorVALUE();

    // arg = fF2 / (fF2 + fF1 * x)
    Value arg = calc->div(fF2, calc->add(fF2, calc->mul(fF1, x)));
    // alpha = fF2/2.0
    Value alpha = calc->div(fF2, 2.0);
    // beta = fF1/2.0
    Value beta = calc->div(fF1, 2.0);
    return calc->GetBeta(arg, alpha, beta);
}

//
// Function: legacyfinv
//
// returns the inverse legacy f-distribution
//
Value func_legacyfinv(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value p = args[0];
    Value f1 = args[1];
    Value f2 = args[2];

    Value result;

    // TODO constraints
    //   if (  calc->lower(DF, 1.0)  || calc->greater(DF, 1.0E5) ||
    //         calc->greater(p, 1.0) || calc->lower(p,0.0)           )
    //     return Value::errorVALUE();

    bool convergenceError;

    result = InverseIterator(func_legacyfdist, valVector() << f1 << f2, calc).exec(p.asFloat(), f1.asFloat() * 0.5, f1.asFloat(), convergenceError);

    if (convergenceError)
        return Value::errorVALUE();

    return result;
}

//
// function: loginv
//
Value func_loginv(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value p = args[0];

    // defaults
    Value m = Value(0.0);
    Value s = Value(1.0);

    if (args.count() > 1)
        m = args[1];
    if (args.count() > 2)
        s = args[2];

    if (!calc->greater(p, Value(0)) || !calc->lower(p, Value(1))) {
        return Value::errorVALUE();
    }

    if (!calc->greater(s, Value(0)))
        return Value::errorVALUE();

    Value result(0.0);
    if (calc->equal(p, Value(1))) // p==1
        result = Value::errorVALUE();
    else if (calc->greater(p, Value(0))) { // p>0
        Value gaussInv = calc->gaussinv(p);
        // exp (gaussInv * s + m)
        result = calc->exp(calc->add(calc->mul(s, gaussInv), m));
    }

    return result;
}

//
// Function: lognormdist
//
// returns the cumulative lognormal distribution
//
Value func_lognormdist(valVector args, ValueCalc *calc, FuncExtra *)
{
    // defaults
    Value mue = Value(0);
    Value sigma = Value(1);
    bool kum = true;

    Value x = args[0];
    if (args.count() > 1)
        mue = args[1];
    if (args.count() > 2)
        sigma = args[2];
    if (args.count() > 3)
        kum = calc->conv()->asInteger(args[3]).asInteger();

    if (!calc->greater(sigma, 0.0) || calc->lower(x, Value(0.0))) {
        return Value::errorVALUE();
    }
    if (calc->isZero(x)) {
        return kum ? Value(0.0) : Value::errorVALUE();
    }

    // (ln(x) - mue) / sigma
    Value Y = calc->div(calc->sub(calc->ln(x), mue), sigma);
    if (!kum) {
        return calc->div(calc->phi(Y), calc->mul(x, sigma));
    }
    return calc->mul(Value(0.5), calc->erfc(calc->mul(Y, -0.70710678118654752440)));
}

//
// Function: MEDIAN
//
Value func_median(valVector args, ValueCalc *calc, FuncExtra *)
{
    // does NOT support anything other than doubles !!!
    List array;
    int number = 0;

    for (int i = 0; i < args.count(); ++i)
        func_array_helper(args[i], calc, array, number);

    if (number == 0)
        return Value::errorVALUE();

    std::sort(array.begin(), array.end());
    double d;
    if (number % 2) // odd
        d = array.at((number - 1) / 2);
    else // even
        d = 0.5 * (array.at(number / 2 - 1) + array.at(number / 2));
    return Value(d);
}

//
// function: mode
//
Value func_mode(valVector args, ValueCalc *calc, FuncExtra *)
{
    // does NOT support anything other than doubles !!!
    ContentSheet sh;
    for (int i = 0; i < args.count(); ++i)
        func_mode_helper(args[i], calc, sh);

    // retrieve value with max.count
    int maxcount = 0;
    double max = 0.0;

    // check if there is a difference in frequency
    ContentSheet::ConstIterator it = sh.constBegin();
    double last = it.value(); // init last with 1st value
    bool nodiff = true; // reset flag

    for (; it != sh.constEnd(); ++it) {
        if (it.value() > maxcount) {
            max = it.key();
            maxcount = it.value();
        }
        if (last != it.value())
            nodiff = false; // set flag
    }

    // if no diff return error
    if (nodiff)
        return Value::errorNUM();
    else
        return Value(max);
}

//
// function: negbinomdist
//
Value func_negbinomdist(valVector args, ValueCalc *calc, FuncExtra *)
{
    double x = calc->conv()->asFloat(args[0]).asFloat();
    double r = calc->conv()->asFloat(args[1]).asFloat();
    double p = calc->conv()->asFloat(args[2]).asFloat();

    if (r < 0.0 || x < 0.0 || p < 0.0 || p > 1.0)
        return Value::errorVALUE();

    double q = 1.0 - p;
    double res = pow(p, r);

    for (double i = 0.0; i < x; ++i)
        res *= (i + r) / (i + 1.0) * q;

    return Value(res);
    //   int x = calc->conv()->asInteger (args[0]).asInteger();
    //   int r = calc->conv()->asInteger (args[1]).asInteger();
    //   Value p = args[2];
    //
    //   if ((x + r - 1) <= 0)
    //     return Value::errorVALUE();
    //   if (calc->lower (p, Value(0)) || calc->greater (p, Value(1)))
    //     return Value::errorVALUE();
    //
    //   Value d1 = calc->combin (x + r - 1, r - 1);
    //   // d2 = pow (p, r) * pow (1 - p, x)
    //   Value d2 = calc->mul (calc->pow (p, r),
    //       calc->pow (calc->sub (Value(1), p), x));
    //
    //   return calc->mul (d1, d2);
}

//
// Function: normdist
//
// returns the normal cumulative distribution
//
Value func_normdist(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value x = args[0];
    Value mue = args[1];
    Value sigma = args[2];
    Value k = args[3];

    if (!calc->greater(sigma, 0.0))
        return Value::errorVALUE();

    // (x - mue) / sigma
    Value Y = calc->div(calc->sub(x, mue), sigma);
    if (calc->isZero(k)) // density
        return calc->div(calc->phi(Y), sigma);
    else { // distribution
        // Evaluate the CDF through erfc to avoid cancellation in the lower
        // tail and to match the reference implementation's precision.
        return calc->mul(Value(0.5), calc->erfc(calc->mul(Y, -0.70710678118654752440)));
    }
}

//
// Function: norminv
//
// returns the inverse of the normal cumulative distribution
//
Value func_norminv(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value x = args[0];
    Value mue = args[1];
    Value sigma = args[2];

    if (!calc->greater(sigma, 0.0))
        return Value::errorVALUE();
    if (!(calc->greater(x, 0.0) && calc->lower(x, 1.0)))
        return Value::errorVALUE();

    // gaussinv (x)*sigma + mue
    return calc->add(calc->mul(calc->gaussinv(x), sigma), mue);
}

//
// Function: normsinv
//
// returns the inverse of the standard normal cumulative distribution
//
Value func_normsinv(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value x = args[0];
    if (!(calc->greater(x, 0.0) && calc->lower(x, 1.0)))
        return Value::errorVALUE();

    return calc->gaussinv(x);
}

//
// Function: percentile
//
// PERCENTILE( data set; alpha )
//
Value func_percentile(valVector args, ValueCalc *calc, FuncExtra *)
{
    double alpha = numToDouble(calc->conv()->toFloat(args[1]));

    // create array - does NOT support anything other than doubles !!!
    List array;
    int number = 0;

    func_array_helper(args[0], calc, array, number);

    // check constraints - number of values must be > 0 and flag >0 <=4
    if (number == 0)
        return Value::errorNA(); // or VALUE?
    if (alpha < -1e-9 || alpha > 1 + 1e-9)
        return Value::errorVALUE();

    // sort values
    std::sort(array.begin(), array.end());

    if (number == 1)
        return Value(array[0]); // only one value
    else {
        double r = alpha * (number - 1);
        int index = ::floor(r);
        double d = r - index;
        return Value(array[index] + d * (array[index + 1] - array[index]));
    }
}

//
// Function: percentile_exc
//
// PERCENTILE.EXC( data set; alpha )
//
Value func_percentile_exc(valVector args, ValueCalc *calc, FuncExtra *)
{
    const double alpha = numToDouble(calc->conv()->toFloat(args[1]));

    List array;
    int number = 0;
    func_array_helper(args[0], calc, array, number);

    if (number == 0)
        return Value::errorNA();
    if (!(alpha > 0.0 && alpha < 1.0))
        return Value::errorNUM();

    std::sort(array.begin(), array.end());
    if (number == 1)
        return Value::errorNUM();

    const double r = alpha * (number + 1);
    if (r < 1.0 || r > number)
        return Value::errorNUM();

    const double idx = ::floor(r);
    const double diff = r - idx;
    if (diff == 0.0)
        return Value(array[static_cast<int>(idx) - 1]);
    return Value(array[static_cast<int>(idx) - 1] + diff * (array[static_cast<int>(idx)] - array[static_cast<int>(idx) - 1]));
}

//
// Function: percentrank
//
// the rank of a value in a dataset, as a fraction of the dataset (the inverse of PERCENTILE)
//
Value func_percentrank(valVector args, ValueCalc *calc, FuncExtra *)
{
    const double x = args[1].asFloat();
    const int significance = args.count() > 2 ? calc->conv()->asInteger(args[2]).asInteger() : 3;
    if (significance < 1)
        return Value::errorVALUE();

    List array;
    int number = 0;
    func_array_helper(args[0], calc, array, number);
    if (number < 1)
        return Value::errorNA();

    std::sort(array.begin(), array.end());

    if (x < array.first() || x > array.last())
        return Value::errorNA();

    double rank;
    if (number == 1) {
        rank = 0.0;
    } else {
        // find the largest index i with array[i] <= x
        int i = 0;
        while (i < number - 1 && array[i + 1] <= x)
            ++i;
        if (i == number - 1 || array[i] == x)
            rank = double(i) / (number - 1);
        else
            rank = (i + (x - array[i]) / (array[i + 1] - array[i])) / (number - 1);
    }

    const double factor = ::pow(10.0, significance);
    return Value(::floor(rank * factor) / factor);
}

//
// Function: percentrank_exc
//
// PERCENTRANK.EXC( data set; x; significance )
//
Value func_percentrank_exc(valVector args, ValueCalc *calc, FuncExtra *)
{
    const double x = args[1].asFloat();
    const int significance = args.count() > 2 ? calc->conv()->asInteger(args[2]).asInteger() : 3;
    if (significance < 1)
        return Value::errorVALUE();

    List array;
    int number = 0;
    func_array_helper(args[0], calc, array, number);
    if (number < 1)
        return Value::errorNA();

    std::sort(array.begin(), array.end());
    if (x < array.first() || x > array.last())
        return Value::errorNA();

    if (number == 1)
        return Value::errorNUM();

    double rank;
    if (x == array.first()) {
        rank = 1.0 / (number + 1.0);
    } else if (x == array.last()) {
        rank = number / (number + 1.0);
    } else {
        // find the largest index i with array[i] <= x
        int i = 0;
        while (i < number - 1 && array[i + 1] <= x)
            ++i;
        if (i == number - 1 || array[i] == x)
            rank = double(i + 1) / (number + 1.0);
        else
            rank = (i + 1.0 + (x - array[i]) / (array[i + 1] - array[i])) / (number + 1.0);
    }

    const double factor = ::pow(10.0, significance);
    return Value(::floor(rank * factor) / factor);
}

//
// Function: permutationa
//
// returns the number of ordered permutations (with repetition)
Value func_permutationa(valVector args, ValueCalc *calc, FuncExtra *)
{
    int n = calc->conv()->toInteger(args[0]);
    int k = calc->conv()->toInteger(args[1]);
    if (n < 0 || k < 0)
        return Value::errorVALUE();
    return calc->pow(Value(n), k);
}

//
// Function: phi
//
// distribution function for a standard normal distribution
//
Value func_phi(valVector args, ValueCalc *calc, FuncExtra *)
{
    return calc->phi(args[0]);
}

static Number poissonMass(Number events, Number mean)
{
    return std::exp(events * std::log(mean) - mean - std::lgamma(events + 1));
}

static Number poissonCumulative(Number events, Number mean)
{
    if (mean >= 1e8L) {
        // Apply continuity and skewness corrections to the normal approximation.
        const Number z = (events + 0.5L - mean) / std::sqrt(mean);
        const Number normal = std::erfc(-z / std::sqrt(2.0L)) / 2;
        if (std::abs(z) >= 10)
            return normal;
        const Number correction = (1 - z * z) * std::exp(-z * z / 2) / (6 * std::sqrt(2 * M_PI * mean));
        return std::clamp(normal + correction, Number(0), Number(1));
    }

    // Sum the tail that starts at the requested count and moves away from the mode.
    const Number epsilon = std::numeric_limits<Number>::epsilon();
    if (events < mean) {
        Number term = poissonMass(events, mean);
        Number sum = term;
        for (Number k = events; k > 0 && term > epsilon * sum; --k) {
            term *= k / mean;
            sum += term;
        }
        return sum;
    }

    Number term = poissonMass(events + 1, mean);
    Number sum = term;
    for (Number k = events + 2; term > epsilon * sum; ++k) {
        term *= mean / k;
        sum += term;
    }
    return 1 - sum;
}

Value func_poisson(valVector args, ValueCalc *calc, FuncExtra *)
{
    for (const Value &arg : args) {
        if (arg.isError())
            return arg;
    }

    bool validEvents;
    bool validMean;
    const Number events = std::floor(calc->conv()->asFloat(args[0], &validEvents).asFloat());
    const Number mean = calc->conv()->asFloat(args[1], &validMean).asFloat();
    if (!validEvents || !validMean || !std::isfinite(events) || !std::isfinite(mean) || events < 0 || mean <= 0)
        return Value::errorVALUE();

    const bool cumulative = args.size() == 2 || !calc->isZero(args[2]);
    const Number result = cumulative ? poissonCumulative(events, mean) : poissonMass(events, mean);
    return std::isfinite(result) ? Value(result) : Value::errorNUM();
}

//
// Function: prob
//
// probability that values in a range fall within given limits, weighted by a range of
// probabilities that must sum to 1
//
Value func_prob(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value xRange = args[0];
    Value probRange = args[1];
    Value lower = args[2];
    Value upper = args.count() > 3 ? args[3] : lower;

    const int n = calc->count(xRange);
    if (n < 1 || n != calc->count(probRange))
        return Value::errorNA();
    if (calc->greater(lower, upper))
        return Value::errorVALUE();

    double sum = 0.0;
    double probSum = 0.0;
    for (int i = 0; i < n; ++i) {
        const Value p = probRange.element(i);
        if (calc->lower(p, Value(0.0)) || calc->greater(p, Value(1.0)))
            return Value::errorNUM();
        probSum += p.asFloat();

        const Value x = xRange.element(i);
        if (!calc->lower(x, lower) && !calc->greater(x, upper))
            sum += p.asFloat();
    }

    // OpenFormula requires the probabilities to sum to 1; be lenient about rounding
    if (::fabs(probSum - 1.0) > 1.0E-7)
        return Value::errorNUM();

    return Value(sum);
}

//
// Function: rank
//
// rank(rank; ref.;sort order)
static Value rankValue(const valVector &args, ValueCalc *calc, const FuncExtra *extra, bool averageTies)
{
    if (args[0].isError())
        return args[0];
    if (!args[0].isNumber())
        return Value::errorVALUE();

    QList<Number> numbers;
    const Value error = collectOrderValues(args, 1, extra, numbers);
    if (error.isError())
        return error;

    const Number value = args[0].asFloat();
    const bool ascending = args.size() > 2 && !calc->isZero(args[2]);
    qsizetype before = 0;
    qsizetype equal = 0;
    for (const Number number : numbers) {
        if (number == value)
            ++equal;
        else if (ascending ? number < value : number > value)
            ++before;
    }

    if (equal == 0)
        return Value::errorNA();
    return Value(Number(before) + 1 + (averageTies ? Number(equal - 1) / 2 : 0));
}

Value func_rank(valVector args, ValueCalc *calc, FuncExtra *extra)
{
    return rankValue(args, calc, extra, false);
}

Value func_rankavg(valVector args, ValueCalc *calc, FuncExtra *extra)
{
    return rankValue(args, calc, extra, true);
}

//
// Function: rsq
//
Value func_rsq(valVector args, ValueCalc *calc, FuncExtra *extra)
{
    const Value correlation = func_correl_pop(args, calc, extra);
    if (correlation.isError())
        return correlation;
    return calc->sqr(correlation);
}

//
// Function: quartile
//
// QUARTILE( data set; flag )
//
// flag:
//  0 equals MIN()
//  1 25th percentile
//  2 50th percentile equals MEDIAN()
//  3 75th percentile
//  4 equals MAX()
//
Value func_quartile(valVector args, ValueCalc *calc, FuncExtra *)
{
    int flag = calc->conv()->asInteger(args[1]).asInteger();

    // create array - does NOT support anything other than doubles !!!
    List array;
    int number = 0;

    func_array_helper(args[0], calc, array, number);

    // check constraints - number of values must be > 0 and flag >0 <=4
    if (number == 0)
        return Value::errorNA(); // or VALUE?
    if (flag < 0 || flag > 4)
        return Value::errorVALUE();

    // sort values
    std::sort(array.begin(), array.end());

    if (number == 1)
        return Value(array[0]); // only one value
    else {
        //
        // flag 0 -> MIN()
        //
        if (flag == 0)
            return Value(array[0]);

        //
        // flag 1 -> 25th percentile
        //
        else if (flag == 1) {
            int nIndex = ::floor(0.25 * (number - 1));
            double diff = 0.25 * (number - 1) - ::floor(0.25 * (number - 1));

            if (diff == 0.0)
                return Value(array[nIndex]);
            else
                return Value(array[nIndex] + diff * (array[nIndex + 1] - array[nIndex]));
        }

        //
        // flag 2 -> 50th percentile equals MEDIAN()
        //
        else if (flag == 2) {
            if (number % 2 == 0)
                return Value((array[number / 2 - 1] + array[number / 2]) / 2.0);
            else
                return Value(array[(number - 1) / 2]);
        }

        //
        // flag 3 -> 75th percentile
        //
        else if (flag == 3) {
            int nIndex = ::floor(0.75 * (number - 1));
            double diff = 0.75 * (number - 1) - ::floor(0.75 * (number - 1));

            if (diff == 0.0)
                return Value(array[nIndex]);
            else
                return Value(array[nIndex] + diff * (array[nIndex + 1] - array[nIndex]));
        }

        //
        // flag 4 -> MAX()
        //
        else if (flag == 4)
            return Value(array[number - 1]);
    }
    return Value::errorVALUE();
}

//
// Function: quartile_exc
//
// QUARTILE.EXC( data set; flag )
//
Value func_quartile_exc(valVector args, ValueCalc *calc, FuncExtra *)
{
    const double flag = calc->conv()->toFloat(args[1]);
    if (!(flag > 0.0 && flag < 4.0))
        return Value::errorNUM();
    return func_percentile_exc(valVector() << args[0] << Value(flag / 4.0), calc, nullptr);
}

//
// function: skew_est
//
Value func_skew_est(valVector args, ValueCalc *calc, FuncExtra *)
{
    int number = calc->count(args);
    Value avg = calc->avg(args);
    if (number < 3)
        return Value::errorVALUE();

    Value res = calc->stddev(args, avg);
    if (res.isZero())
        return Value::errorVALUE();

    Value params(Value::Array);
    params.setElement(0, 0, avg);
    params.setElement(1, 0, res);
    Value tskew;
    calc->arrayWalk(args, tskew, awSkew, params);

    // ((tskew * number) / (number-1)) / (number-2)
    return calc->div(calc->div(calc->mul(tskew, number), number - 1), number - 2);
}

//
// function: skew_pop
//
Value func_skew_pop(valVector args, ValueCalc *calc, FuncExtra *)
{
    int number = calc->count(args);
    Value avg = calc->avg(args);
    if (number < 1)
        return Value::errorVALUE();

    Value res = calc->stddevP(args, avg);
    if (res.isZero())
        return Value::errorVALUE();

    Value params(Value::Array);
    params.setElement(0, 0, avg);
    params.setElement(1, 0, res);
    Value tskew;
    calc->arrayWalk(args, tskew, awSkew, params);

    // tskew / number
    return calc->div(tskew, (double)number);
}

//
// Function: SLOPE
//
Value func_slope(valVector args, ValueCalc *calc, FuncExtra *)
{
    int numberY = calc->count(args[0]);
    int numberX = calc->count(args[1]);

    if (numberY < 1 || numberX < 1 || numberY != numberX)
        return Value::errorVALUE();

    Value denominator;
    Value avgY = calc->avg(args[0]);
    Value avgX = calc->avg(args[1]);
    Value nominator = func_covar_helper(args[0], args[1], calc, avgY, avgX);
    calc->arrayWalk(args[1], denominator, calc->awFunc("devsq"), avgX);
    return calc->div(nominator, denominator);
}

//
// function: small
//
Value func_small(valVector args, ValueCalc *calc, FuncExtra *extra)
{
    return orderStatistic(args, calc, extra, false);
}

//
// function: standardize
//
Value func_standardize(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value x = args[0];
    Value m = args[1];
    Value s = args[2];

    if (!calc->greater(s, Value(0))) // s must be >0
        return Value::errorVALUE();

    // (x - m) / s
    return calc->div(calc->sub(x, m), s);
}

//
// Function: stddev
//
Value func_stddev(valVector args, ValueCalc *calc, FuncExtra *)
{
    return calc->stddev(args, false);
}

//
// Function: stddeva
//
Value func_stddeva(valVector args, ValueCalc *calc, FuncExtra *)
{
    return calc->stddev(args);
}

//
// Function: stddevp
//
Value func_stddevp(valVector args, ValueCalc *calc, FuncExtra *)
{
    return calc->stddevP(args, false);
}

//
// Function: stddevpa
//
Value func_stddevpa(valVector args, ValueCalc *calc, FuncExtra *)
{
    return calc->stddevP(args);
}

//
// Function: normsdist
//
Value func_stdnormdist(valVector args, ValueCalc *calc, FuncExtra *)
{
    // NORM.S.DIST accepts an optional cumulative flag.  The legacy
    // NORMSDIST entry point only supplies the first argument and therefore
    // retains the cumulative behavior.
    if (args.size() > 1 && calc->isZero(args[1])) {
        return calc->phi(args[0]);
    }

    // returns the cumulative normal distribution, mue=0, sigma=1
    return calc->mul(Value(0.5), calc->erfc(calc->mul(args[0], -0.70710678118654752440)));
}

//
// Function: STEYX
//
Value func_steyx(valVector args, ValueCalc *, FuncExtra *)
{
    PairedStatistics stats;
    const Value error = pairedStatistics(args[1], args[0], stats);
    if (error.isError())
        return error;
    if (stats.values.size() < 3 || stats.sumXX < std::numeric_limits<double>::min())
        return Value::errorDIV0();

    const Number slope = stats.sumXY / stats.sumXX;
    Number squaredResiduals = 0;
    for (const auto &[x, y] : stats.values) {
        const Number residual = (y - stats.meanY) - slope * (x - stats.meanX);
        squaredResiduals += residual * residual;
    }
    return Value(std::sqrt(squaredResiduals / (stats.values.size() - 2)));
}

//
// Function: sumproduct
//
Value func_sumproduct(valVector args, ValueCalc *calc, FuncExtra *)
{
    if (args.count() == 2) {
        Value result;
        calc->twoArrayWalk(args[0], args[1], result, tawSumproduct);
        return result;
    }
    Value result(0.0);
    unsigned rows = 1, cols = 1;
    for (const Value &arg : args) {
        if (arg.isArray()) {
            if ((rows != 1 && rows != arg.rows()) || (cols != 1 && cols != arg.columns()))
                return Value::errorVALUE();
            rows = arg.rows();
            cols = arg.columns();
        }
    }
    for (unsigned row = 0; row < rows; ++row) {
        for (unsigned col = 0; col < cols; ++col) {
            Value product(1.0);
            for (const Value &arg : args) {
                const Value value = arg.isArray() ? arg.element(col, row) : arg;
                product = calc->mul(product, value);
            }
            result = calc->add(result, product);
        }
    }
    return result;
}

//
// Function: sumx2py2
//
Value func_sumx2py2(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value result;
    calc->twoArrayWalk(args[0], args[1], result, tawSumx2py2);
    return result;
}

//
// Function: sumx2my2
//
Value func_sumx2my2(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value result;
    calc->twoArrayWalk(args[0], args[1], result, tawSumx2my2);
    return result;
}

//
// Function: SUMXMY2
//
Value func_sumxmy2(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value result;
    calc->twoArrayWalk(args[0], args[1], result, tawSumxmy2);
    return result;
}

//
// Function: tdist
//
// returns the t-distribution
//
Value func_tdist(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value T = args[0];
    Value fDF = args[1];
    int flag = calc->conv()->asInteger(args[2]).asInteger();

    if (calc->lower(fDF, Value(1)) || (flag != 1 && flag != 2))
        return Value::errorVALUE();

    // arg = fDF / (fDF + T * T)
    Value arg = calc->div(fDF, calc->add(fDF, calc->sqr(T)));

    Value R;
    R = calc->mul(calc->GetBeta(arg, calc->div(fDF, 2.0), Value(0.5)), 0.5);

    if (flag == 1)
        return R;
    return calc->mul(R, 2); // flag is 2 here
}

//
// Function: tinv
//
// returns the inverse t-distribution
//
Value func_tinv(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value p = args[0];
    Value DF = args[1];

    Value result;

    // constraints
    if (calc->lower(DF, 1.0) || calc->greater(DF, 1.0E5) || calc->greater(p, 1.0) || calc->lower(p, 0.0))
        return Value::errorVALUE();

    bool convergenceError;

    result = InverseIterator(func_tdist, valVector() << DF << Value(2), calc).exec(p.asFloat(), DF.asFloat() * 0.5, DF.asFloat(), convergenceError);

    if (convergenceError)
        return Value::errorVALUE();

    return result;
}

//
// Function: trend
//
// TREND ( knownY [; [knownX] [; [newX] [; allowOsset = TRUE() ] ] ] )
//
// TODO - check do we need 2d arrays?
//
Value func_trend(valVector args, ValueCalc *calc, FuncExtra *)
{
    // default
    bool withOffset = true;

    if (args.count() > 3)
        withOffset = calc->conv()->asInteger(args[3]).asInteger();

    List knownX, newX;
    int knownXcount = 0, newXcount = 0;
    unsigned resultColumns = args[0].columns();

    //
    // knownX
    //
    if (args.count() < 2 || args[1].isEmpty()) {
        // if knownX is empty it has to be set to the sequence 1,2,3... n (n number of counts knownY)
        for (uint i = 1; i < args[0].count() + 1; ++i)
            knownX.append(i);
    } else {
        // check constraints / TODO if 2d array, then we must check dimension row&col?
        if (args[0].count() != args[1].count())
            return Value::errorNUM();

        // copy array to list
        func_array_helper(args[1], calc, knownX, knownXcount);
    }

    //
    // newX
    //
    if (args.count() < 3 || args[2].isEmpty()) {
        for (uint i = 1; i < args[0].count() + 1; ++i)
            newX.append(i);
    } else {
        // copy array to list
        func_array_helper(args[2], calc, newX, newXcount);
        resultColumns = args[2].columns();
    }

    // create the resulting matrix
    Value res(Value::Array);

    // arrays for slope und intercept
    Value Y(Value::Array);
    Value X(Value::Array);

    Value sumXX(0.0); // stores sum of xi*xi
    Value sumYX(0.0); // stores sum of yi*xi

    // copy data in arrays
    for (uint i = 0; i < args[0].count(); ++i) {
        X.setElement(i, 0, Value((double)knownX[i]));
        sumXX = calc->add(sumXX, calc->mul(Value((double)knownX[i]), Value((double)knownX[i])));
    }

    for (uint i = 0; i < args[0].count(); ++i) {
        Y.setElement(i, 0, Value(args[0].element(i)));
        // sum yi*xi
        sumYX = calc->add(sumYX, calc->mul(Value(args[0].element(i)), Value((double)knownX[i])));
    }

    // create parameter for func_slope and func_intercept calls
    valVector param;

    param.append(Y);
    param.append(X);

    // a1 = [xy]/[x*x]
    Value a1 = calc->div(sumYX, sumXX);

    // v2 = INTERCEPT = b
    Value v2 = func_intercept(param, calc, nullptr); // v2 is const, we only need to calc it once

    // fill array up with values
    for (qsizetype i = 0; i < newX.size(); ++i) {
        Value trend;
        Value v1;

        if (withOffset) {
            v1 = calc->mul(func_slope(param, calc, nullptr), Value(newX[i]));
            trend = Value(calc->add(v1, v2));
        } else {
            // b=0
            // x*a1
            trend = calc->mul(a1, Value(newX[i]));
        }

        // set value in res array
        res.setElement(i % resultColumns, i / resultColumns, trend);
    }

    return (res); // return array
}

//
// Function: trimmean
//
Value func_trimmean(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value dataSet = args[0];
    Value cutOffFrac = args[1];

    // constrains 0 <= cutOffFrac < 1
    if (calc->lower(cutOffFrac, Value(0)) || !calc->lower(cutOffFrac, Value(1)))
        return Value::errorVALUE();

    // cutOff = floor( n*cutOffFrac/2)
    int cutOff = floor(calc->div(calc->mul(cutOffFrac, Value((int)dataSet.count())), 2).asFloat());

    double res = 0.0;

    // sort parameter into QList array
    List array;
    int valCount = 0; // stores the number of values in array

    func_array_helper(args[0], calc, array, valCount);

    if (valCount == 0)
        return Value::errorVALUE();

    std::sort(array.begin(), array.end());

    for (int i = cutOff; i < valCount - cutOff; ++i)
        res += array[i];

    res /= (valCount - 2 * cutOff);

    return Value(res);
}

//
// Function TTEST
//
Value func_ttest(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value x = args[0];
    Value y = args[1];
    int mode = calc->conv()->asInteger(args[2]).asInteger();
    int type = calc->conv()->asInteger(args[3]).asInteger();

    int numX = calc->count(x);
    int numY = calc->count(y);

    // check mode parameter
    if (mode < 1 || mode > 2)
        return Value::errorVALUE();
    // check type parameter
    if (type < 1 || type > 3)
        return Value::errorVALUE();
    // check amount of numbers in sequences
    if (numX < 2 || numY < 2 || (type == 1 && numX != numY))
        return Value::errorVALUE();

    Value t;
    Value dof;
    if (type == 1) {
        // paired
        dof = calc->sub(Value(numX), 1);

        Value mean;
        calc->twoArrayWalk(x, y, mean, tawSumxmy);
        mean = calc->div(mean, numX);

        Value sigma;
        calc->twoArrayWalk(x, y, sigma, tawSumxmy2);
        sigma = calc->sqrt(calc->sub(calc->div(sigma, numX), calc->sqr(mean)));

        t = calc->div(calc->mul(mean, calc->sqrt(dof)), sigma);
    } else if (type == 2) {
        // independent, equal variances (revised by Jon Cooper)
        dof = calc->sub(calc->add(Value(numX), Value(numY)), 2);

        Value avgX = calc->avg(x);
        Value avgY = calc->avg(y);
        Value varX, varY; // summed dev-squares
        calc->arrayWalk(x, varX, calc->awFunc("devsq"), avgX);
        calc->arrayWalk(y, varY, calc->awFunc("devsq"), avgY);

        Value numerator = calc->sub(avgX, avgY);

        Value pooled_variance = calc->add(varX, varY);
        pooled_variance = calc->div(pooled_variance, dof);

        Value denominator = calc->add(calc->div(pooled_variance, Value(numX)), calc->div(pooled_variance, Value(numY)));
        denominator = calc->sqrt(denominator);

        t = calc->div(numerator, denominator);
    } else {
        // independent, unequal variances (revised by Jon Cooper)

        Value avgX = calc->avg(x);
        Value avgY = calc->avg(y);
        Value varX, varY;
        calc->arrayWalk(x, varX, calc->awFunc("devsq"), avgX);
        calc->arrayWalk(y, varY, calc->awFunc("devsq"), avgY);

        varX = calc->div(varX, calc->sub(Value(numX), 1));
        varY = calc->div(varY, calc->sub(Value(numY), 1));

        Value numerator = calc->sub(avgX, avgY);
        Value denominator = calc->add(calc->div(varX, Value(numX)), calc->div(varY, Value(numY)));
        denominator = calc->sqrt(denominator);
        t = calc->div(numerator, denominator);

        numerator = calc->add(calc->div(varX, Value(numX)), calc->div(varY, Value(numY)));
        numerator = calc->pow(numerator, 2);

        Value denominator1 = calc->div(calc->pow(calc->div(varX, Value(numX)), 2), calc->sub(Value(numX), 1));
        Value denominator2 = calc->div(calc->pow(calc->div(varY, Value(numY)), 2), calc->sub(Value(numY), 1));
        denominator = calc->add(denominator1, denominator2);
        dof = calc->div(numerator, denominator);
    }

    valVector tmp(3);
    tmp.insert(0, t);
    tmp.insert(1, dof);
    tmp.insert(2, Value(mode));
    return func_tdist(tmp, calc, nullptr);
}

//
// Function: variance
//
Value func_variance(valVector args, ValueCalc *calc, FuncExtra *)
{
    int count = calc->count(args, false);
    if (count < 2)
        return Value::errorVALUE();

    Value result = func_devsq(args, calc, nullptr);
    return calc->div(result, count - 1);
}

//
// Function: vara
//
Value func_variancea(valVector args, ValueCalc *calc, FuncExtra *)
{
    int count = calc->count(args);
    if (count < 2)
        return Value::errorVALUE();

    Value result = func_devsqa(args, calc, nullptr);
    return calc->div(result, count - 1);
}

//
// Function: varp
//
Value func_variancep(valVector args, ValueCalc *calc, FuncExtra *)
{
    int count = calc->count(args, false);
    if (count == 0)
        return Value::errorVALUE();

    Value result = func_devsq(args, calc, nullptr);
    return calc->div(result, count);
}

//
// Function: varpa
//
Value func_variancepa(valVector args, ValueCalc *calc, FuncExtra *)
{
    int count = calc->count(args);
    if (count == 0)
        return Value::errorVALUE();

    Value result = func_devsqa(args, calc, nullptr);
    return calc->div(result, count);
}

//
// Function: weibull
//
// returns the Weibull distribution
//
Value func_weibull(valVector args, ValueCalc *calc, FuncExtra *)
{
    Value x = args[0];
    Value alpha = args[1];
    Value beta = args[2];
    Value kum = args[3];

    Value result;

    if ((!calc->greater(alpha, 0.0)) || (!calc->greater(beta, 0.0)) || calc->lower(x, 0.0))
        return Value::errorVALUE();

    // ex = exp (-pow (x / beta, alpha))
    Value ex;
    ex = calc->exp(calc->mul(calc->pow(calc->div(x, beta), alpha), -1));
    if (calc->isZero(kum)) { // density
        // result = alpha / pow(beta,alpha) * pow(x,alpha-1.0) * ex
        result = calc->div(alpha, calc->pow(beta, alpha));
        result = calc->mul(result, calc->mul(calc->pow(x, calc->sub(alpha, 1)), ex));
    } else // distribution
        result = calc->sub(1.0, ex);

    return result;
}

//
// Function ZTEST
//
Value func_ztest(valVector args, ValueCalc *calc, FuncExtra *)
{
    int number = calc->count(args[0]);

    if (number < 2)
        return Value::errorVALUE();

    // standard deviation is optional
    Value sigma = (args.count() > 2) ? args[2] : calc->stddev(args[0], false);
    // z = Ex - mu / sigma * sqrt(N)
    Value z = calc->div(calc->mul(calc->sub(calc->avg(args[0]), args[1]), calc->sqrt(Value(number))), sigma);
    // result = 1 - ( NORMDIST(-abs(z),0,1,1) + ( 1 - NORMDIST(abs(z),0,1,1) ) )
    return calc->mul(Value(2.0), calc->gauss(calc->abs(z)));
}

#include "statistical.moc"
