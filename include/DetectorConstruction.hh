// $Id: DetectorConstruction.hh 33 2010-01-14 17:08:18Z adotti $
#ifndef DetectorConstruction_h
#define DetectorConstruction_h 1

/**
 * @file
 * @brief Defines mandatory user class DetectorConstruction.
 */

#include "globals.hh"
#include "G4VUserDetectorConstruction.hh"
#include "G4ThreeVector.hh"
#include "G4SystemOfUnits.hh"
#include "G4MagneticField.hh"
#include "G4Threading.hh"
#include "tls.hh"

// #include "MyField.hh"
class G4LogicalVolume;
class G4VPhysicalVolume;
class G4Material;
class G4FieldManager;

// class DetectorMessenger;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

/*!
\brief This mandatory user class defines the geometry.

It is responsible for
 - Definition of material, and
 - Construction of geometry

\sa Construct()
 */

class G4FieldManager;

class G4MagneticField;
namespace B1
{
  class DetectorConstruction : public G4VUserDetectorConstruction
  {
  public:
    //! Constructor
    DetectorConstruction();
    //! Destructor
    ~DetectorConstruction();

  public:
    //! Construct geometry of the setup
    G4VPhysicalVolume *Construct() override;
    void ConstructSDandField() override;

    //! Update geometry
    // void UpdateGeometry();
    G4LogicalVolume *GetScoringVolume() const { return fScoringVolume; }

  private:
    static G4ThreadLocal G4MagneticField *fMagneticField;
    static G4ThreadLocal G4FieldManager *fFieldMgr;

    //! define needed materials
    void DefineMaterials();
    // void ConstructScintillator();
    void ConstructRUPhi();

    G4Material *air;

    G4Material *FR4;
    G4Material *LYSOCe;

    G4LogicalVolume *logicWorld;

    G4ThreeVector posMaterial;

    G4LogicalVolume *fScoringVolume;
    G4LogicalVolume *lyso_logical;
    G4LogicalVolume *sipm_logical;

    G4VPhysicalVolume *physiWorld;
    G4VPhysicalVolume *lyso_physical;
    G4VPhysicalVolume *sm_physical;
  };

  //....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

}
#endif