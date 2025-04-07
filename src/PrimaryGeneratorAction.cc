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

    // default particle kinematic
    G4ParticleTable *particleTable = G4ParticleTable::GetParticleTable();
    G4String particleName;
    G4ParticleDefinition *particle = particleTable->FindParticle(particleName = "mu-");
    // fParticleGun->SetParticleDefinition(particle);
    // fParticleGun->SetParticleMomentumDirection(G4ThreeVector(0., -1, 0));
    // fParticleGun->SetParticleEnergy(50. * MeV);
  }

  //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

  PrimaryGeneratorAction::~PrimaryGeneratorAction()
  {
    delete fParticleGun;
  }

  //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

  void PrimaryGeneratorAction::GeneratePrimaries(G4Event *event)
  {
    // // this function is called at the begining of ecah event
    // //

    // // In order to avoid dependence of PrimaryGeneratorAction
    // // on DetectorConstruction class we get Envelope volume
    // // from G4LogicalVolumeStore.

    // if (!fEnvelopeBox)
    // {
    //   G4LogicalVolume *envLV = G4LogicalVolumeStore::GetInstance()->GetVolume("sm_logical");
    //   if (envLV)
    //     fEnvelopeBox = dynamic_cast<G4Box *>(envLV->GetSolid());
    // }

    // // G4double size = 0.8;
    // // G4double x0 = size * envSizeXY * (G4UniformRand() - 0.5);
    // // G4double y0 = size * envSizeXY * (G4UniformRand() - 0.5);
    // // G4double z0 = -0.5 * envSizeZ;

    // // fParticleGun->SetParticlePosition(G4ThreeVector(5 * cm, 0 * cm, 0.5 * cm));
    // // fParticleGun->SetParticleMomentumDirection(G4ParticleMomentum(-1, 0, 0));

    // G4double fSigmaBeamX = 8 * cm;
    // /// Size of beam position spread along Y axis
    // /// Sigma for Gaussian, and half-width for flat distribution
    // G4double fSigmaBeamZ = 18 * cm;
    // /// Initial beam position along Z axis
    // G4double fBeamY0 = 5 * cm;
    // /// Sigma of Gaussian momentum spread
    // G4double fMomentumGaussianSpread = 0.2;

    // fParticleGun->SetParticlePosition(
    //     G4ThreeVector(G4RandGauss::shoot(0., fSigmaBeamX),
    //                   fBeamY0, G4RandGauss::shoot(0., fSigmaBeamZ)));

    // double energy = fParticleGun->GetParticleEnergy();
    // energy += G4RandGauss::shoot(0., fMomentumGaussianSpread) * energy;
    // fParticleGun->SetParticleEnergy(energy);

    // fParticleGun->GeneratePrimaryVertex(event);

    G4ParticleTable *particleTable = G4ParticleTable::GetParticleTable();
    G4String particleName;
    G4ParticleDefinition *particle;

    G4double momentum = 50. * MeV;
    G4double sigmaMomentum = 10 * MeV;

    G4double xy_spread = 0.5 * mm;
    G4double z_spread = 20 * cm;
    G4double t_spread = 200 * ps;

    for (uint ivertex = 0; ivertex < 10; ivertex++)
    {
      G4int i = (int)(1. * G4UniformRand());
      switch (i)
      {
      case 0:
        particle = particleTable->FindParticle(particleName = "mu-");
        break;
      }

      fParticleGun->SetParticleDefinition(particle);
      G4double pp =
          momentum + (G4UniformRand() - 0.5) * sigmaMomentum;
      G4double mass = particle->GetPDGMass();
      G4double Ekin = sqrt(pp * pp + mass * mass) - mass;

      fParticleGun->SetParticleEnergy(Ekin);
      // G4double angle = (G4UniformRand() - 0.5) * sigmaAngle;
      G4double phi = (G4UniformRand() - 0.5) * 2. * M_PI;
      G4double theta = (G4UniformRand() - 0.5) * 0.27 * M_PI;

      fParticleGun->SetParticleMomentumDirection(G4ThreeVector(sin(phi), cos(phi), sin(theta)));

      // fParticleGun->SetNumberOfParticles((int)(G4UniformRand() * 2) + 1);
      fParticleGun->SetNumberOfParticles(1);

      // 5 cm in z spread
      G4ThreeVector pos{(G4UniformRand() - 0.5) * xy_spread, (G4UniformRand() - 0.5) * xy_spread, (G4UniformRand() - 0.5) * z_spread};
      fParticleGun->SetParticlePosition(pos);

      G4double time = G4UniformRand() * t_spread;
      fParticleGun->SetParticleTime(time);
      fParticleGun->GeneratePrimaryVertex(event);
    }
  }

  //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

} // namespace B1
