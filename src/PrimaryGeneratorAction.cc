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
/// \file B1/src/PrimaryGeneratorAction.cc
/// \brief Implementation of the B1::PrimaryGeneratorAction class

#include "PrimaryGeneratorAction.hh"

#include "G4Box.hh"
#include "G4LogicalVolume.hh"
#include "G4LogicalVolumeStore.hh"
#include "G4ParticleGun.hh"
#include "G4ParticleTable.hh"
#include "G4SystemOfUnits.hh"
#include "Randomize.hh"

namespace B1
{

  //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

  PrimaryGeneratorAction::PrimaryGeneratorAction()
  {
    G4int n_particle = 1;
    fParticleGun = new G4ParticleGun(n_particle);
  }

  //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

  PrimaryGeneratorAction::~PrimaryGeneratorAction()
  {
    delete fParticleGun;
  }

  //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

  void PrimaryGeneratorAction::GeneratePrimaries(G4Event *event)
  {

    G4ParticleTable *particleTable = G4ParticleTable::GetParticleTable();
    G4String particleName;
    G4ParticleDefinition *particle;

    G4double momentum = 5 * GeV;
    // G4double sigmaMomentum = 0.0001 * momentum;
    G4double sigmaMomentum = 1 * GeV;

    // G4double beam_xy_spread = 55 * mm;

    // G4double beam_x = (G4UniformRand() - 0.5) * 5 * mm; // it was 1.5 cm
    // G4double beam_y = (G4UniformRand() - 0.5) * 35 * mm;

    int i_bar = 6;
    G4double beam_x = G4RandGauss::shoot(+1.4 + (i_bar-8) * 2 * 1.6 * mm, 1.6 * mm);
    G4double beam_y = G4RandGauss::shoot(0, 15 * mm);

    G4double xy_spread = 0 * um;

    // G4double z_spread = 20 * cm;
    G4double z_spread = 0 * cm;

    // G4double t_spread = 200 * ps;
    // G4double t_spread = 2.667 * us;
    G4double t_spread = 2.2 * us;

    // for (uint ivertex = 0; ivertex < 1; ivertex++)
    // {
    //   G4int i = (int)(4 * G4UniformRand());
    //   switch (i)
    //   {
    //   case 0:
    //     particle = particleTable->FindParticle(particleName = "mu-");
    //     break;
    //   case 1:
    //     particle = particleTable->FindParticle(particleName = "mu+");
    //     break;
    //   case 2:
    //     particle = particleTable->FindParticle(particleName = "pi-");
    //     break;
    //   case 3:
    //     particle = particleTable->FindParticle(particleName = "pi+");
    //     break;
    //   }

    for (uint ivertex = 0; ivertex < 1; ivertex++)
    {
      G4int i = (int)(2 * G4UniformRand());
      switch (i)
      {
      // case 0:
      //   particle = particleTable->FindParticle(particleName = "pi-");
      //   break;
      // case 1:
      //   particle = particleTable->FindParticle(particleName = "pi+");
      //   break;
      case 0:
        particle = particleTable->FindParticle(particleName = "mu-");
        break;
      case 1:
        particle = particleTable->FindParticle(particleName = "mu+");
        break;
      }

      fParticleGun->SetParticleDefinition(particle);
      G4double pp =
          momentum + (G4UniformRand() - 0.5) * sigmaMomentum;
      G4double mass = particle->GetPDGMass();
      G4double Ekin = sqrt(pp * pp + mass * mass) - mass;

      fParticleGun->SetParticleEnergy(Ekin);
      // G4double angle = (G4UniformRand() - 0.5) * sigmaAngle;
      // G4double phi = (G4UniformRand() - 0.5) * 2. * M_PI;
      // G4double phi = (G4UniformRand() - 0.5) * 2. * M_PI;
      // // G4double theta = (G4UniformRand() - 0.5) * 0.27 * M_PI;
      // G4double theta = (G4UniformRand() - 0.5) * 0.5 * M_PI;

      // fParticleGun->SetParticleMomentumDirection(G4ThreeVector(sin(phi), cos(phi), sin(theta)));
      fParticleGun->SetParticleMomentumDirection(G4ThreeVector(0, 0, 1));

      // fParticleGun->SetNumberOfParticles((int)(G4UniformRand() * 2) + 1);
      fParticleGun->SetNumberOfParticles(1);

      // 5 cm in z spread
      G4ThreeVector pos{
          beam_x + (G4UniformRand() - 0.5) * xy_spread,
          beam_y + (G4UniformRand() - 0.5) * xy_spread,
          ((G4UniformRand() - 0.5) * z_spread) - 20 * cm, // - 1240.41 * mm,
      };
      fParticleGun->SetParticlePosition(pos);

      G4double time = G4UniformRand() * t_spread;
      fParticleGun->SetParticleTime(time);
      fParticleGun->GeneratePrimaryVertex(event);
    }
  }

  //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

} // namespace B1
