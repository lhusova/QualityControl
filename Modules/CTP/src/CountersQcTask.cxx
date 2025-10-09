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
/// \file   CountersQcTask.cxx
/// \author Marek Bombara
///

#include <TCanvas.h>
#include <TPad.h>
#include <TH1.h>

#include "QualityControl/QcInfoLogger.h"

#include "CTP/CountersQcTask.h"
#include <Framework/InputRecord.h>
#include <Framework/InputRecordWalker.h>
#include <Framework/DataRefUtils.h>
#include "CommonUtils/StringUtils.h"

namespace o2::quality_control_modules::ctp
{

CTPCountersTask::~CTPCountersTask()
{
  // delete mDummyCountsHist;
  // delete mInputCountsHist;
}

void CTPCountersTask::initialize(o2::framework::InitContext& /*ctx*/)
{
  ILOG(Info, Support) << "initialize CountersQcTask" << ENDM; // QcInfoLogger is used. FairMQ logs will go to there as well.

  mInputRateHist = std::make_unique<common::TH1DRatio>("TriggerInputRate", "Input Rates; Input ; Rate [kHz]", o2::ctp::CTP_NINPUTS, 0, o2::ctp::CTP_NINPUTS, true);
  mInputRateHist->SetStats(0);
  getObjectsManager()->startPublishing(mInputRateHist.get());  
 
}

void CTPCountersTask::startOfActivity(const Activity& activity)
{
  ILOG(Info, Support) << "Start of all activitites " << ENDM;
  ILOG(Info, Support) << "startOfActivity " << activity.mId << ENDM;

  mInputRateHist->Reset();

  mPreviousTimeStamp  = activity.mValidity.getMin();
}

void CTPCountersTask::startOfCycle()
{
  ILOG(Info, Support) << "startOfCycle" << ENDM;
}

void CTPCountersTask::monitorData(o2::framework::ProcessingContext& ctx)
{
  // dummy publishing
  // mDummyCountsHist = new TH1D("DummyCounts", "Dummy counts", 1, 0, 1);
  // getObjectsManager()->startPublishing(mDummyCountsHist);
  //  get the input
  // std::cout << "before data reading ";
  ILOG(Info, Support) << "____________________________ start monitor Data" << ENDM;
  o2::framework::InputRecord& inputs = ctx.inputs();
  o2::framework::DataRef ref = inputs.get("readout");

  // if (mCTPconfig == nullptr) {
  //     mCTPconfig = ctx.inputs().get<o2::ctp::CTPConfiguration*>("ctp-config").get();
  // }
  // ILOG(Info, Support) << "Payload size: "<< ref.payloadSize << ENDM;
  const char* pp = ref.payload;
  if (!pp) {
    ILOG(Info, Support) << "no payload pointer "<< ENDM;
  }
  std::string spp = std::string(pp,ref.payloadSize);
  // ILOG(Info, Support) << "the payload message: " << spp << ENDM;
  // std::cout << "the cout payload message: " << spp;
  // std::vector<double> counter;
  // fill the tokens with counters or rcfg
  std::vector<std::string> tokens = o2::utils::Str::tokenize(spp, ' ');
  // std::cout << "........Task: tokens[0]: "<< tokens[0] << std::endl;
  // std::cout << "........Task: Size: "<< spp.size() << std::endl;
  // std::cout << "________Task: ppSize:"<< strlen(pp) << std::endl;
  // ILOG(Info, Support) << " Token size:" << tokens.size() << ";"<< ENDM;
  // ctpconfig - add classes to newly loaded run
  if (tokens[0] == "cnts") {
    
    ILOG(Info, Support) << " Scalers expected:" << o2::ctp::CTPRunScalers::NCOUNTERS + 1 << ";"<< ENDM;
    if (tokens.size() - 1 != (o2::ctp::CTPRunScalers::NCOUNTERS + 1)) {
      LOG(warning) << "Scalers size wrong:" << tokens.size() -1 << " expected:" << o2::ctp::CTPRunScalers::NCOUNTERS + 1 <<";"<< ENDM;
      // std::cout << spp << std::endl;
      return;
    }
    // ILOG(Info, Support) << tokens.size() - 1 <<  "   " << o2::ctp::CTPRunScalers::NCOUNTERS + 1 << ENDM;
    if(mFirstTimeStamp==0) {
      mFirstTimeStamp = std::stold(tokens.at(1));
      mIsStartOfCycle = true;
      ILOG(Info, Support) << "Start of cycle  "  << ENDM;
    }
    else {
      mIsStartOfCycle = false;
    }
    // if(mIsStartOfCycle){
      // std::cout << spp << std::endl;
    // }
    mCurrentTimeStamp = std::stold(tokens.at(1));
    // ILOG(Info, Support) << "timeStamp. " << mCurrentTimeStamp  << " Start of activity ts. " << mFirstTimeStamp << ENDM;
    for (uint32_t i = 2; i < tokens.size(); i++) {  // possition 0 - topic; possition 1 - timestamp
      mCounters[i - 2] = std::stoull(tokens.at(i));
    }
    uint32_t NINPS = 48;
    int offset = 599;
    // ILOG(Info, Support) << "Size beginning.  " << mInpcount.size() << ENDM;
    for (uint32_t i = 0; i < NINPS; i++) {
      if(mIsStartOfCycle){
        mInputRateHist->getNum()->Fill(i,0);
        // ILOG(Info, Support) << "____________ First in cycle  " << mCounters[offset + i]  << ENDM;
        // ILOG(Info, Support) << "____________ First in cycle ..  " << mInpcount.at(i)  << ENDM;
      }
      else {
        int tmp = mCounters[offset + i] - mInpcount.at(i);
        mInputRateHist->getNum()->Fill(i,tmp );
        // ILOG(Info, Support) << "Filling inputs " << mCounters[offset + i] - mInpcount.at(i)  << ENDM;
        // ILOG(Info, Support) << "____________ Integrated inputs " << mCounters[offset + i] << ENDM;
        // ILOG(Info, Support) << "____________ Integrated inputs previous " << mInpcount.at(i) << ENDM;
      }
      // testInpCount = mCounters[offset + i];
    }
    // if(!mIsStartOfCycle)
    mInpcount.erase(mInpcount.begin(), mInpcount.end());
    // ILOG(Info, Support) << "Size after clear .  " << mInpcount.size() << ENDM;
    for (uint32_t i = 0; i < NINPS; i++) {
      mInpcount.push_back(mCounters[offset + i]);
    }
    // ILOG(Info, Support) << "Size after filling .  " << mInpcount.size() << ENDM;
    double timeInterval = mCurrentTimeStamp - mPreviousTimeStamp;
    // ILOG(Info, Support) << "TimeInterval " << timeInterval << ENDM;
    if(!mIsStartOfCycle)mInputRateHist->getDen()->Fill((double)0,timeInterval*1000);
    mPreviousTimeStamp = mCurrentTimeStamp;
    ILOG(Info, Support) << " +++++ End of monitor data:" << ENDM;
  }
}

void CTPCountersTask::endOfCycle()
{
  std::cout << "End of Cycle" << std::endl;
  ILOG(Info, Support) << "endOfCycle" << ENDM;

  mFirstTimeStamp=0;
  mInputRateHist->update();
}

void CTPCountersTask::endOfActivity(const Activity& /*activity*/)
{
  ILOG(Info, Support) << "endOfActivity" << ENDM;
}

void CTPCountersTask::reset()
{
  ILOG(Info, Support) << "Resetting the histograms" << ENDM;
  mInputRateHist->update();
  
}

} // namespace o2::quality_control_modules::ctp
