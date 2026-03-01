#include "fitTool.h"

#include "RooConstraintSum.h"
// #include "RooFitExtensions/IteratorCompat.h"

#include "spdlog/spdlog.h"
#include <RooNLLVar.h>

fitTool::fitTool()
{
  // Default values for the minimizer
  _minAlgo = "Minuit2";
  _outputFile = "";
  _ssName = "ucmles";
  _rangeName = "";
  _minTolerance = 1E-03;
  _minStrat = 1;
  _nllOffset = true;
  _nCPU = 1;
  _optConst = 2;
  _printLevel = 2;
  _useHESSE = false;
  _useMINOS = 0;
  _minosPars = NULL;
  _useSIMPLEX = false;
  _fixStarCache = false;
  _saveWS = false;
  _externalConstraint = NULL;
  _paramList = NULL;
  _saveErrors = false;
  _saveFitResult = false;
  _status = -1;
  _GKIntegrator = false;
  _saveNP = false;
  _errorLevel = -1;
  _doSumW2 = false;
  _samplingRelTol = -1.;
  _chi2fit = false;
  _chi2constraints = true;
  _poissonerror = true;

  _saveHesse = false;
  _fitHesse = false;
#if ROOT_VERSION_CODE >= ROOT_VERSION(6, 32, 0)
  _EvalBackend = "cpu";
#elif ROOT_VERSION_CODE >= ROOT_VERSION(6, 30, 0)
  _EvalBackend = "legacy";
#else
  _EvalBackend = ""; 
#endif
}

bool fitTool::checkModel(const RooStats::ModelConfig &model, bool throwOnFail)
{
  // -----------------------------------------------------------------------------------------------------
  bool ok = true;
  std::ostringstream errors;

  RooAbsPdf *pdf = model.GetPdf();
  if (pdf == 0)
    throw std::invalid_argument("Model without Pdf");

  RooArgSet allowedToFloat;

  // Check model observables
  if (model.GetObservables() == 0)
  {
    ok = false;
    errors << "ERROR: model does not define observables.\n";
    spdlog::error(errors.str());
    if (throwOnFail)
      throw std::invalid_argument(errors.str());
    else
      return false;
  }
  else
  {
    allowedToFloat.add(*model.GetObservables());
  }

  // Check model parameters of interset
  if (model.GetParametersOfInterest() == 0)
  {
    ok = false;
    errors << "ERROR: model does not define parameters of interest.\n";
  }
  else
  {
    for (auto it : *model.GetParametersOfInterest())
    {
      RooRealVar *v = dynamic_cast<RooRealVar *>(it);
      if (!v)
      {
        errors << "ERROR: parameter of interest " << it->GetName() << " is a " << it->ClassName() << " and not a RooRealVar\n";
        ok = false;
        continue;
      }
      if (!pdf->dependsOn(*v))
      {
        errors << "ERROR: pdf does not depend on parameter of interest " << it->GetName() << "\n";
        ok = false;
        continue;
      }
      allowedToFloat.add(*v);
    }
  }

  // Check model nuisance parameters
  if (model.GetNuisanceParameters() != 0)
  {
    for (auto it : *model.GetNuisanceParameters())
    {
      RooRealVar *v = dynamic_cast<RooRealVar *>(it);
      if (!v)
      {
        errors << "ERROR: nuisance parameter " << it->GetName() << " is a " << it->ClassName() << " and not a RooRealVar\n";
        ok = false;
        continue;
      }
      if (v->isConstant())
      {
        errors << "ERROR: nuisance parameter " << it->GetName() << " is constant\n";
        ok = false;
        continue;
      }
      if (!pdf->dependsOn(*v))
      {
        errors << "WARNING: pdf does not depend on nuisance parameter, removing " << it->GetName() << "\n";
        const_cast<RooArgSet *>(model.GetNuisanceParameters())->remove(*it);
        continue;
      }
      allowedToFloat.add(*v);
    }
  }

  // check model global observables
  if (model.GetGlobalObservables() != 0)
  {
    for (auto it : *model.GetGlobalObservables())
    {
      RooRealVar *v = dynamic_cast<RooRealVar *>(it);
      if (!v)
      {
        ok = false;
        errors << "ERROR: global observable " << it->GetName() << " is a " << it->ClassName() << " and not a RooRealVar\n";
        continue;
      }
      if (!v->isConstant())
      {
        ok = false;
        errors << "ERROR: global observable " << it->GetName() << " is not constant\n";
        continue;
      }
      if (!pdf->dependsOn(*v))
      {
        errors << "WARNING: pdf does not depend on global observable " << it->GetName() << "\n";
        continue;
      }
    }
  }

  // check the rest of the pdf
  std::unique_ptr<RooArgSet> params(pdf->getParameters(*model.GetObservables()));
  for (auto it : *params)
  {
    if (it->isConstant() || allowedToFloat.contains(*it))
      continue;
    if (it->getAttribute("flatParam"))
      continue;
    errors << "WARNING: pdf parameter " << it->GetName() << " (type " << it->ClassName() << ")"
           << " is not allowed to float (it's not nuisance, poi, observable or global observable)\n";
  }

  if (errors.str() != "")
    spdlog::error(errors.str());
  if (!ok && throwOnFail)
    throw std::invalid_argument(errors.str());
  return ok;
}

