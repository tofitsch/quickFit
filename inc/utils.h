#ifndef UTILS_HEADER
#define UTILS_HEADER

#include "inc/RooStatsHead.h"
#include "inc/RooFitHead.h"
#include "inc/CommonHead.h"

using namespace std;
using namespace RooFit;
using namespace RooStats;

namespace utils {

  static void collectEverything( ModelConfig *mc, RooArgSet *set ) {
    set->add(*mc->GetNuisanceParameters());
    set->add(*mc->GetGlobalObservables());
    set->add(*mc->GetParametersOfInterest());
  }

  static void setAllConstant( RooArgSet *set, bool flag ) {
    TIterator *iter = set->createIterator();
    RooRealVar *parg = NULL;
    while ( (parg=(RooRealVar*)iter->Next()) ) parg->setConstant(flag);
    SafeDelete(iter);
  }
  
  static void setAllConstant( const RooArgSet *set, bool flag ){
    TIterator *iter = set->createIterator();
    RooRealVar *parg = NULL;
    while ( (parg=(RooRealVar*)iter->Next()) ) parg->setConstant(flag);
    SafeDelete(iter);
  }

  static void fixRooStarCache( RooWorkspace *ws ) {
    RooFIter iter = ws->components().fwdIterator();  
    RooAbsArg* arg;
    while ((arg = iter.next())) {
      if (arg->IsA() == RooStarMomentMorph::Class()) {
        ((RooStarMomentMorph*)arg)->fixCache();
      }
    }
    SafeDelete(arg);
  }

  static void Reset(RooArgSet* original, RooArgSet* snapshot){
    *original=*snapshot;
    // Still need to recover the ranges for variables
    unique_ptr<TIterator> iter(original->createIterator());
    RooRealVar* parg = NULL;  
    while((parg=dynamic_cast<RooRealVar*>(iter->Next()))){
      RooRealVar *snapVar=dynamic_cast<RooRealVar*>(snapshot->find(parg->GetName()));
      parg->setRange(snapVar->getMin(), snapVar->getMax());
    }
  }

  static void setValAndFix(RooRealVar *var, double value){
    if ( var->getMax() < value ) {
      var->setMax(value + 1);
    } else if ( var->getMin() > value ) {
      var->setMin(value - 1);
    }
    var->setVal(value);
    var->setConstant(true);
  }

}

#endif
