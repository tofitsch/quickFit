/* Add your custom classes in this file */
/* Remember also to modify inc/rooCommon.h */
#include "utils.h"
#include "auxUtils.h"

#include "fitTool.h"
#include "asimovTool.h"
#include "limitTool.h"

#include "RooFormulaVarExt.h"
#include "FlexibleInterpVarExt.h"
#include "FlexibleInterpVarMkII.h"
#include "RooTwoSidedCBShape.h"
#include "HggMG5aMCNLOLineShapePdf.h"
#include "RooDYHistShape.h"
#include "RooEmpXHistShape.h"

#include "RooStarMomentMorph.h"
#include "RooParamKeysPdf.h"
#include "RooParamKeysPdfDev.h"
#include "RooParamHistPdf.h"
#include "RooMCHistConstraint.h"
#include "RooExpandedHistPdf.h"
#include "RooExpandedDataHist.h"
#include "RooBSpline.h"
#include "RooBSplineBases.h"
#include "RooAbsListContainer.h"
#include "Roo2DMomentMorphFunction.h"
#include "Roo1DMomentMorphFunction.h"
#include "PearsonTypeIV.h"
#include "AsymmBreitWigner.h"
#include "ABWxGWithGamma.h"
#include "ABWxG_VBF.h"
#include "ABWxG.h"

#ifdef __CINT__

#pragma link off all globals;
#pragma link off all classes;
#pragma link off all functions;
#pragma link C++ nestedclass;
#pragma link C++ nestedtypedef;

#pragma link C++ class utils+;
#pragma link C++ class auxUtils+;

#pragma link C++ class fitTool+;
#pragma link C++ class asimovTool+;
#pragma link C++ class limitTool+;

#pragma link C++ class RooFormulaVarExt+;
#pragma link C++ class FlexibleInterpVarExt+;
#pragma link C++ class FlexibleInterpVarMkII+;
#pragma link C++ class RooTwoSidedCBShape+;
#pragma link C++ class HggMG5aMCNLOLineShapePdf+;
#pragma link C++ class RooDYHistShape+;
#pragma link C++ class RooEmpXHistShape+;

#pragma link C++ class ABWxG+;
#pragma link C++ class ABWxG_VBF+;
#pragma link C++ class ABWxGWithGamma+;
#pragma link C++ class AsymmBreitWigner+;
#pragma link C++ class PearsonTypeIV+;
#pragma link C++ class RooAbsListContainer+;
#pragma link C++ class RooStats::HistFactory::RooBSplineBases+;
#pragma link C++ class RooStats::HistFactory::RooBSpline+;
#pragma link C++ class RooExpandedDataHist+;
#pragma link C++ class RooExpandedHistPdf+;
#pragma link C++ class RooMCHistConstraint+;
#pragma link C++ class RooParamHistPdf+;
#pragma link C++ class RooParamKeysPdfDev+;
#pragma link C++ class RooParamKeysPdf+;
#pragma link C++ class RooStarMomentMorph+;
#pragma link C++ class Roo1DMomentMorphFunction+;
#pragma link C++ class Roo2DMomentMorphFunction+;

#pragma link C++ class std::list<RooAbsData*>::iterator;

#endif