int fitTool::profileToData(ModelConfig *mc, RooAbsData *data)
{
  // -----------------------------------------------------------------------------------------------------
  setBinnedLHAttr(mc);
  if (_GKIntegrator)
    RooAbsReal::defaultIntegratorConfig()->method1D().setLabel("RooAdaptiveGaussKronrodIntegrator1D"); // Better numerical integrator
  unique_ptr<RooAbsReal> nll(createNLL(mc, data));

  minimize(nll.get(), mc);
  spdlog::info("minimized nll value {}:", nll->getVal());

  if (_outputFile != "")
  {
    spdlog::info("Saving results to {}", _outputFile.Data());
    // Create output file and save fit results
    TFile *fout = new TFile(_outputFile, "RECREATE");
    fout->cd();

    if (_saveFitResult && (_status != -1))
    {
      _result.get()->Write(); // zirui
    }
    // Get important values to save
    double nllVal = nll->getVal();
    std::map<std::string, double> muMap, NPMap;
    std::map<std::string, double> muErrorUpMap;
    std::map<std::string, double> muErrorDownMap;
    // Save values to TTree
    TTree *nllTree = new TTree("nllscan", "nllscan");
    nllTree->Branch("status", &_status);
    nllTree->Branch("nll", &nllVal);

    for (auto it : *_paramList)
    {
      RooRealVar *POI = dynamic_cast<RooRealVar *>(it);
      muMap[POI->GetName()] = POI->getVal();
      nllTree->Branch(POI->GetName(), &(muMap[POI->GetName()]));

      if (_saveErrors)
      {
        muErrorUpMap[POI->GetName()] = POI->getErrorHi();
        muErrorDownMap[POI->GetName()] = POI->getErrorLo();
        nllTree->Branch((std::string(POI->GetName()) + "__up").c_str(), &(muErrorUpMap[POI->GetName()]));
        nllTree->Branch((std::string(POI->GetName()) + "__down").c_str(), &(muErrorDownMap[POI->GetName()]));
      }
    }

    if (_saveNP)
    {
      for (auto it : *mc->GetNuisanceParameters())
      {
        RooRealVar *NP = dynamic_cast<RooRealVar *>(it);
        NPMap[NP->GetName()] = NP->getVal();
        nllTree->Branch(NP->GetName(), &(NPMap[NP->GetName()]));
      }
    }
    nllTree->Fill();
    nllTree->Write();
    if (_saveWS)
    {
      RooArgSet everything;
      utils::collectEverything(mc, &everything);
      mc->GetWS()->saveSnapshot(_ssName, everything);
      mc->GetWS()->Write();
    }
    fout->Close();
  }
  return _status;
}

