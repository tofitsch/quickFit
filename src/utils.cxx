#include "utils.h"

ClassImp(utils)

void utils::collectEverything( ModelConfig *mc, RooArgSet *set ) {
  set->add(*mc->GetNuisanceParameters());
  set->add(*mc->GetGlobalObservables());
  set->add(*mc->GetParametersOfInterest());
}

void utils::fixRooStarCache( RooWorkspace *ws ) {
  RooFIter iter = ws->components().fwdIterator();  
  RooAbsArg* arg;
  while ((arg = iter.next())) {
    if (arg->IsA() == RooStarMomentMorph::Class()) {
      ((RooStarMomentMorph*)arg)->fixCache();
    }
  }
}

void utils::Reset(RooArgSet* original, RooArgSet* snapshot){
  *original=*snapshot;
  // Still need to recover the ranges for variables
  unique_ptr<TIterator> iter(original->createIterator());
  RooRealVar* parg = NULL;  
  while((parg=dynamic_cast<RooRealVar*>(iter->Next()))){
    RooRealVar *snapVar=dynamic_cast<RooRealVar*>(snapshot->find(parg->GetName()));
    parg->setRange(snapVar->getMin(), snapVar->getMax());
  }
}

void utils::setValAndFix(RooRealVar *var, double value){
  if ( var->getMax() < value ) {
    var->setMax(value + 1);
  } else if ( var->getMin() > value ) {
    var->setMin(value - 1);
  }
  var->setVal(value);
  var->setConstant(true);
}

void utils::randomizeSet(RooAbsPdf* pdf, RooArgSet* globs, int seed){
  if(seed>=0) RooRandom::randomGenerator() -> SetSeed(seed) ; // This step is necessary
  unique_ptr<RooDataSet> pseudoGlobals(pdf->generateSimGlobal(*globs, 1));
  unique_ptr<RooArgSet> allVars(pdf->getVariables());
  allVars->assignValueOnly(*pseudoGlobals->get(0));
}
