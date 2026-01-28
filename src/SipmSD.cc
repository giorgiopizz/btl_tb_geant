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
/// \file B2/B2a/src/TrackerSD.cc
/// \brief Implementation of the B2::TrackerSD class

#include "SipmSD.hh"

#include "G4HCofThisEvent.hh"
#include "G4SDManager.hh"
#include "G4Step.hh"
#include "G4ThreeVector.hh"
#include "G4ios.hh"
#include "G4Poisson.hh"
#include "G4SystemOfUnits.hh"
#include "TrackingAction.hh"

namespace B1
{

  G4double LightYield = 40000. / MeV; // [photons/MeV]
  G4double LightCollectionEff = 0.25;
  G4double PhotonDetectionEff = 0.20;
  // G4double LightCollectionSlope = 0.075 * ns / cm; //    [ns/cm]
  G4double LightCollectionSlope = 0.095 * ns / cm;        //    [ns/cm]
  G4double LightCollectionSlope_sigma = 0.0045 * ns / cm; //    [ns/cm]

  G4double LCEpositionSlope = 0.038 / cm;       // [1/cm] LCE variation vs longitudinal position shift
  G4double LCEpositionSlope_sigma = 0.018 / cm; // [1/cm] LCE variation vs longitudinal position shift
  // G4double LCEpositionSlope = 0.038 / cm;          // [1/cm] LCE variation vs longitudinal position shift

  //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

  SipmSD::SipmSD(const G4String &name, const G4String &hitsCollectionName)
      : G4VSensitiveDetector(name)
  {
    collectionName.insert(hitsCollectionName);
  }

  //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

  void SipmSD::Initialize(G4HCofThisEvent *hce)
  {
    // Create hits collection

    fHitsCollection = new SipmHitsCollection(SensitiveDetectorName, collectionName[0]);

    // Add this collection in hce

    G4int hcID = G4SDManager::GetSDMpointer()->GetCollectionID(collectionName[0]);
    hce->AddHitsCollection(hcID, fHitsCollection);

    fTmpHits.clear();
  }

  //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