void fitTool::minimize(RooAbsReal *nll, ModelConfig *mc)
{
  RooMinimizer minim(*nll);
  if (_errorLevel > 0)
    minim.setErrorLevel(_errorLevel);
  minim.setStrategy(_minStrat);
  minim.setPrintLevel(_printLevel - 1);
  if (_printLevel < 0)
    RooMsgService::instance().setGlobalKillBelow(RooFit::FATAL);
  minim.setProfile(); /* print out time */
  minim.setEps(_minTolerance / 0.001);
  minim.setOffsetting(_nllOffset);
  if (_optConst > 0)
    minim.optimizeConst(_optConst);

  // Line suggested by Stefan, to avoid running out function calls when there are many parameters
  minim.setMaxFunctionCalls(5000 * mc->GetPdf()->getVariables()->getSize());

  _status = 0;

  if (_useSIMPLEX)
  {
    spdlog::info("Starting fit with SIMPLEX...");
    _status += minim.simplex();
  }

  minim.setMinimizerType(_minAlgo.Data());
  // Perform fit with MIGRAD
  _status += minim.minimize(_minAlgo);

  if (_useHESSE)
  {
    spdlog::info("Starting fit with HESSE...");
    _status += minim.hesse();
    minim.save("hesse", "")->Print();
  }

  // Copied from RooAbsPdf::fitTo()
#if ROOT_VERSION_CODE >= ROOT_VERSION(6, 22, 0)
  /*
  if (_chi2fit == 0 && _doSumW2 == 1 && minim.getNPar() > 0)
  {
    spdlog::info("Evaluating SumW2 error...");
    // Calculated corrected errors for weighted likelihood fits
    std::unique_ptr<RooFitResult> rw{minim.save()};
    nll->applyWeightSquared(true);
    spdlog::info("Calculating sum-of-weights-squared correction matrix for covariance matrix");
    minim.hesse();
    std::unique_ptr<RooFitResult> rw2{minim.save()};
    nll->applyWeightSquared(false);

    // Apply correction matrix
    const TMatrixDSym &matV = rw->covarianceMatrix();
    TMatrixDSym matC = rw2->covarianceMatrix();
    ROOT::Math::CholeskyDecompGenDim<double> decomp(matC.GetNrows(), matC);
    if (!decomp)
    {
      spdlog::error("ERROR: Cannot apply sum-of-weights correction to covariance matrix: correction matrix calculated with weight-squared is singular");
      return;
    }

    // replace C by its inverse
    decomp.Invert(matC);
    // the class lies about the matrix being symmetric, so fill in the
    // part above the diagonal
    for (int i = 0; i < matC.GetNrows(); ++i)
    {
      for (int j = 0; j < i; ++j)
      {
        matC(j, i) = matC(i, j);
      }
    }
    matC.Similarity(matV);
    // C now contains V C^-1 V
    // Propagate corrected errors to parameters objects
    minim.applyCovarianceMatrix(matC);
  }
  */
#endif

  if (_useMINOS > 0)
  {
    spdlog::info("Starting fit with MINOS...");
    if (_useMINOS == 1)
    {
      spdlog::info("Evaluating MINOS errors for all POIs...");
      _status += minim.minos(*_paramList);
    }
    else if (_useMINOS == 2)
    {
      spdlog::info("Evaluating MINOS errors for all NPs...");
      _status += minim.minos(*mc->GetNuisanceParameters());
    }
    else if (_useMINOS == 3)
    {
      spdlog::info("Evaluating MINOS errors for both POIs and NPs...");
      _status += minim.minos(RooArgSet(*_paramList, *mc->GetNuisanceParameters()));
    }
    else if (_useMINOS == 4)
    {
      spdlog::info("Evaluating MINOS errors on minos_params passed");
      _status += minim.minos(*_minosPars);
    }
    else
    {
      spdlog::error("Unknown code for MINOS fit {}. Assume running MINOS only on POIs...", _useMINOS);
      _status += minim.minos(*_paramList);
    }
  }
  
  std::cout << "....................INITIALIZING THE FIT UNTIL CONVERGENCE TEST.................................................................." << std::endl;
  bool converged = false;
  int nTries = 0;
  int maxTries = 8; // it never converges really, just repeat until fit gets better...
  int strategy = _minStrat;  // initial strategy, should be 2
  _status = 0;
  while (!converged && nTries < maxTries)
  {
    spdlog::info("Minimization attempt {} with strategy {}", nTries+1, strategy);
    minim.setStrategy(strategy);
    int status_migrad = minim.minimize(_minAlgo.Data());
    if (status_migrad == 0) {
       converged = true; // never happens
       break;
    }
    spdlog::warn("Migrad did not converge (status {}). Retrying with higher strategy.", status_migrad);
    
    // Try SIMPLEX followed by MIGRAD...
    //spdlog::info("Trying SIMPLEX...");
    //minim.simplex(); // this ruins the covariance matrix, I have no idea why
    
    spdlog::info("Trying MIGRAD again..."); // this is reapeating migrad, no need, just add more maxTries... right?
    status_migrad = minim.minimize(_minAlgo.Data());
    if (status_migrad == 0) {
      converged = true; // never happens
      break;
    }
  
    // Optionally increase strategy for next round, it's always 2 anyways...
    if (strategy < 2){
      strategy++;
    }
  
    ++nTries;
  } 
  std::cout << ".........................................I'M DONE HOPE THIS WORKED BYE.............................................." << std::endl;

  if (_saveFitResult)
    _result.reset(minim.save("fitResult", "Fit Results"));
}

void fitTool::setBinnedLHAttr(ModelConfig *mc)
{
  RooWorkspace *w = mc->GetWS();

  RooArgSet funcs = w->allPdfs();
  for (auto it : funcs)
  {
    RooAbsPdf *v = dynamic_cast<RooAbsPdf *>(it);
    std::string name = v->GetName();
    if (v->IsA() == RooRealSumPdf::Class())
    {
      spdlog::info("Set binned likelihood for: {}", v->GetName());
      v->setAttribute("BinnedLikelihood", true);
    }
  }
}

