#!/bin/bash

# This script is for installing RooFitExtensions. If the user has installed the package somewhere, please make sure cmake can find it
if [ $# -gt 1 ]; then
    outputDir=${1}
else
    outputDir=`pwd`
fi

if [ ! -d ${outputDir}/RooFitExtensions ]; then
    mkdir -vp ${outputDir}
    echo "Cloning RooFitExtensions into target directory ${outputDir}..."
    git clone https://:@gitlab.cern.ch:8443/atlas_higgs_combination/software/RooFitExtensions.git ${outputDir}/RooFitExtensions
    cd RooFitExtensions
    git checkout ba94bfcbfa4f4a4e3541ade09580399e409e8514
    cd ..
fi

if [ -d ${outputDir}/RooFitExtensions ]; then
    pushd ${outputDir}/RooFitExtensions
    git pull
    mkdir -vp build
    cd build
    cmake ../ -DCMAKE_INSTALL_PREFIX=${outputDir}/RooFitExtensions
    make -j 4
    make install
    cd -
    popd
fi

mkdir -vp ${outputDir}/lib/
cp ${outputDir}/RooFitExtensions/lib/* ${outputDir}/lib/

mkdir -vp ${outputDir}/cmake/
cp ${outputDir}/RooFitExtensions/RooFitExtensionsConfig.cmake* ${outputDir}/cmake
