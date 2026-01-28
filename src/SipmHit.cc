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

    const G4double Npe_to_pC = 0.016 * pC;         // [pC/pe]
    const float ScintillatorRiseTime = 1.1;        // ns
    const float ScintillatorDecayTime = 40.;       // ns
    const float SigmaElectronicNoise = 1.;         // p.e.
    const float SinglePhotonTimeResolution = 0.06; // ns
    const float DarkCountRate = 10.;               // GHz

    const float SigmaClock = 0.007;                // ns
    // const float SigmaClock = 0.015;                // ns

    const float TimeThreshold1_ = 20.; // p.e.
    const float TimeThreshold2_ = 50.; // p.e.

    const float ScintillatorDecayTime2_ = ScintillatorDecayTime * ScintillatorDecayTime;
    const float SigmaElectronicNoise2_ = SigmaElectronicNoise * SigmaElectronicNoise;
    const float SPTR2_ = SinglePhotonTimeResolution * SinglePhotonTimeResolution;
    const float DCRxRiseTime_ = DarkCountRate * ScintillatorRiseTime;
    const float SigmaClock2_ = SigmaClock * SigmaClock;

    G4double ReferencePulseNpe_ = 100.; // p.e.
    G4double Npe_to_V_ = 0.0064;        // V
    int adcBitSaturation = 1024;
    G4double adcSaturation_MIP = 600 * pC;
    G4double adcLSB_MIP = adcSaturation_MIP / adcBitSaturation;

    float sigma2_DCR(const float npe)
    {
        // return DCRxRiseTime_ * ScintillatorDecayTime2_ / npe / npe;

        // assuming 10 GHz DCR
        // return pow(183.87617070802472 / npe, 2);
        // double DCR = 1.; // GHz
        double DCR = 0.; // GHz
        return pow(sqrt(2) * 0.034 * 6000 / npe * pow(DCR / 30, 0.41), 2);
    }

    float sigma2_stochastic(const float Npe)
    {
        // return 4.293 / std::sqrt(Npe);
        return pow(sqrt(2) * 0.03 * pow(7000 / Npe, 0.7), 2);
    }

    float sigma2_electronics(const float G_Npe)
    {
        // return SigmaElectronicNoise2_ * ScintillatorDecayTime2_ / Npe / Npe;
        double p0 = 1.3e+9, p1 = -3.5, p2 = 10.9e-9, p3 = 14.7;
        double dIdT = 0;
        if (G_Npe <= p0)
        {
            dIdT = p2 * G_Npe + p1;
        }
        else
        {
            dIdT = p3 * log(G_Npe) + p2 * p0 - p3 * log(p0) + p1;
        }
        // G4cout << "dIdT: " << dIdT << G4endl;
        float sigma2 = pow(0.420 / dIdT, 2) + pow(0.0133, 2);
        return sigma2;
        // G4cout << "sigma_ele: " << sqrt(sigma2)*1000 << G4endl;
        // ele noise is per bar, multiply by sqrt(2) for sipm hit, then square
        // return 2 * sigma2;
    }
}

