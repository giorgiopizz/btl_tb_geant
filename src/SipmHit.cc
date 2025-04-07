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
/// \file B2/B2a/src/TrackerHit.cc
/// \brief Implementation of the B2::TrackerHit class

#include "SipmHit.hh"

#include "G4Circle.hh"
#include "G4Colour.hh"
#include "G4UnitsTable.hh"
#include "G4VVisManager.hh"
#include "G4VisAttributes.hh"
#include "G4SystemOfUnits.hh"

#include <string>
#include <iomanip>

namespace B1
{

    std::string int_to_hex(uint64_t i)
    {
        std::stringstream stream;
        stream << std::setfill('0')
               << std::setw(16)
               << std::hex << i;
        return stream.str();
    }

    //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

    // std::string Digi::GetEvent(uint32_t timetag)
    // {
    //     uint32_t link = fRU_id;
    //     uint32_t elink = fSM_id;
    //     uint32_t channel = fBar_id * 2 + fSipm_id;

    //     G4cout << "RU: " << fRU_id << " SM: " << fSM_id << " Bar: " << fBar_id
    //            << " Sipm: " << fSipm_id << " T1: " << fT1_coarse << " T2: " << fT2_coarse
    //            << " Q: " << fQ_coarse << " channel: " << channel << G4endl;

    //     uint64_t event_h = 0, event_l = 0;

    //     event_h |= (uint64_t)0xF << 60;
    //     event_h |= (uint64_t)timetag << 48;
    //     event_h |= (uint64_t)0xA << 24;
    //     event_h |= (uint64_t)fT1_coarse << 8;
    //     event_h |= ((uint64_t)fT2_coarse >> 2);

    //     event_l |= ((uint64_t)fT2_coarse & ((1 << 8) - 1)) << 62;
    //     event_l |= ((uint64_t)fQ_coarse << 52);
    //     event_l |= (uint64_t)channel;

    //     return std::to_string(link) + "; " + std::to_string(elink) + "; 0x" +
    //            int_to_hex(event_h) + int_to_hex(event_l);
    // }

    G4ThreadLocal G4Allocator<SipmHit> *SipmHitAllocator = nullptr;

    G4bool SipmHit::operator==(const SipmHit &right) const
    {
        return (this == &right) ? true : false;
    }

    //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

    void SipmHit::Draw()
    {
        G4VVisManager *pVVisManager = G4VVisManager::GetConcreteInstance();
        if (pVVisManager)
        {
            G4Circle circle(fPos);
            circle.SetScreenSize(20.);
            circle.SetFillStyle(G4Circle::filled);
            G4VisAttributes attribs(G4Colour::Red());
            circle.SetVisAttributes(attribs);
            pVVisManager->Draw(circle);
        }
    }

    TofhirWord SipmHit::Digitise()
    {
        TofhirWord res{
            false,
            static_cast<uint32_t>(fTRAY_id),
            static_cast<uint32_t>(fRU_id),
            static_cast<uint32_t>(fSM_id),
            0,
            0,
            0,
            0,
            0,
            static_cast<uint32_t>(fBar_id) * 2 + fSipm_id};

        if (fSingleHits.empty())
        {
            return res;
        }

        std::sort(fSingleHits.begin(), fSingleHits.end(),
                  [](const SipmSingleHit &left,
                     const SipmSingleHit &right)
                  {
                      return left.GetTime() < right.GetTime();
                  });

        uint32_t t1_coarse = 0, t2_coarse = 0, q_coarse = 0, t1_fine = 0, t2_fine = 0, q_fine = 0;
        G4double clock = 6.25 * ns;
        t1_coarse = fSingleHits[0].GetTime() / clock;
        t1_fine = 1024 * (fSingleHits[0].GetTime() - t1_coarse * clock);
        t2_coarse = fSingleHits[fSingleHits.size() - 1].GetTime() / clock;
        t2_fine = 1024 * (fSingleHits[fSingleHits.size() - 1].GetTime() - t2_coarse * clock);

        for (size_t i = 0; i < fSingleHits.size(); ++i)
        {
            q_fine += fSingleHits[i].GetEdep() / (MeV / 1000);
        }

        if (q_fine < 10)
        {
            return res;
        }

        t1_coarse = t1_coarse % 32768;
        t2_coarse = t2_coarse % 1024;
        q_fine = q_fine % 1024;

        res = TofhirWord{
            true,
            static_cast<uint32_t>(fTRAY_id),
            static_cast<uint32_t>(fRU_id),
            static_cast<uint32_t>(fSM_id),
            t1_coarse,
            t1_fine,
            t2_coarse,
            t2_fine,
            q_fine,
            static_cast<uint32_t>(fBar_id) * 2 + fSipm_id};

        return res;
    }
} // namespace B2
