//
// pch.h
//

#pragma once
#include <chrono>
#include <functional>
#include <vector>
#include <tuple>

#include <SIMD.h>
#include <SIMDOps.hpp>
#include <PNM.hpp>
#include <TIFF.hpp>
#include <Grayscale.hpp>
#include <Otsu.hpp>
#include <Bernsen.hpp>
#include <Niblack.hpp>
#include <Sauvola.hpp>
#include <Wolf.hpp>
#include <Gatos.hpp>
#include <Nick.hpp>
#include <GridCalc.hpp>
#include <AdOtsu.hpp>
#include <TRSingh.hpp>
#include <Wan.hpp>
#include <Su.hpp>
#include <ISauvola.hpp>
#include <Bataineh.hpp>
#include <Phansalkar.hpp>
#include <Wellner.hpp>
#include <Bradley.hpp>
#include <Feng.hpp>
#include <Convolution.hpp>
#include <XDoG.hpp>
#include <ZigZag.hpp>
#include <Filter.hpp>
#include <EdgeDetector.hpp>
#include <PseudoWeights.hpp>
#include <ClassifiedPerformance.hpp>
#include <DRDM.hpp>
#include <DIBCOUtils.hpp>

#include "gtest/gtest.h"