RooAbsReal *fitTool::createNLL(ModelConfig *mc, RooAbsData *data)
{
  RooAbsPdf *pdf = mc->GetPdf();
  TStopwatch timer1;
  spdlog::info("Building NLL...");
  // RooAbsReal *nll = pdf->createNLL(*data, NumCPU(_nCPU,3),
  if (_fixStarCache)
    utils::fixRooStarCache(mc->GetWS());

  RooAbsReal *nll = nullptr;

  if (_chi2fit == 0){
  #if ROOT_VERSION_CODE >= ROOT_VERSION(6, 30, 0)
  const RooArgSet *condObs = mc->GetConditionalObservables();
  std::cout << "///////////////////////////////////////////////////////////////////////////////////////////////////////////////////// checking blocks" << std::endl;
  if (condObs)
  {
    if(_rangeName != ""){
      std::cout << "block 1" << std::endl;
      nll = pdf->createNLL(*data, NumCPU(_nCPU), IntegrateBins(_samplingRelTol),
                          Constrain(*mc->GetNuisanceParameters()),
                          GlobalObservables(*mc->GetGlobalObservables()),
                          ConditionalObservables(*condObs),
                          ExternalConstraints(*_externalConstraint), EvalBackend(_EvalBackend.Data()),
                          Range(_rangeName));//, SplitRange()
    }
    else{
      std::cout << "block 2" << std::endl;
      nll = pdf->createNLL(*data, NumCPU(_nCPU), IntegrateBins(_samplingRelTol),
                          Constrain(*mc->GetNuisanceParameters()),
                          GlobalObservables(*mc->GetGlobalObservables()),
                          ConditionalObservables(*condObs),
                          ExternalConstraints(*_externalConstraint), EvalBackend(_EvalBackend.Data()));
    }
  }
  else
  {
    // In this block
    if(_rangeName != ""){
      std::cout << "block 3" << std::endl;
      nll = pdf->createNLL(*data, NumCPU(_nCPU), IntegrateBins(_samplingRelTol),
                         Constrain(*mc->GetNuisanceParameters()),
                         GlobalObservables(*mc->GetGlobalObservables()),
                         ExternalConstraints(*_externalConstraint), EvalBackend(_EvalBackend.Data()),
                         Range(_rangeName),SplitRange(false)); // Include SplitRange() if using multiple simultaneous observables
    }
    else{
      //https://gitlab.cern.ch/tla-atlas-run3/quickFit/-/blob/main/src/fitTool.cxx?ref_type=heads#L422
      std::cout << "block 4" << std::endl;
      nll = pdf->createNLL(*data, NumCPU(_nCPU), IntegrateBins(_samplingRelTol),
                         Constrain(*mc->GetNuisanceParameters()),
                         GlobalObservables(*mc->GetGlobalObservables()),
                         ExternalConstraints(*_externalConstraint), EvalBackend(_EvalBackend.Data()));
    }
  }
  #elif ROOT_VERSION_CODE >= ROOT_VERSION(6, 24, 3)
  const RooArgSet *condObs = mc->GetConditionalObservables();
  if (condObs)
  {
    nll = pdf->createNLL(*data, NumCPU(_nCPU), IntegrateBins(_samplingRelTol),
			 Constrain(*mc->GetNuisanceParameters()),
			 GlobalObservables(*mc->GetGlobalObservables()),
			 ConditionalObservables(*mc->GetConditionalObservables()),
			 ExternalConstraints(*_externalConstraint));
  }
  else
  {
    nll = pdf->createNLL(*data, NumCPU(_nCPU), IntegrateBins(_samplingRelTol),
      Constrain(*mc->GetNuisanceParameters()),
      GlobalObservables(*mc->GetGlobalObservables()),
      ExternalConstraints(*_externalConstraint));
  }

  #else
    if(_rangeName != ""){
      spdlog::info("Building optimized NLL with splitrange...");
      nll = pdf->createNLL(*data, NumCPU(_nCPU),
			   Constrain(*mc->GetNuisanceParameters()),
			   GlobalObservables(*mc->GetGlobalObservables()),
			   ConditionalObservables(*mc->GetConditionalObservables()),
			   ExternalConstraints(*_externalConstraint), Range(_rangeName), SplitRange(false));
    }  
    else {
      spdlog::info("Building optimized NLL without splitrange...");
      nll = pdf->createNLL(*data, NumCPU(_nCPU),
			   Constrain(*mc->GetNuisanceParameters()),
			   GlobalObservables(*mc->GetGlobalObservables()),
			   ConditionalObservables(*mc->GetConditionalObservables()),
			   ExternalConstraints(*_externalConstraint));
    }

  #endif
  } // if chi2fit == 0
  else {
    RooDataHist* dh = new RooDataHist("dh", "dh", *(RooArgSet*)mc->GetObservables(), *data);
    RooAbsReal* chi2 = nullptr;
    if(_rangeName != ""){
      if (_poissonerror) {
        //masked fit
        spdlog::info("Building chi2 with splitrange and Poisson error...");
       chi2 = pdf->createChi2(*dh, RooFit::Extended(true), RooFit::DataError(RooAbsData::Poisson), RooFit::Range("SBLo_Run3TLA,SBHi_Run3TLA"), RooFit::Verbose(true));
       spdlog::info("chi2 SBLo_Run3TLA,SBHi_Run3TLA: {:.2e}", chi2->getVal());
  
//  // for debugging:
//  pdf->setNormRange("SBLo_Run3TLA,SBHi_Run3TLA");
//  chi2 = pdf->createChi2(*dh, RooFit::Extended(true), RooFit::DataError(RooAbsData::Poisson));
//  spdlog::info("chi2 None: {:.2e}", chi2->getVal());
//
//  chi2 = pdf->createChi2(*dh, RooFit::Extended(true), RooFit::DataError(RooAbsData::Poisson), RooFit::Range("SBLo_Run3TLA"));
//  spdlog::info("chi2 SBLo_Run3TLA: {:.2e}", chi2->getVal());
//
//  chi2 = pdf->createChi2(*dh, RooFit::Extended(true), RooFit::DataError(RooAbsData::Poisson), RooFit::Range("SBHi_Run3TLA"));
//  spdlog::info("chi2 SBHi_Run3TLA: {:.2e}", chi2->getVal());
//
//  chi2 = pdf->createChi2(*dh, RooFit::Extended(true), RooFit::DataError(RooAbsData::Poisson), RooFit::Range("Blind_Run3TLA"));
//  spdlog::info("chi2 Blind_Run3TLA: {:.2e}", chi2->getVal());
//
//  chi2 = pdf->createChi2(*dh, RooFit::Extended(true), RooFit::DataError(RooAbsData::Poisson), RooFit::Range("Blind_Run3TLA,SBHi_Run3TLA"));
//  spdlog::info("chi2 Blind_Run3TLA,SBHi_Run3TLA: {:.2e}", chi2->getVal());
//
//  chi2 = pdf->createChi2(*dh, RooFit::Extended(true), RooFit::DataError(RooAbsData::Poisson), RooFit::Range("x"));
//  spdlog::info("chi2 x: {:.2e}", chi2->getVal());
//
//  exit(0);
//
//  chi2 = pdf->chi2FitTo(*dh, RooFit::Extended(true), RooFit::DataError(RooAbsData::Poisson));
//
//  RooRealVar* x = mc->GetWS()->var("obs_x_channel");
//  for (std::string const range_name : {"", "SBLo", "SBHi", "SBLo_Run3TLA", "SBHi_Run3TLA", "BLIND_Run3TLA", })
//    cout << range_name << ": "<< x->getRange(range_name.c_str()).first << " - " << x->getRange(range_name.c_str()).second << endl;
//  // output:
//  // : 135 - 1000
//  // SBLo: 135 - 1000
//  // SBHi: 135 - 1000
//  // SBLo_Run3TLA: 135 - 232
//  // SBHi_Run3TLA: 271 - 1000
//  // BLIND_Run3TLA: 135 - 1000
//
//  double dataEvents = dh->sumEntries();
//  double pdfEvents = pdf->expectedEvents(*x);
//  spdlog::info("Data events: {}", dataEvents); // output: 16153436
//  spdlog::info("PDF expected events: {}", pdfEvents); //output: 17760975.157287084
//
//  x->setVal(271);
//  spdlog::info("PDF at 271: {}", pdf->getVal(*x)); // output: 0.0017685810184839557
//  x->setVal(1000);
//  spdlog::info("PDF at 1000: {}", pdf->getVal(*x)); // output: 9.479269529538759e-06
//
//  RooRealVar* x_from_ws = mc->GetWS()->var("obs_x_channel");
//  RooRealVar* x_from_pdf = (RooRealVar*) mc->GetPdf()->getObservables(*dh)->find("obs_x_channel");
//  RooRealVar* x_from_data = (RooRealVar*) dh->get()->find("obs_x_channel");
//
//  spdlog::info("WS pointer:   {}", (void*)x_from_ws); //output: 0x4696930
//  spdlog::info("PDF pointer:  {}", (void*)x_from_pdf); //output: 0x4696930
//  spdlog::info("Data pointer: {}", (void*)x_from_data); //output: 0x5789430
//
//        exit(0);
      } 
      else {
        spdlog::info("Building chi2 with splitrange and SumW2 error...");
        chi2 = pdf->createChi2(*dh, RooFit::Extended(true), RooFit::DataError(RooAbsData::SumW2), RooFit::Range(_rangeName), RooFit::SplitRange(false));
      }
    } 
    else {
      if (_poissonerror) {
        //XXX native
        spdlog::info("Building chi2 without splitrange and Poisson error...");
        chi2 = pdf->createChi2(*dh, RooFit::Extended(true), RooFit::DataError(RooAbsData::Poisson));
        spdlog::info("chi2: {}", chi2->getVal()); 
      } 
      else {
      spdlog::info("Building chi2 without splitrange and SumW2 error...");
      chi2 = pdf->createChi2(*dh, RooFit::Extended(true), RooFit::DataError(RooAbsData::SumW2));
      }
    }
    RooFormulaVar* half_chi2 = new RooFormulaVar("half_chi2", "0.5*@0", RooArgList(*chi2));
    // NLL = 1/2*chi2

    if (_paramList != nullptr){
      for (RooAbsArg* arg : *_paramList){
	RooRealVar* par = (RooRealVar*)arg;
	double poimin = par->getMin();
	double poimax = par->getMax();

	if (poimin == poimax){
	  spdlog::info("Setting parameter {} constant.", par->GetName());
	  par->setConstant();
	}
      }
    }

    if (_chi2constraints == 1){
      RooWorkspace* w = mc->GetWS();
      RooArgSet constraints;
  for (const auto _pdf: mc->GetWS()->allPdfs()){
    std::string _name = _pdf->GetName();
    if (_name.find("ConstraintPdf") != std::string::npos || _name.find("constr__") != std::string::npos){
      spdlog::info("Constraining parameter {}.", _name);
      constraints.add(*_pdf);
    }
  }

  // crashes if "channellist" still in set of observables for RooConstraintSum
  RooArgSet realobs;
  for (const auto x : *(mc->GetObservables())){
    if (x->InheritsFrom("RooRealVar")){
      realobs.add(*x);
    }
  }

      // commented out, bc/ it includes "obs_x_channelname" in parameters and finds 0 derivative in minimization:
      // RooConstraintSum* constraint_sum = new RooConstraintSum("constraint_sum", "constraint_sum", constraints, realobs);
      RooConstraintSum* constraint_sum = new RooConstraintSum("constraint_sum", "constraint_sum", constraints, RooArgSet());
      RooFormulaVar* constrained_chi2 = new RooFormulaVar("constrained_chi2", "@0+@1", RooArgList(*half_chi2, *constraint_sum));
      // NLL = 1/2*chi2 + 1/2*sum((theta_i-theta^tilde_i)^2)
      // RooConstraintSum = 1/2*sum((theta_i-theta^tilde_i)^2)

      spdlog::info("chi2: {}", chi2->getVal());
      spdlog::info("half_chi2: {}", half_chi2->getVal());
      spdlog::info("constraint_sum: {}", constraint_sum->getVal());
      spdlog::info("constrained_chi2: {}", constrained_chi2->getVal());
	
      nll = constrained_chi2;
    }
    else {
      nll = half_chi2;
    }

    nll->Print();
  }

  if (_fixStarCache)
    utils::fixRooStarCache(mc->GetWS()); // needs to be done twice.

  if (_chi2fit == 0)
    nll->enableOffsetting(_nllOffset);
  
  timer1.Stop();
  double t_cpu_ = timer1.CpuTime() / 60.;
  double t_real_ = timer1.RealTime() / 60.;
  spdlog::info("NLL built in {} min (cpu), {} min (real)", t_cpu_, t_real_);
  return nll;
}