uint32_t map_bar_sipm_to_channelID(uint32_t bar_id, uint32_t sipm_id)
{
    switch (bar_id)
    {
    case 0:
        if (sipm_id == 0)
            return 4;
        else
            return 29;
        break;
    case 1:
        if (sipm_id == 0)
            return 1;
        else
            return 25;
        break;
    case 2:
        if (sipm_id == 0)
            return 0;
        else
            return 24;
        break;
    case 3:
        if (sipm_id == 0)
            return 3;
        else
            return 30;
        break;
    case 4:
        if (sipm_id == 0)
            return 2;
        else
            return 31;
        break;
    case 5:
        if (sipm_id == 0)
            return 6;
        else
            return 28;
        break;
    case 6:
        if (sipm_id == 0)
            return 7;
        else
            return 27;
        break;
    case 7:
        if (sipm_id == 0)
            return 9;
        else
            return 22;
        break;
    case 8:
        if (sipm_id == 0)
            return 5;
        else
            return 26;
        break;
    case 9:
        if (sipm_id == 0)
            return 11;
        else
            return 21;
        break;
    case 10:
        if (sipm_id == 0)
            return 8;
        else
            return 23;
        break;
    case 11:
        if (sipm_id == 0)
            return 12;
        else
            return 20;
        break;
    case 12:
        if (sipm_id == 0)
            return 10;
        else
            return 19;
        break;
    case 13:
        if (sipm_id == 0)
            return 14;
        else
            return 18;
        break;
    case 14:
        if (sipm_id == 0)
            return 15;
        else
            return 16;
        break;
    case 15:
        if (sipm_id == 0)
            return 13;
        else
            return 17;
        break;
    default:
        return 99; // error
        break;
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
    TofhirWord SipmHit::DigitizeCluster(const std::vector<SipmSingleHit> &cluster, double time0, PulseShape &pulseShape)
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

        // // should fake t2 from pulse shape!
        G4double t1 = cluster[0].GetTime() / ps;
        G4double t2 = cluster[cluster.size() - 1].GetTime() / ps;

        t1 += time0;
        t2 += time0;

        // std::array<float, 3> times =
        //     pulseShape.timeAtThr(Npe / noise::ReferencePulseNpe_, noise::TimeThreshold1_ * noise::Npe_to_V_, noise::TimeThreshold2_ * noise::Npe_to_V_);

        // G4cout << "Npe: " << Npe << " t1: " << t1 << " t2: " << t2 << " thr1: " << times[0] << " thr2: " << times[1] << " max: " << times[2] << G4endl;

        // t1 += times[0] * 1000;
        // t2 += times[1] * 1000;

        G4double gain = 9.389e+5; // SiPM gain
        G4double p0 = 18.49, p1 = 1.9e+6, p2 = -0.663;
        t1 += (p0 + p1 * pow(gain * Npe, p2)) * 1000; // time walk correction

        // float sigma_photostat = noise::sigma_stochastic(Npe) * 1000; // ns to ps
        // t1 += G4RandGauss::shoot(0., sigma_photostat);

        // float sigma2_tot_thr1 = noise::SPTR2_ / noise::TimeThreshold1_ ;
        // G4cout << "Unc. on time other1 " << sqrt(sigma2_tot_thr1)*1000 << G4endl;

        // sigma2_tot_thr1 += noise::sigma2_electronics(gain * Npe); //+ noise::SigmaClock2_;

        // G4cout << "Unc. on time other2 " << sqrt(sigma2_tot_thr1)*1000 << G4endl;

        // float sigma_other = noise::SPTR2_ / noise::TimeThreshold1_ + noise::sigma2_electronics(gain * Npe);

        double sigma_photostat2 = noise::sigma2_stochastic(Npe);
        double sigma_dcr = noise::sigma2_DCR(Npe);
        double sigma_elec = noise::sigma2_electronics(gain * Npe);
        double sigma_clock = noise::SigmaClock2_;

        double sigma_other = sigma_photostat2 + sigma_dcr + sigma_elec + sigma_clock;

        // float sigma2_tot_thr2 = noise::SPTR2_ / noise::TimeThreshold2_ + noise::sigma2_DCR(Npe) + noise::sigma2_electronics(Npe) + noise::SigmaClock2_;

        sigma_other = sqrt(sigma_other) * 1000; // ns to ps
        // sigma2_tot_thr2 = sigma2_tot_thr2 * 1000 * 1000; // ns to ps

        // --- Smear the arrival times using the correlated uncertainties:
        // G4cout << "Npe, sigma photostat, sigma other " << Npe << ", " << sigma_photostat << ", " << sigma_other << G4endl;

        // t1 += G4RandGauss::shoot(0., 30);
        t1 += G4RandGauss::shoot(0., sigma_other);

        // t1 += G4RandGauss::shoot(0., 25.0);

        // float smearing_thr1_uncorr = G4RandGauss::shoot(0., 45.0);
        // float smearing_thr2_uncorr = G4RandGauss::shoot(0., sqrt(sigma2_tot_thr2));

        // t1 += smearing_thr1_uncorr;
        // t2 += smearing_thr2_uncorr;

        // Clock jitter between RUs
        //  smearing_thr1_uncorr = G4RandGauss::shoot(fRU_id*1000., 100.);
        //  t1 += smearing_thr1_uncorr;

        const G4double clock = 6250;

        // Sort the cluster just in case (may already be sorted)

        uint32_t t1_coarse = 0, t2_coarse = 0, t1_fine = 0, t2_fine = 0, q_fine = 0;

        // // fake t1 coarse and tfine
        // t1_coarse = t1 / clock;
        // t1_fine = 1024 * (t1 - t1_coarse * clock) / clock;

        // proper t1 coarse and tfine
        G4double t1_clock_fraction_since_rise = fmod(t1, clock) / clock;

        if (t1_clock_fraction_since_rise >= 0.5)
        {
            t1_coarse = ceil((t1 + clock) / clock);
        }
        else
        {
            t1_coarse = ceil(t1 / clock);
        }

        t1_fine = 560 * ((double)t1_coarse * clock - t1) / clock - 48;

        // t1_fine = 1023 * ((double)t1_coarse * clock - t1) / clock - 511;

        // G4cout << t1_coarse * clock - t1 << " " << t1 << " " << t1_coarse * clock << " " << t1_fine << G4endl;
        // G4cout << "t1_fine: " << t1_fine << " " << t1 << " " << t1_coarse << G4endl;

        t2_coarse = t2 / clock;
        t2_fine = 1024 * (t2 - t2_coarse * clock) / clock;

        // should use chebyshev coefficients for the conversion?
        // double energy = std::min(Npe * noise::Npe_to_pC / noise::adcLSB_MIP, noise::adcBitSaturation - 1.);

        // q_fine = energy * 5;
        // q_fine = energy * 0.0348 - 22.5;

        double mean_energy = -22.5 + 0.0348 * Npe;
        double sigma_rel = 51. * pow(Npe, -0.88);

        double energy = G4RandGauss::shoot(mean_energy, sigma_rel * mean_energy);
        q_fine = (int)std::max(std::min(energy, 1023.0), 0.);

        // if (q_fine < 20)
        //     return res;

        // if (q_fine > 1023)
        //     q_fine = 1023;

        // should add the pedestal
        // q_fine += 70 * qcoarse;

        // Hardware constraints (simulate bit size wraparound)
        t1_coarse = t1_coarse % 32768;
        // t1_fine = t1_fine % 1024;
        t2_coarse = t2_coarse % 1024;
        t2_fine = t2_fine % 1024;
        // q_fine = q_fine % 1024;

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
        // res.channelID = static_cast<uint32_t>(fBar_id) * 2 + fSipm_id;
        res.channelID = map_bar_sipm_to_channelID(fBar_id, fSipm_id);
        res.pv = cluster[0].GetPV();

        return res;
    }

    std::vector<TofhirWord> SipmHit::Digitise(double time0, PulseShape &pulseShape)
    {
        std::vector<TofhirWord> all_digits;

        const bool deadTime = true; // Set to true to stop digitization after the first cluster
        // const bool deadTime = false; // Set to true to stop digitization after the first cluster

        // const double clusterTimeWindow = 100 * ps; // 500 ps or 1 ns depending on realism
        const double clusterTimeWindow = 1000 * ps; // 500 ps or 1 ns depending on realism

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
                TofhirWord digitized = DigitizeCluster(current_cluster, time0, pulseShape);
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
            TofhirWord digitized = DigitizeCluster(current_cluster, time0, pulseShape);
            if (digitized.isValid)
            {
                all_digits.push_back(digitized);
            }
        }
        return all_digits;
    }
} // namespace B2
