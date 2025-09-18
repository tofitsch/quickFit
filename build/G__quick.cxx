// Do NOT change. Changes will be lost next time file is generated

#define R__DICTIONARY_FILENAME G__quick
#define R__NO_DEPRECATION

/*******************************************************************/
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#define G__DICTIONARY
#include "ROOT/RConfig.hxx"
#include "TClass.h"
#include "TDictAttributeMap.h"
#include "TInterpreter.h"
#include "TROOT.h"
#include "TBuffer.h"
#include "TMemberInspector.h"
#include "TInterpreter.h"
#include "TVirtualMutex.h"
#include "TError.h"

#ifndef G__ROOT
#define G__ROOT
#endif

#include "RtypesImp.h"
#include "TIsAProxy.h"
#include "TFileMergeInfo.h"
#include <algorithm>
#include "TCollectionProxyInfo.h"
/*******************************************************************/

#include "TDataMember.h"

// Header files passed as explicit arguments
#include "inc/CommonHead.h"
#include "inc/RooFitHead.h"
#include "inc/RooStatsHead.h"
#include "inc/asimovTool.h"
#include "inc/auxUtils.h"
#include "inc/fitTool.h"
#include "inc/limitTool.h"
#include "inc/utils.h"

// Header files passed via #pragma extra_include

// The generated code does not explicitly qualify STL entities
namespace std {} using namespace std;

namespace {
  void TriggerDictionaryInitialization_libquick_Impl() {
    static const char* headers[] = {
"inc/CommonHead.h",
"inc/RooFitHead.h",
"inc/RooStatsHead.h",
"inc/asimovTool.h",
"inc/auxUtils.h",
"inc/fitTool.h",
"inc/limitTool.h",
"inc/utils.h",
nullptr
    };
    static const char* includePaths[] = {
"/cvmfs/sft.cern.ch/lcg/releases/ROOT/6.30.02-fb5be/x86_64-el9-gcc11-opt/include",
"/afs/cern.ch/user/a/agekow/work/tlarun3/FrequentistFramework/xmlAnaWSBuilder/RooFitExtensions",
"/afs/cern.ch/user/a/agekow/work/tlarun3/FrequentistFramework/xmlAnaWSBuilder/RooFitExtensions/RooFitExtensions",
"/afs/cern.ch/user/a/agekow/work/tlarun3/FrequentistFramework/quickFit/inc",
"/afs/cern.ch/user/a/agekow/work/tlarun3/FrequentistFramework/quickFit/src",
"/afs/cern.ch/user/a/agekow/work/tlarun3/FrequentistFramework/quickFit",
"/cvmfs/sft.cern.ch/lcg/views/LCG_105/x86_64-el9-gcc11-opt/include",
"/cvmfs/sft.cern.ch/lcg/releases/ROOT/6.30.02-fb5be/x86_64-el9-gcc11-opt/include/",
"/afs/cern.ch/work/a/agekow/tlarun3/FrequentistFramework/quickFit/build/",
nullptr
    };
    static const char* fwdDeclCode = R"DICTFWDDCLS(
#line 1 "libquick dictionary forward declarations' payload"
#pragma clang diagnostic ignored "-Wkeyword-compat"
#pragma clang diagnostic ignored "-Wignored-attributes"
#pragma clang diagnostic ignored "-Wreturn-type-c-linkage"
extern int __Cling_AutoLoading_Map;
)DICTFWDDCLS";
    static const char* payloadCode = R"DICTPAYLOAD(
#line 1 "libquick dictionary payload"


#define _BACKWARD_BACKWARD_WARNING_H
// Inline headers
#include "inc/CommonHead.h"
#include "inc/RooFitHead.h"
#include "inc/RooStatsHead.h"
#include "inc/asimovTool.h"
#include "inc/auxUtils.h"
#include "inc/fitTool.h"
#include "inc/limitTool.h"
#include "inc/utils.h"

#undef  _BACKWARD_BACKWARD_WARNING_H
)DICTPAYLOAD";
    static const char* classesHeaders[] = {
nullptr
};
    static bool isInitialized = false;
    if (!isInitialized) {
      TROOT::RegisterModule("libquick",
        headers, includePaths, payloadCode, fwdDeclCode,
        TriggerDictionaryInitialization_libquick_Impl, {}, classesHeaders, /*hasCxxModule*/false);
      isInitialized = true;
    }
  }
  static struct DictInit {
    DictInit() {
      TriggerDictionaryInitialization_libquick_Impl();
    }
  } __TheDictionaryInitializer;
}
void TriggerDictionaryInitialization_libquick() {
  TriggerDictionaryInitialization_libquick_Impl();
}
