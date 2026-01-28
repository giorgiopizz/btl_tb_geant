//
// ********************************************************************
// * License and Disclaimer                                           *
// *                                                                  *
// * The  Geant4 software  is  copyright of the Copyright Holders  of *
// * the Geant4 Collaboration.  It is provided  under  the terms  and *
// * conditions of the Geant4 Software License,  included in the file *
// * LICENSE and available at  http://cern.ch/geant4/license .  These *
// * include a list of copyright holders.                             *
// *                                                                  *
// * Neither the authors of this software system, nor their employing *
// * institutes,nor the agencies providing financial support for this *
// * work  make  any representation or  warranty, express or implied, *
// * regarding  this  software system or assume any liability for its *
// * use.  Please see the license in the file  LICENSE  and URL above *
// * for the full disclaimer and the limitation of liability.         *
// *                                                                  *
// * This  code  implementation is the result of  the  scientific and *
// * technical work of the GEANT4 collaboration.                      *
// * By using,  copying,  modifying or  distributing the software (or *
// * any work based  on the software)  you  agree  to acknowledge its *
// * use  in  resulting  scientific  publications,  and indicate your *
// * acceptance of all terms of the Geant4 Software license.          *
// ********************************************************************
//
//
/// \file B1/src/EventAction.cc
/// \brief Implementation of the B1::EventAction class

#include "EventAction.hh"

#include "RunAction.hh"
#include "G4AnalysisManager.hh"
#include "G4Event.hh"
#include "G4SDManager.hh"
#include "SipmHit.hh"
#include "TrackingAction.hh"
#include "Randomize.hh"
#include "PulseShape.hh"

namespace B1
{

  //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

  // EventAction::EventAction(RunAction* runAction) : fRunAction(runAction) {}

  // //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

  void EventAction::BeginOfEventAction(const G4Event *)
  {
    // fEdep = 0.;
  }

  //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

  void EventAction::EndOfEventAction(const G4Event *event)
  {
    if (trackInfoMap)
    {
      trackInfoMap->clear();
    }
    auto analysisManager = G4AnalysisManager::Instance();
    // accumulate statistics in run action
    // fRunAction->AddEdep(Npe[0] / 40000);
    // G4cout << "End of event" << G4endl;
    auto hce = event->GetHCofThisEvent();
    auto sdManager = G4SDManager::GetSDMpointer();
    G4int collId;

    collId = sdManager->GetCollectionID("SipmHitsCollection");
    auto hc = hce->GetHC(collId);
    if (!hc)
    {
      G4cout << "No hits collection found." << G4endl;
      return;
    }

    G4int eventID = event->GetEventID();

    // uint32_t timetag = event->GetEventID() % 4096;

    float RU_0_time = 0;
    float RU_1_time = G4RandGauss::shoot(0., 5);


    PulseShape pulseShape;
    // pulseShape.buildMe();

    std::vector<TofhirWord> digis;
    for (unsigned int i = 0; i < hc->GetSize(); ++i)
    {
      auto hit = static_cast<SipmHit *>(hc->GetHit(i));
      std::vector<TofhirWord> sipm_digis;
      if (hit->fRU_id == 0)
        sipm_digis = hit->Digitise(RU_0_time, pulseShape);
      else if (hit->fRU_id == 1)
        sipm_digis = hit->Digitise(RU_1_time, pulseShape);

      digis.insert(digis.end(), std::make_move_iterator(sipm_digis.begin()),
                   std::make_move_iterator(sipm_digis.end()));
      sipm_digis.erase(sipm_digis.begin(), sipm_digis.end());
    }

    std::sort(digis.begin(), digis.end(), [](const TofhirWord &a, const TofhirWord &b)
              { return a.t1coarse < b.t1coarse; });

    G4double first_time = 0;
    const G4double time_window = 100 * ps;
    std::vector<G4double> times;

    const G4double clock = 6250 * ps;

    // return if len of unique RU_ids is < 2!
    std::set<uint32_t> unique_RU_ids;
    for (auto &digi : digis)
    {
      if (digi.SM_id != 10)
        continue;
      unique_RU_ids.insert(digi.RU_id);
    }

    if (unique_RU_ids.size() < 2)
    {
      // G4cout << "Not enough unique RU_ids: " << unique_RU_ids.size() << G4endl;
      return;
    }

    for (auto &digi : digis)
    {
      G4double time = clock * (digi.t1coarse + (digi.t1fine / 1024.0));
      analysisManager->FillH1(0, time / ns);

      // G4double timeEnd = clock * (digi.t2coarse + (digi.t2fine / 1024.0));
      // G4cout << "ToT (ps) " << (timeEnd - time) / ps << G4endl;

      // if (time < first_time + time_window)
      // {
      //   times.push_back(time);
      // }
      // else
      // {
      //   if (!times.empty())
      //   {
      //     G4double tres = (times[times.size() - 1] - times[0]) / ps;
      //     analysisManager->FillNtupleIColumn(1, 0, eventID);
      //     analysisManager->FillNtupleDColumn(1, 1, tres);
      //     analysisManager->AddNtupleRow(1);
      //   }
      //   first_time = time;
      //   times.clear();
      //   times.push_back(time);
      // }

      // G4cout << "good hit" << " TRAY_id: " << digi.TRAY_id << " RU_id: " << digi.RU_id
      //        << " SM_id: " << digi.SM_id << " t1coarse: " << digi.t1coarse
      //        << " t1fine: " << digi.t1fine << " t2coarse: " << digi.t2coarse
      //        << " t2fine: " << digi.t2fine << " qfine: " << digi.qfine
      //        << G4endl;

      if (digi.SM_id != 10)
        continue;

      analysisManager->FillNtupleIColumn(0, 0, eventID);
      analysisManager->FillNtupleIColumn(0, 1, digi.TRAY_id);
      analysisManager->FillNtupleIColumn(0, 2, digi.RU_id);
      analysisManager->FillNtupleIColumn(0, 3, digi.SM_id);
      analysisManager->FillNtupleIColumn(0, 4, digi.t1coarse);
      analysisManager->FillNtupleIColumn(0, 5, digi.t1fine);
      analysisManager->FillNtupleIColumn(0, 6, digi.t2coarse);
      analysisManager->FillNtupleIColumn(0, 7, digi.t2fine);
      analysisManager->FillNtupleIColumn(0, 8, digi.qfine);
      analysisManager->FillNtupleIColumn(0, 9, digi.channelID);
      analysisManager->FillNtupleDColumn(0, 10, digi.pv.vertexPosition.x() / mm);
      analysisManager->FillNtupleDColumn(0, 11, digi.pv.vertexPosition.y() / mm);
      analysisManager->FillNtupleDColumn(0, 12, digi.pv.vertexPosition.z() / mm);
      analysisManager->FillNtupleDColumn(0, 13, (digi.pv.vertexTime + eventID * 2.667 * us) / s);
      analysisManager->AddNtupleRow(0);
    }
  }

  // ....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

} // namespace B1