void fitTool::setStorageLevel(int level)
{
  if (_minAlgo != "Minuit2")
  {
    spdlog::warn("Storage level can only be set for Minuit2");
    return;
  }
  ROOT::Math::IOptions *opt = &ROOT::Math::MinimizerOptions::Default(_minAlgo);
  opt->SetValue("StorageLevel", level);
  ROOT::Math::MinimizerOptions::SetDefaultExtraOptions(opt);
}

void fitTool::setSaveHesse(bool flag)
{
  _saveHesse = flag;

  // Sanity checks
  if (_saveHesse)
  {
    if (_outputFile == "")
      auxUtils::alertAndAbort("Request saving Hesse pdf in output file while output file name is not provided");

    if (!_saveWS)
    {
      spdlog::warn("Request saving Hesse pdf in output file. Enable workspace saving");
      _saveWS = true;
    }

    if (!_useHESSE)
    {
      spdlog::warn("Request saving Hesse pdf in output file. Enable hesse algorithm");
      _useHESSE = true;
    }
  }
}

void fitTool::createMultiGaus(ModelConfig *mc, RooFitResult *res)
{
  TString pdfName = TString(mc->GetPdf()->GetName()) + "_hesse";
  std::unique_ptr<RooAbsPdf> gaus(res->createHessePdf(res->floatParsFinal()));
  gaus->SetName(pdfName);
  mc->GetWS()->import(*gaus);
  spdlog::info("Hesse pdf {} saved in workspace {}", pdfName.Data(), mc->GetWS()->GetName());
}

