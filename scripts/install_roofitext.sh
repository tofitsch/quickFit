#!/bin/bash

# This script is for installing RooFitExtensions. If the user has installed the package somewhere, please make sure cmake can find it
outputDir=${1}

if [ ! -d ${outputDir}/RooFitExtensions ]; then
    mkdir -vp ${outputDir}
    echo "Cloning RooFitExtensions into target directory ${outputDir}..."
    git clone https://gitlab.cern.ch/atlas_higgs_combination/software/RooFitExtensions.git ${outputDir}/RooFitExtensions
fi
