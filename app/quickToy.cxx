#include "CommonHead.h"
#include "RooFitHead.h" 
#include "RooStatsHead.h"

#include <boost/program_options.hpp>

#include "auxUtils.h"
#include "utils.h"

std::string _outputFile = "";
std::string _inputFile = "";
std::string _dataName = "toyData";
std::string _wsName = "combWS";
std::string _mcName = "ModelConfig";
std::string _snapshot = "";

std::string _poiStr = "";

int _seed = 0;

int main( int argc, char** argv )
{
  namespace po = boost::program_options;
  po::options_description desc( "quickFit options" );
  desc.add_options()
    // IO Options 
    ( "inputFile,f",   po::value<std::string>(&_inputFile)->required(),  "Specify the input TFile (REQUIRED)" )

    ( "outputFile,o",  po::value<std::string>(&_outputFile)->required(), "Save fit results to output TFile (REQUIRED)" )

    ( "dataName,d",    po::value<std::string>(&_dataName)->default_value(_dataName),   
                         "Name of the dataset" )
    ( "wsName,w",      po::value<std::string>(&_wsName)->default_value(_wsName),
                         "Name of the workspace" )
    ( "mcName,m",      po::value<std::string>(&_mcName)->default_value(_mcName), 
                         "Name of the model config" )
    ( "snapshot,s",    po::value<std::string>(&_snapshot)->default_value(_snapshot), 
                         "Load snapshot from workspace" )
    ( "poi,p",         po::value<std::string>(&_poiStr)->default_value(_poiStr),     "Specify POIs to be used in fit" )

    ( "seed",         po::value<int>(&_seed)->required(),     "Random seed (REQUIRED)" )
    
    ( "help,h",          "Print help message")
    ;

  po::variables_map vm;
  try
  {
    po::store( po::command_line_parser( argc, argv ).options( desc ).run(), vm );
    po::notify( vm );
  }
  catch ( std::exception& ex )
  {
    std::cerr << "Invalid options: " << ex.what() << std::endl;
    std::cout << "Invalid options: " << ex.what() << std::endl;
    std::cout << "Use manager --help to get a list of all the allowed options"  << std::endl;
    return 999;
  }
  catch ( ... )
  {
    std::cerr << "Unidentified error parsing options." << std::endl;
    return 1000;
  }

  // if help, print help
  if ( !vm.count("inputFile") || vm.count( "help" ) )
  {
    std::cout << "Usage: manager [options]\n";
    std::cout << desc;
    return 0;
  }

  RooMsgService::instance().getStream(1).removeTopic(RooFit::NumIntegration) ;
  RooMsgService::instance().getStream(1).removeTopic(RooFit::Fitting) ;
  RooMsgService::instance().getStream(1).removeTopic(RooFit::Minimization) ;
  RooMsgService::instance().getStream(1).removeTopic(RooFit::InputArguments) ;
  RooMsgService::instance().getStream(1).removeTopic(RooFit::Eval) ;
  RooMsgService::instance().setGlobalKillBelow(RooFit::ERROR);
  
  // Get workspace, model, and data from file
  TFile *tf = TFile::Open( (TString) _inputFile );
  if (not tf->IsOpen()) {
    std::cout << "Error: TFile \'" << _inputFile << "\' was not found." << endl;
    return 0;
  }

  RooWorkspace *ws = (RooWorkspace*)tf->Get( (TString) _wsName );
  if (ws == nullptr) {
    std::cout << "Error: Workspace \'" << _wsName << "\' does not exist in the TFile." << endl;
    return 0;
  }
  
  RooStats::ModelConfig *mc = (RooStats::ModelConfig*)ws->obj( (TString) _mcName );
  if (mc == nullptr) {
    std::cout << "Error: ModelConfig \'" << _mcName << "\' does not exist in workspace." << endl;
    return 0;
  }
  
  if (_snapshot != "") {
    vector<std::string> snapshots=auxUtils::Tokenize(_snapshot, ",");
    for (auto snapshot : snapshots){
      if (not ws->loadSnapshot( (TString) snapshot )) {
	std::cout << "Error: Unable to load snapshot " << snapshot << " from workspace." << endl;
	return 0;
      }
    }
  }
  
  // Prepare parameters of interest
  RooArgSet fitPOIs(*mc->GetParametersOfInterest());
  if ( vm.count("poi") ) {
    cout << endl << "Preparing parameters of interest :" << endl;
    std::vector<std::string> poiStrs = auxUtils::Tokenize( _poiStr, "," );
    for( unsigned int ipoi(0); ipoi < poiStrs.size(); ipoi++ ) {
      std::vector<std::string> poiTerms = auxUtils::Tokenize( poiStrs[ipoi], "=" );
      TString poiName = (TString) poiTerms[0];

      // check if variable is in workspace
      if (not ws->var(poiName))  {
        cout << auxUtils::FAIL << "Variable " << poiName << " not in workspace. Skipping." << auxUtils::ENDC << endl;
        continue;
      }

      // set variable for fit
      fitPOIs.add( *(ws->var(poiName)), true );
      if (poiTerms.size() > 1) {
        std::vector<std::string> poiVals = auxUtils::Tokenize( poiTerms[1], "_" );
        if (poiVals.size() == 3) {
          ws->var(poiName)->setRange( std::stof(poiVals[1]), std::stof(poiVals[2]) );
          ws->var(poiName)->setVal( std::stof(poiVals[0]) );
          ws->var(poiName)->setConstant( kFALSE );
        } else if(poiVals.size() == 1) { // Fit the parameter to current value
          if ( std::stof(poiVals[0]) > ws->var(poiName)->getMax() ) {
            ws->var(poiName)->setRange( ws->var(poiName)->getMin(), 2*std::stof(poiVals[0]) );
          }
          if ( std::stof(poiVals[0]) < ws->var(poiName)->getMin() ) {
            ws->var(poiName)->setRange( -2*abs(std::stof(poiVals[0])), ws->var(poiName)->getMax() );
          }
          ws->var(poiName)->setVal( std::stof(poiVals[0]) );
          ws->var(poiName)->setConstant( kTRUE );
        }
        cout << "   ";
        ws->var(poiName)->Print();
      } else {
        ws->var(poiName)->setConstant( kFALSE );
        cout << "   ";
        ws->var(poiName)->Print();
      }
    }
  } else {
    RooRealVar *firstPOI = (RooRealVar*)mc->GetParametersOfInterest()->first();
    cout << endl << "No POIs specified. Will only float the first POI " << firstPOI->GetName() << endl;
    firstPOI->setConstant(kFALSE);
    cout << "   ";
    firstPOI->Print();
    fitPOIs.add( *firstPOI, true );
  }

  cout<<endl<<"Summary of POI setup in the likelihood model"<<endl;
  fitPOIs.Print("v");

  TStopwatch timer;
  cout << endl << "Starting generating toy..." << endl;
  
  // Generate toy
  // mc->GetGlobalObservables()->Print("V");
  utils::randomizeSet(mc->GetPdf(), const_cast<RooArgSet*>(mc->GetGlobalObservables()), _seed);
  // mc->GetGlobalObservables()->Print("V");
  
  unique_ptr<RooDataSet> toyData(mc->GetPdf()->generate(*mc->GetObservables(), Extended(), AutoBinned(kTRUE)));
  toyData->SetName(_dataName.c_str());
  ws->import(*toyData.get());
  
  timer.Stop();
  double t_cpu_ = timer.CpuTime()/60.;
  double t_real_ = timer.RealTime()/60.;
  printf("\nAll operations done in %.2f min (cpu), %.2f min (real)\n", t_cpu_, t_real_);
  // Print summary
  ws->writeToFile(_outputFile.c_str());
  
  cout << endl << "  Workspace with toy dataset (" << _dataName << ") saved in output file "
       << _outputFile << endl;
  return 1;
}