  G4bool SipmSD::ProcessHits(G4Step *step, G4TouchableHistory *)
  {
    // energy deposit
    G4double edep = step->GetTotalEnergyDeposit();

    if (edep == 0.)
      return false;

    // Get the PV
    PV pv;

    G4Track *track = step->GetTrack();
    G4int trackID = track->GetTrackID();

    // Walk back to the primary
    while ((*trackInfoMap)[trackID].parentID != 0)
    {
      trackID = (*trackInfoMap)[trackID].parentID;
    }

    // Now trackID is the primary particle
    auto itPrimary = trackInfoMap->find(trackID);
    if (itPrimary != trackInfoMap->end())
    {
      const TrackInfo &primaryInfo = itPrimary->second;

      G4ThreeVector primaryVertexPos = primaryInfo.vertexPosition;
      G4double primaryVertexTime = primaryInfo.vertexTime;

      pv.vertexTime = primaryVertexTime;
      pv.vertexPosition = primaryVertexPos;
    }

    G4TouchableHandle touch = step->GetPreStepPoint()->GetTouchableHandle();

    G4ThreeVector worldPosition = step->GetPreStepPoint()->GetPosition();
    G4ThreeVector localPosition = touch->GetHistory()->GetTopTransform().TransformPoint(worldPosition);

    G4double lyso_dx = 27.35 * mm, lyso_dy = 1.56 * mm, lyso_dz = 1.875 * mm;
    G4double eps = 0.1 * mm;

    if (abs(localPosition.x()) > (lyso_dx + eps) || abs(localPosition.y()) > (lyso_dy + eps) || abs(localPosition.z()) > (lyso_dz + eps))
    {
      G4cout << "\n\nError, out of bound hit" << G4endl;
      G4cout << "Hit localPosition: " << localPosition.x() / mm << " " << localPosition.y() / mm << " " << localPosition.z() / mm << G4endl;
    }

    G4double hit_pos_x = localPosition.x();

    G4int i_bar, i_sm, i_ru, i_tray;
    i_bar = touch->GetCopyNumber(1);
    i_sm = touch->GetCopyNumber(2);
    i_ru = touch->GetCopyNumber(3);
    i_tray = touch->GetCopyNumber(4);

    G4double dist_l = abs(lyso_dx - localPosition.x());
    G4double dist_r = abs((-lyso_dx) - localPosition.x());

    // G4cout << "Hit ru, sm, x, y, z, lyso_dx, dist_l, dist_r, (dist_l+dist_r)/(2*lyso_dx): " << i_ru << " " << i_sm << " "
    //        << localPosition.x() / mm << " " << localPosition.y() / mm << " " << localPosition.z() / mm << " "
    //        << lyso_dx / mm << " "
    //        << dist_l / mm << " "
    //        << dist_r / mm << " "
    //        << (dist_l + dist_r) / (2 * lyso_dx) << G4endl;

    // collect energy deposited in this step
    // G4int Npe = edep * LightYield * LightCollectionEff * PhotonDetectionEff;
    G4int Npe = edep * 2285. / MeV;

    // FIXME should compute time separately between sipm, maybe use StepPoint position?
    G4double time = step->GetPreStepPoint()->GetGlobalTime();

    // G4double time_lr[2] = {
    //     time + LightCollectionSlope * dist_l,
    //     time + LightCollectionSlope * dist_r,
    // };

    G4double time_lr[2] = {
        time + G4RandGauss::shoot(LightCollectionSlope, LightCollectionSlope_sigma) * dist_l,
        time + G4RandGauss::shoot(LightCollectionSlope, LightCollectionSlope_sigma) * dist_r,
    };

    // Npe = G4Poisson(Npe);

    // Energy deposition in pC, but no unit is used
    G4double Edep_lr[2] = {
        Npe * (1 - hit_pos_x * G4RandGauss::shoot(LCEpositionSlope, LCEpositionSlope_sigma)),
        Npe * (1 + hit_pos_x * G4RandGauss::shoot(LCEpositionSlope, LCEpositionSlope_sigma)),
    };

    // G4cout << "Hit (tray, ru, sm, bar, x, y, z, time, edep, npe): " << i_tray << " " << i_ru << " " << i_sm << " " << i_bar << " "
    //        << localPosition.x() / mm << " " << localPosition.y() / mm << " " << localPosition.z() / mm << " "
    //        << time / ns << " "
    //        << edep / MeV << " "
    //        << Npe << G4endl;

    // top sipm
    for (G4int i_sipm = 0; i_sipm < 2; i_sipm++)
    {
      G4int SipmGlobalId = i_tray * 6 * 24 * 16 * 2 + i_ru * 24 * 16 * 2 + i_sm * 16 * 2 + i_bar * 2 + i_sipm;

      if (fTmpHits.find(SipmGlobalId) == fTmpHits.end())
      { // make new hit
        fTmpHits[SipmGlobalId] = new SipmHit(i_sipm, i_bar, i_sm, i_ru, i_tray);
        G4double hitX = (touch->GetVolume(1)->GetTranslation().x() +
                         touch->GetVolume(0)->GetTranslation().x()) /
                        CLHEP::cm;
        G4double hitY = (touch->GetVolume(1)->GetTranslation().x() +
                         touch->GetVolume(0)->GetTranslation().y()) /
                        CLHEP::cm;
        G4double hitZ = touch->GetVolume(1)->GetTranslation().z() / CLHEP::cm;
        fTmpHits[SipmGlobalId]->SetPos(G4ThreeVector(hitX, hitY, hitZ)); // in cm
      }

      // G4cout << "Hit (isipm, time, edep): " << i_sipm << " " << time_lr[i_sipm] / ns << " " << Edep_lr[i_sipm] << G4endl;

      fTmpHits[SipmGlobalId]->AddSingleHit(Edep_lr[i_sipm], time_lr[i_sipm], pv);
    }

    return true;
  }

  //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

  void SipmSD::EndOfEvent(G4HCofThisEvent *)
  {
    for (auto it = fTmpHits.begin(); it != fTmpHits.end(); ++it)
    {
      fHitsCollection->insert(it->second);
    }
  }

  //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

} // namespace B1
