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
/// \file B1/src/RunAction.cc
/// \brief Implementation of the B1::RunAction class

#include "RunAction.hh"

#include "DetectorConstruction.hh"
#include "PrimaryGeneratorAction.hh"

#include "G4AccumulableManager.hh"
#include "G4LogicalVolume.hh"
#include "G4ParticleDefinition.hh"
#include "G4ParticleGun.hh"
#include "G4Run.hh"
#include "G4RunManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4UnitsTable.hh"

#include "EventAction.hh"

#include "G4AnalysisManager.hh"

namespace B1
{

  //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

  RunAction::RunAction(EventAction *eventAction) : fEventAction(eventAction)
  {
    auto analysisManager = G4AnalysisManager::Instance();
    analysisManager->SetDefaultFileType("root");
    // If the filename extension is not provided, the default file type (root)
    // will be used for all files specified without extension.
    analysisManager->SetVerboseLevel(1);

    // Default settings
    analysisManager->SetNtupleMerging(true);
    // Note: merging ntuples is available only with Root output
    analysisManager->SetFileName("B5");
    if (fEventAction)
    {
      analysisManager->CreateH1("T1", "abs time", 1000, 0., 25);
      analysisManager->CreateNtuple("Hits", "Hits");
      analysisManager->CreateNtupleIColumn("eventID");
      analysisManager->CreateNtupleIColumn("TRAY_id");
      analysisManager->CreateNtupleIColumn("RU_id");
      analysisManager->CreateNtupleIColumn("SM_id");
      analysisManager->CreateNtupleIColumn("t1coarse");
      analysisManager->CreateNtupleIColumn("t1fine");
      analysisManager->CreateNtupleIColumn("t2coarse");
      analysisManager->CreateNtupleIColumn("t2fine");
      analysisManager->CreateNtupleIColumn("qfine");
      analysisManager->CreateNtupleIColumn("channelID");
      analysisManager->CreateNtupleDColumn("pv_X");
      analysisManager->CreateNtupleDColumn("pv_Y");
      analysisManager->CreateNtupleDColumn("pv_Z");
      analysisManager->CreateNtupleDColumn("pv_t");
      analysisManager->FinishNtuple();
      analysisManager->CreateNtuple("TRes", "TRes");
      analysisManager->CreateNtupleIColumn("eventID");
      analysisManager->CreateNtupleDColumn("tdiff");
      analysisManager->FinishNtuple();
    }
    // analysisManager->SetNtupleFileName(0, "B5ntuple");
  }

  //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

  void RunAction::BeginOfRunAction(const G4Run *)
  {

    auto analysisManager = G4AnalysisManager::Instance();

    // Reset histograms from previous run
    analysisManager->Reset();

    // Open an output file
    // The default file name is set in RunAction::RunAction(),
    // it can be overwritten in a macro
    analysisManager->OpenFile();
  }

  //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

  void RunAction::EndOfRunAction(const G4Run *run)
  {
    auto analysisManager = G4AnalysisManager::Instance();
    analysisManager->Write();
    analysisManager->CloseFile(false);
  }

} // namespace B1
