// Copyright 2019-2020 CERN and copyright holders of ALICE O2.
// See https://alice-o2.web.cern.ch/copyright for details of the copyright holders.
// All rights not expressly granted are reserved.
//
// This software is distributed under the terms of the GNU General Public
// License v3 (GPL Version 3), copied verbatim in the file "COPYING".
//
// In applying this license CERN does not waive the privileges and immunities
// granted to it by virtue of its status as an Intergovernmental Organization
// or submit itself to any jurisdiction.

///
/// \file   CountersQcTask.h
/// \author Marek Bombara
///

#ifndef QC_MODULE_CTP_CTPCOUNTERSQCTASK_H
#define QC_MODULE_CTP_CTPCOUNTERSQCTASK_H

#include "QualityControl/TaskInterface.h"
#include "DataFormatsCTP/Configuration.h"
#include "Common/TH1Ratio.h"

class TH1F;
class TH1D;
class TCanvas;

using namespace o2::quality_control::core;
//
// Fake class to compile. If the task CTPCounterTask will beused it will be fixed or the whole task shall be removed.
//
class CTPRunManager
{
};
namespace o2::quality_control_modules::ctp
{

struct runCTP2QC {
  int mRunNumber;
  std::vector<int> mRunClasses;
  int mPositionInCounters;
};

class CTPCountersTask final : public TaskInterface
{
 public:
  /// \brief Constructor
  CTPCountersTask() = default;
  /// Destructor
  ~CTPCountersTask() override;

  // Definition of the methods for the template method pattern
  void initialize(o2::framework::InitContext& ctx) override;
  void startOfActivity(const Activity& activity) override;
  void startOfCycle() override;
  void monitorData(o2::framework::ProcessingContext& ctx) override;
  void endOfCycle() override;
  void endOfActivity(const Activity& activity) override;
  void reset() override;

  void SetRateHisto(TH1D* h, double ofs)
  {
    h->GetXaxis()->SetTimeDisplay(1);
    h->GetXaxis()->SetTimeOffset(ofs);
    h->GetXaxis()->SetTimeFormat("%H:%M");
    h->GetXaxis()->SetNdivisions(808);
  };

 private:
  const o2::ctp::CTPConfiguration* mCTPconfig = nullptr;
  std::array<uint64_t, o2::ctp::CTPRunScalers::NCOUNTERS> mCounters;
  std::vector<uint64_t> mInpcount;
  uint64_t testInpCount;
  bool mIsStartOfCycle = false;
  double mFirstTimeStamp = 0;
  double mPreviousTimeStamp = 0;
  double mCurrentTimeStamp = 0;
  std::unique_ptr<common::TH1DRatio> mInputRateHist = nullptr;      // histogram with ctp inputs
};

class CTPQcRunManager : public CTPRunManager
{
 public:
  /// \brief Constructor
  CTPQcRunManager() = default;
  /// Destructor
  ~CTPQcRunManager(){};
};

} // namespace o2::quality_control_modules::ctp

#endif // QC_MODULE_CTP_CTPCOUNTERSQCTASK_H
