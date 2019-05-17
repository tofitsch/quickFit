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
    if(mc->GetNuisanceParameters()) set->add(*mc->GetNuisanceParameters());
    else{
      cout<<"\t WARNING: No nuisance parameter set defined in ModelConfig. Inject an empty set"<<endl;
      mc->SetNuisanceParameters(RooArgSet());
    }
    if(mc->GetGlobalObservables()) set->add(*mc->GetGlobalObservables());
    else{
      cout<<"\t WARNING: No global observable set defined in ModelConfig. Inject an empty set"<<endl;
      mc->SetGlobalObservables(RooArgSet());
    }
    if(mc->GetParametersOfInterest()) set->add(*mc->GetParametersOfInterest());
    else{
      cout<<"\t WARNING: No parameter of interest set defined in ModelConfig. Aborting..."<<endl;
      abort();
    }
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

}

#endif
