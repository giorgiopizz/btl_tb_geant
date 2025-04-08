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

#include "Randomize.hh"
#include "G4Poisson.hh"

#include <string>
#include <iomanip>


namespace noise
{

    const G4double Npe_to_pC = 0.016 * pC; // [pC/pe]
    const float ScintillatorRiseTime = 1.1;        // ns
    const float ScintillatorDecayTime = 40.;       // ns
    const float SigmaElectronicNoise = 1.;         // p.e.
    const float SinglePhotonTimeResolution = 0.06; // ns
    const float DarkCountRate = 10.;               // GHz
    const float SigmaClock = 0.015;                // ns

    const float TimeThreshold1_ = 20.; // p.e.
    const float TimeThreshold2_ = 50.; // p.e.

    const float ScintillatorDecayTime2_ = ScintillatorDecayTime * ScintillatorDecayTime;
    const float SigmaElectronicNoise2_ = SigmaElectronicNoise * SigmaElectronicNoise;
    const float SPTR2_ = SinglePhotonTimeResolution * SinglePhotonTimeResolution;
    const float DCRxRiseTime_ = DarkCountRate * ScintillatorRiseTime;
    const float SigmaClock2_ = SigmaClock * SigmaClock;

    float sigma2_DCR(const float npe)
    {
        return DCRxRiseTime_ * ScintillatorDecayTime2_ / npe / npe;
    }

    float sigma_stochastic(const float Npe)
    {
        return 4.293 / std::sqrt(Npe);
    }

    float sigma2_electronics(const float Npe)
    {
        return SigmaElectronicNoise2_ * ScintillatorDecayTime2_ / Npe / Npe;
    }
}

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

    // Digitizes a cluster of hits into a TofHirWord
    TofhirWord SipmHit::DigitizeCluster(const std::vector<SipmSingleHit> &cluster)
    {
        TofhirWord res; // Empty word to fill
        res.isValid = false;

        if (cluster.empty())
        {
            return res;
        }

        G4double initial_time = cluster[0].GetTime();
        G4double Npe = 0;

        // Integrate charge within 12.5 ns
        for (size_t i = 0; i < cluster.size(); ++i)
        {
            if (cluster[i].GetTime() >= initial_time + 12.5 * ns)
            {
                break;
            }
            Npe += cluster[i].GetEdep();
        }

        Npe = G4Poisson(Npe);

        if (Npe < 4)
        {
            return res; // Return empty word (invalid hit)
        }

        // should fake t2 from pulse shape!
        G4double t1 = cluster[0].GetTime() / ps;
        G4double t2 = cluster[cluster.size() - 1].GetTime() / ps;

        float sigma = noise::sigma_stochastic(Npe);
        float smearing_stat_thr1 = G4RandGauss::shoot(0., sigma);
        float smearing_stat_thr2 = G4RandGauss::shoot(0., sigma);

        t1 = t1 + smearing_stat_thr1;
        t2 = t2 + smearing_stat_thr2;

        float sigma2_tot_thr1 = noise::SPTR2_ / noise::TimeThreshold1_ + noise::sigma2_DCR(Npe) + noise::sigma2_electronics(Npe) + noise::SigmaClock2_;
        float sigma2_tot_thr2 = noise::SPTR2_ / noise::TimeThreshold2_ + noise::sigma2_DCR(Npe) + noise::sigma2_electronics(Npe) + noise::SigmaClock2_;

        // --- Smear the arrival times using the correlated uncertainties:
        float smearing_thr1_uncorr = G4RandGauss::shoot(0., sqrt(sigma2_tot_thr1));
        float smearing_thr2_uncorr = G4RandGauss::shoot(0., sqrt(sigma2_tot_thr2));

        t1 += smearing_thr1_uncorr;
        t2 += smearing_thr2_uncorr;

        const G4double clock = 6250;

        // Sort the cluster just in case (may already be sorted)

        uint32_t t1_coarse = 0, t2_coarse = 0, t1_fine = 0, t2_fine = 0, q_fine = 0;
        t1_coarse = t1 / clock;
        t1_fine = 1024 * (t1 - t1_coarse * clock) / clock;
        t2_coarse = t2 / clock;
        t2_fine = 1024 * (t2 - t2_coarse * clock) / clock;

        // should use chebyshev coefficients for the conversion?
        q_fine = Npe * noise::Npe_to_pC / pC;

        // Hardware constraints (simulate bit size wraparound)
        t1_coarse = t1_coarse % 32768;
        t1_fine = t1_fine % 1024;
        t2_coarse = t2_coarse % 1024;
        t2_fine = t2_fine % 1024;
        q_fine = q_fine % 1024;

        // Fill the result (adapt this to your TofHirWord interface)

        res.TRAY_id = static_cast<uint32_t>(fTRAY_id);
        res.RU_id = static_cast<uint32_t>(fRU_id);
        res.SM_id = static_cast<uint32_t>(fSM_id);
        res.isValid = true;
        res.t1coarse = t1_coarse;
        res.t1fine = t1_fine;
        res.t2coarse = t2_coarse;
        res.t2fine = t2_fine;
        res.qfine = q_fine;
        res.channelID = static_cast<uint32_t>(fBar_id) * 2 + fSipm_id;
        res.pv = cluster[0].GetPV();

        return res;
    }

    std::vector<TofhirWord> SipmHit::Digitise()
    {
        std::vector<TofhirWord> all_digits;

        const bool deadTime = true; // Set to true to stop digitization after the first cluster

        const double clusterTimeWindow = 500 * ps; // 500 ps or 1 ns depending on realism

        std::vector<SipmSingleHit> current_cluster;
        G4double last_hit_time = -1e9;

        std::sort(fSingleHits.begin(), fSingleHits.end(),
                  [](const SipmSingleHit &left, const SipmSingleHit &right)
                  {
                      return left.GetTime() < right.GetTime();
                  });
        for (const auto &hit : fSingleHits)
        {
            if (current_cluster.empty() || hit.GetTime() - last_hit_time < clusterTimeWindow)
            {
                current_cluster.push_back(hit);
            }
            else
            {
                TofhirWord digitized = DigitizeCluster(current_cluster);
                if (digitized.isValid)
                { // Make sure it's not empty (you might need to define isValid())
                    all_digits.push_back(digitized);
                }
                current_cluster.clear();
                if (deadTime)
                    break;
                current_cluster.push_back(hit);
            }
            last_hit_time = hit.GetTime();
        }

        // Final cluster
        if (!current_cluster.empty())
        {
            TofhirWord digitized = DigitizeCluster(current_cluster);
            if (digitized.isValid)
            {
                all_digits.push_back(digitized);
            }
        }
        return all_digits;
    }
} // namespace B2
