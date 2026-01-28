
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

#ifndef SipmHit_cc
#define SipmHit_cc 1

#include "G4Allocator.hh"
#include "G4THitsCollection.hh"
#include "G4Threading.hh"
#include "G4ThreeVector.hh"
#include "G4VHit.hh"
#include "G4SystemOfUnits.hh"
#include "PulseShape.hh"

static constexpr double pC = coulomb * 1e-12; // picoCoulomb
namespace B1
{
    /// Tracker hit class
    ///
    /// It defines data members to store the trackID, chamberNb, energy deposit,
    /// and position of charged particles in a selected volume:
    /// - fTrackID, fChamberNB, fEdep, fPos

    struct PV
    {
        G4ThreeVector vertexPosition;
        G4double vertexTime;

        // Default constructor
        PV()
            : vertexPosition(G4ThreeVector(0., 0., 0.)), vertexTime(-1 * ns)
        {
        }

        PV(G4ThreeVector pos, G4double time)
            : vertexPosition(pos), vertexTime(time)
        {
        }
    };

    class SipmSingleHit
    {
    public:
        SipmSingleHit(G4double Edep, G4double Time, PV pv) : fEdep(Edep), fTime(Time), fPV(pv) {};

        G4double GetEdep() const { return fEdep; }
        G4double GetTime() const { return fTime; }
        PV GetPV() const { return fPV; }

    private:
        G4double fEdep = 0;
        G4double fTime = 0;
        PV fPV = {};
    };

    struct TofhirWord
    {
        bool isValid;
        uint32_t TRAY_id;
        uint32_t RU_id;
        uint32_t SM_id;
        uint32_t t1coarse;
        uint32_t t1fine;
        uint32_t t2coarse;
        uint32_t t2fine;
        uint32_t qfine;
        uint32_t channelID;
        PV pv;
    };

    class SipmHit : public G4VHit
    {
    public:
        SipmHit(G4int Sipm_id, G4int Bar_id, G4int SM_id, G4int RU_id, G4int TRAY_id) : fSipm_id(Sipm_id), fBar_id(Bar_id), fSM_id(SM_id), fRU_id(RU_id), fTRAY_id(TRAY_id) {};

        SipmHit(const SipmHit &) = default;
        ~SipmHit() override = default;

        // operators
        SipmHit &operator=(const SipmHit &) = default;
        G4bool operator==(const SipmHit &) const;

        inline void *operator new(size_t);
        inline void operator delete(void *);

        // methods from base class
        void Draw() override;
        // void Print() override;

        inline void AddSingleHit(G4double Edep, G4double Time, PV pv) { fSingleHits.push_back(SipmSingleHit(Edep, Time, pv)); }
        // Set methods
        void SetPos(G4ThreeVector Pos) { fPos = Pos; };

        TofhirWord DigitizeCluster(const std::vector<SipmSingleHit> &cluster, double time0, PulseShape &pulseShape);
        std::vector<TofhirWord> Digitise(double time0, PulseShape &pulseShape);

    public:
        G4int fSipm_id = -1;
        G4int fBar_id = -1;
        G4int fSM_id = -1;
        G4int fRU_id = -1;
        G4int fTRAY_id = -1;

        G4ThreeVector fPos = G4ThreeVector(0, 0, 0);

        std::vector<SipmSingleHit> fSingleHits;
    };

    //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

    using SipmHitsCollection = G4THitsCollection<SipmHit>;

    extern G4ThreadLocal G4Allocator<SipmHit> *SipmHitAllocator;

    //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

    inline void *SipmHit::operator new(size_t)
    {
        if (!SipmHitAllocator)
            SipmHitAllocator = new G4Allocator<SipmHit>;
        return (void *)SipmHitAllocator->MallocSingle();
    }

    //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

    inline void SipmHit::operator delete(void *hit)
    {
        SipmHitAllocator->FreeSingle((SipmHit *)hit);
    }

    //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

} // namespace B1

#endif