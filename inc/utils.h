#ifndef UTILS_HEADER
#define UTILS_HEADER

#include "RooStatsHead.h"
#include "RooFitHead.h"
#include "CommonHead.h"
#include "auxUtils.h"

using namespace RooFit;
using namespace RooStats;

class utils {
public:
  static void collectEverything( ModelConfig *mc, RooArgSet *set );
  static void fixRooStarCache( RooWorkspace *ws );
  static void Reset(RooArgSet* original, RooArgSet* snapshot);
  static void setValAndFix(RooRealVar *var, double value);
  static void randomizeSet(RooAbsPdf* pdf, RooArgSet* globs);
  static RooRealVar* setupPOI(ModelConfig *mc, const std::string _poiStr, RooArgSet* fitPOIs, bool mustFloat=false);
  static void setupMINOSparams(ModelConfig *mc, const std::string _minosParsStr, RooArgSet* minosParams);
  static void fixNP(ModelConfig *mc, const std::string _fixNPStr);
  static void fixAtt(ModelConfig *mc, const std::string _fixAttStr);
  static void setExtConstr(RooWorkspace *ws, const std::string _externalConstraint, RooArgSet* externalConstrSet);
  static void loadSnapshot(RooWorkspace *ws, const std::string _snapshot);
  static void prepareModel(ModelConfig *mc);
  static void FindUniqueProdComponents( RooProdPdf* Pdf, RooArgSet& Components );
};

#endif