double fitTool::minimizeHessePdf(RooAbsPdf *pdf)
{
  RooFormulaVar nll("nll", "-log(@0)", RooArgList(*pdf));

  RooMinimizer minim(nll);
  minim.setErrorLevel(0.5);
  minim.setStrategy(1);
  minim.setPrintLevel(0);
  minim.setProfile();
  minim.setEps(1e-3);
  minim.setOffsetting(0);
  minim.optimizeConst(2);
  minim.setMinimizerType("Minuit2");
  minim.minimize("Minuit2", "Migrad");

  return 2 * nll.getVal();
}
void fitTool::findSigma(ModelConfig *mc, RooAbsData *data,RooRealVar* v)
{
  
  
  // Optimize intial values of parameters using saved Hesse pdf
  // -----------------------------------------------------------------------------------------------------
  setBinnedLHAttr(mc);
  unique_ptr<RooAbsReal> nll(createNLL(mc, data));

  minimize(nll.get(), mc);

  RooAbsPdf *pdf = mc->GetPdf();
  RooArgSet* vars = pdf->getVariables();
  double sMinNll = nll->getVal();
  RooStats::RemoveConstantParameters(vars);
  vars->add(*v, kTRUE);
  RooArgSet* snap = dynamic_cast<RooArgSet*>(vars->snapshot());
  
  double fNsigma = 1;
  double fPrecision = 0.005;
  double fEps = 1;
  double val = v->getVal();
  double err = fNsigma * v->getError();
  double shi = findSigma(sMinNll, val+err, val, v, fNsigma, fPrecision, fEps, mc, data);
  *vars = *snap;
  double slo = findSigma(sMinNll, val-err, val, v, -fNsigma, fPrecision, fEps, mc, data);
  *vars = *snap;
  spdlog::info("*************************************************");
  spdlog::info("1 sigma High {} ", shi);
  spdlog::info("1 sigma Low {} ", slo);
  spdlog::info("*************************************************");
  v->setAsymError (std::isnan(slo)?1.0:slo, std::isnan(shi)?-1.0:shi);
  v->Print();
  nll.reset();
 
}
double fitTool::findSigma( double nll_min, double val_guess, double val_mle, RooRealVar* par, double nsigma, double precision, double fitTol,ModelConfig *mc, RooAbsData *data )
{
  const int maxiter = 25;
  val_guess = UseLimits (par, val_guess);
  int direction = nsigma>=0.0 ? +1 : -1;
  int nDamping = 1;
  double damping_factor = 1.0;
  std::map<double,double> guess_to_corr;
  double tmu = TMath::QuietNaN();

  // RooLinkedList sFitCmdList(fFitCmdList);
  // RooLinkedList sScanCmdList(fScanCmdList);
  // RooLinkedList sNllCmdList(fNllCmdList);



  if (precision <= 0.0) {
    // RooFit default tolerance is 1.0.
    double eps = 0.001 * (fitTol > 0.0 ? fitTol : 1.0);
    precision = 5.0*eps / (nsigma*nsigma);
  }

  int iter = 0;
  for (; iter < maxiter; iter++) {
   // coutI(ObjectHandling) << "ExtendedMinimizer::findSigma(" << fName << ") " << Form("Parameter %s %+gsigma iteration %d: start %g (MLE%+g)", par->GetName(), nsigma, iter+1, val_guess, val_guess-val_mle) << endl;
    double val_pre = val_guess;

    // RooArgSet* poiSet = dynamic_cast<RooArgSet*>(RooArgSet(*par).snapshot());
    par->setVal(val_guess);
    par->setConstant(1);
    // dynamic_cast<RooRealVar*>(poiSet->first())->setConstant(1);
    // const RooCmdArg& arg1 = Cond(*poiSet); scanCmdList.Add((TObject*)&arg1);
    // const RooCmdArg& arg2 = ReuseNLL(1); scanCmdList.Add((TObject*)&arg2);
    // const RooCmdArg& arg3 = Scan(0); scanCmdList.Add((TObject*)&arg3);
   setBinnedLHAttr(mc);
   unique_ptr<RooAbsReal> nll_tmp(createNLL(mc, data));

    minimize(nll_tmp.get(), mc);
    double nll = nll_tmp->getVal();
    

    tmu = 2.0 * (nll-nll_min);
    double sigma_guess = fabs(val_guess-val_mle);
    if (tmu > 0.01) sigma_guess /= sqrt(tmu);
    else sigma_guess *= 10.0;  // protect against tmu<=0, and also don't move too far

    double corr = damping_factor*(val_pre - val_mle - nsigma*sigma_guess);

    for (std::map<double,double>::iterator iguess= guess_to_corr.begin(); iguess != guess_to_corr.end(); ++iguess) {
      if (fabs(iguess->first - val_pre) < direction*val_pre*0.02) {
        damping_factor *= 0.8;
        // coutW(ObjectHandling) << "ExtendedMinimizer::findSigma(" << fName << ") Changing damping factor to " << damping_factor << endl;
        if (nDamping++ > 10) {
          nDamping = 1;
          damping_factor = 1.0;
        }
        corr *= damping_factor;
        break;
      }
    }

    // subtract off the difference in the new and damped correction
    val_guess -= corr;
    guess_to_corr[val_pre] = corr;
    val_guess= UseLimits (par, val_guess);
    double relprecision = precision*fabs(val_guess-val_mle);
    double delta = val_guess-val_pre;

    // coutI(ObjectHandling) << "ExtendedMinimizer::findSigma(" << fName << ") " << Form("%s %.3f (MLE%+.3f) -> %.3f (MLE%+.3f), change %+.3f, precision %.3f, -2lnL %.4f, sigma(guess) %.3f", par->GetName(), val_pre, val_pre-val_mle, val_guess, val_guess-val_mle, delta, relprecision, tmu, sigma_guess) << endl;

    // coutI(ObjectHandling) << "ExtendedMinimizer::findSigma(" << fName << ") NLL:                 " << nll << endl;
    // coutI(ObjectHandling) << "ExtendedMinimizer::findSigma(" << fName << ") delta(NLL):          " << nll-nll_min << endl;
    // coutI(ObjectHandling) << "ExtendedMinimizer::findSigma(" << fName << ") nsigma*sigma(pre):   " << fabs(val_pre-val_mle) << endl;
    // coutI(ObjectHandling) << "ExtendedMinimizer::findSigma(" << fName << ") sigma(guess):        " << sigma_guess << endl;
    // coutI(ObjectHandling) << "ExtendedMinimizer::findSigma(" << fName << ") par(guess):          " << val_guess+corr << endl;
    // coutI(ObjectHandling) << "ExtendedMinimizer::findSigma(" << fName << ") best-fit val:        " << val_mle << endl;
    // coutI(ObjectHandling) << "ExtendedMinimizer::findSigma(" << fName << ") tmu:                 " << tmu << endl;
    // coutI(ObjectHandling) << "ExtendedMinimizer::findSigma(" << fName << ") Precision:           " << direction*val_guess*precision << endl;
    // coutI(ObjectHandling) << "ExtendedMinimizer::findSigma(" << fName << ") Correction:          " << -corr << endl;
    // coutI(ObjectHandling) << "ExtendedMinimizer::findSigma(" << fName << ") nsigma*sigma(guess): " << fabs(val_guess-val_mle) << endl;
    // cout << endl;

    if (fabs(delta) <= relprecision) break;
    nll_tmp.reset();
  }
  if (iter >= maxiter) {
    cerr << "findSigma failed after " << iter << " iterations" << endl;
    return TMath::QuietNaN();
  }

  double err= val_guess-val_mle;
  //coutI(ObjectHandling) << "ExtendedMinimizer::findSigma(" << fName << ") " << Form("%s %+gsigma = %.3f at -2lnL = %.4f after %d iterations", par->GetName(), nsigma, err, tmu, iter+1) << endl;

  // RooLinkedList fFitCmdList(sFitCmdList);
  // RooLinkedList fScanCmdList(sScanCmdList);
  // RooLinkedList fNllCmdList(sNllCmdList);

  // cmdList = scanCmdList;

  return err;
}
double fitTool::UseLimits(const RooRealVar* par, double val)
{
  if (val < par->getMin()) {
    // coutP(ObjectHandling) << "ExtendedMinimizer::UseLimits(" << fName << ") " << Form("%s = %g limited by minimum at %g", par->GetName(), val, par->getMin()) << endl;
    return par->getMin();
  } else if (val > par->getMax()) {
    // coutP(ObjectHandling) << "ExtendedMinimizer::UseLimits(" << fName << ") " << Form("%s = %g limited by maximum at %g", par->GetName(), val, par->getMax()) << endl;
    return par->getMax();
  }
  return val;
}
