// $Id: DetectorConstruction.cc 94 2010-01-26 13:18:30Z adotti $
/**
 * @file
 * @brief Implements mandatory user class DetectorConstruction.
 */

#include "DetectorConstruction.hh"
#include "SipmSD.hh"
// #include "DetectorMessenger.hh"
#include "G4Element.hh"
#include "G4Material.hh"
#include "G4Box.hh"
#include "G4Tubs.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4PVReplica.hh"

#include "G4GeometryTolerance.hh"
#include "G4GeometryManager.hh"
#include "G4NistManager.hh"

#include "G4VisAttributes.hh"
#include "G4Colour.hh"

// #include "MyField.hh"

#include "G4SDManager.hh"

#define CERBERO_SOPRA

namespace B1
{

    DetectorConstruction::DetectorConstruction()
        : G4VUserDetectorConstruction()
    {
        // fieldInitialized=false;
        //--------- Material definition ---------
        DefineMaterials();
    }

    DetectorConstruction::~DetectorConstruction()
    {
    }

    void DetectorConstruction::DefineMaterials()
    {
        // Get Materials from NIST database
        G4NistManager *man = G4NistManager::Instance();
        man->SetVerbose(0);

        // define NIST materials
        // Scintillator
        // (PolyVinylToluene, C_9H_10)

        G4bool isotopes = false;
        G4Element *O = man->FindOrBuildElement("O", isotopes);
        G4Element *Lu = man->FindOrBuildElement("Lu", isotopes);
        G4Element *Ce = man->FindOrBuildElement("Ce", isotopes);
        G4Element *Si = man->FindOrBuildElement("Si", isotopes);
        G4Element *Y = man->FindOrBuildElement("Y", isotopes);
        G4Element *C = man->FindOrBuildElement("C", isotopes);
        G4Element *H = man->FindOrBuildElement("H", isotopes);
        G4Element *Br = man->FindOrBuildElement("Br", isotopes);

        /*
       <CompositeMaterial name="FR4" density="1.85*g/cm3" symbol=" " method="mixture by weight">
          <MaterialFraction fraction="0.18077359">
      <rMaterial name="materials:Silicon"/>
          </MaterialFraction>
          <MaterialFraction fraction="0.4056325">
      <rMaterial name="materials:Oxygen"/>
          </MaterialFraction>
          <MaterialFraction fraction="0.27804208">
      <rMaterial name="materials:Carbon"/>
          </MaterialFraction>
          <MaterialFraction fraction="0.068442752">
      <rMaterial name="materials:Hydrogen"/>
          </MaterialFraction>
          <MaterialFraction fraction="0.067109079">
      <rMaterial name="materials:Bromine"/>
          </MaterialFraction>
        </CompositeMaterial>
        */
        FR4 = new G4Material("FR4", 1.85 * g / cm3, 5);
        FR4->AddElement(Si, 0.18077359 * 100 * perCent);
        FR4->AddElement(O, 0.4056325 * 100 * perCent);
        FR4->AddElement(C, 0.27804208 * 100 * perCent);
        FR4->AddElement(H, 0.068442752 * 100 * perCent);
        FR4->AddElement(Br, 0.067109079 * 100 * perCent);

        /*
        <CompositeMaterial name="LYSO-Ce" density="7.125*g/cm3" symbol=" " method="mixture by weight">
          <MaterialFraction fraction="0.71813">
      <rMaterial name="materials:Lutetium"/>
          </MaterialFraction>
          <MaterialFraction fraction="0.03613">
      <rMaterial name="materials:Yttrium"/>
          </MaterialFraction>
          <MaterialFraction fraction="0.06338">
      <rMaterial name="materials:Silicon"/>
          </MaterialFraction>
          <MaterialFraction fraction="0.18046">
      <rMaterial name="materials:Oxygen"/>
          </MaterialFraction>
          <MaterialFraction fraction="0.0019">
      <rMaterial name="materials:Cerium"/>
          </MaterialFraction>
        </CompositeMaterial>
        */

        LYSOCe = new G4Material("LYSO:Ce", 7.125 * g / cm3, 5);
        LYSOCe->AddElement(Lu, 0.71813 * 100 * perCent);
        LYSOCe->AddElement(Y, 0.03613 * 100 * perCent);
        LYSOCe->AddElement(Si, 0.06338 * 100 * perCent);
        LYSOCe->AddElement(O, 0.18046 * 100 * perCent);
        LYSOCe->AddElement(Ce, 0.0019 * 100 * perCent);

        air = man->FindOrBuildMaterial("G4_AIR");
    }

    G4VPhysicalVolume *DetectorConstruction::Construct()
    {
        // This function is called by G4 when the detector has to be created
        //--------- Definitions of Solids, Logical Volumes, Physical Volumes ---------

        //------------------------------
        // World
        //------------------------------

        G4double halfWorldLength = 12 * m;

        G4GeometryManager::GetInstance()->SetWorldMaximumExtent(2. * halfWorldLength);
        G4cout << "Computed tolerance = "
               << G4GeometryTolerance::GetInstance()->GetSurfaceTolerance() / mm
               << " mm" << G4endl;

        G4Box *solidWorld = new G4Box("world", halfWorldLength, halfWorldLength, halfWorldLength);
        logicWorld = new G4LogicalVolume(solidWorld, air, "World", 0, 0, 0);

        //  Must place the World Physical volume unrotated at (0,0,0).
        //
        physiWorld = new G4PVPlacement(0,               // no rotation
                                       G4ThreeVector(), // at (0,0,0)
                                       logicWorld,      // its logical volume
                                       "World",         // its name
                                       0,               // its mother  volume
                                       false,           // no boolean operations
                                       0);              // copy number

        // ConstructRUTB();
        ConstructRUPhi();

        //--------- Visualization attributes -------------------------------

        G4Color
            green(0.0, 1.0, 0.0),
            blue(0.0, 0.0, 1.0),
            brown(0.4, 0.4, 0.1),
            white(1.0, 1.0, 1.0);

        logicWorld->SetVisAttributes(new G4VisAttributes(white));
        logicWorld->SetVisAttributes(G4VisAttributes::GetInvisible());

        // always return the physical World
        //
        // fScoringVolume = sipm_logical;
        fScoringVolume = lyso_logical;

        return physiWorld;
    }

    void DetectorConstruction::ConstructRUTB()
    {

        auto vis_wireframe = new G4VisAttributes();
        vis_wireframe->SetForceWireframe(true);

        // <Numeric name="StartAngle" value="9.4736842*deg"/>
        // <Numeric name="RangeAngle" value="161.05263*deg"/>
        // <Numeric name="RadiusIn" value="1160.25*mm"/>
        // <Numeric name="RadiusOut" value="1160.25*mm"/>
        // <Numeric name="ZPosition" value="1240.41*mm"/>

        // G4double startAngle = 9.4736842 * deg;
        // G4double rangeAngle = 161.05263 * deg;
        // for (auto i = 0; i < 36; i++){

        //   G4RotationMatrix *rot_tray= new G4RotationMatrix();
        //   rot_tray->rotateZ(startAngle + rangeAngle * i);
        // }

        G4double ru_dx = 92.0 * mm;
        G4double ru_dy = 10.25 * mm;
        G4double ru_dz = 206.65 * mm;

        G4VSolid *ru_box = new G4Box("ru_box",
                                     ru_dx,  // halfX
                                     ru_dy,  // halfY
                                     ru_dz); // halfZ

        G4LogicalVolume *ru_logical = new G4LogicalVolume(ru_box, // its solid
                                                          air,    // its material
                                                          "ru_logical");

        ru_logical->SetVisAttributes(vis_wireframe);

        {
            G4ThreeVector pos(
                0 * mm,
                0 * mm,
                0 * mm);

            G4RotationMatrix *rot_ru = new G4RotationMatrix();
            rot_ru->rotateX(180. * deg);
            new G4PVPlacement(rot_ru, // no rotation
                              pos,
                              ru_logical,    // its logical volume
                              "ru_physical", // its name
                              logicWorld,    // its mother  volume
                              false,         // no boolean operation
                              0,
                              true); // copy number
        }
        {
            G4ThreeVector pos(
                0 * mm,
                -30 * mm,
                0 * mm);

            G4RotationMatrix *rot_ru = new G4RotationMatrix();
            rot_ru->rotateX(180. * deg);
            rot_ru->rotateY(90. * deg);
            new G4PVPlacement(rot_ru, // no rotation
                              pos,
                              ru_logical,    // its logical volume
                              "ru_physical", // its name
                              logicWorld,    // its mother  volume
                              false,         // no boolean operation
                              1,
                              true); // copy number
        }

        G4double lyso_dx = 27.35 * mm;
        G4double lyso_dy = 1.56 * mm;
        G4double lyso_dz = 1.875 * mm;

        G4double sipm_dx = 0.6 * mm;
        G4double sipm_dy = lyso_dy;
        G4double sipm_dz = lyso_dz;

        G4double bar_dx = lyso_dx + sipm_dx * 2;
        G4double bar_dy = 1.56 * mm;
        G4double bar_dz = 1.875 * mm;

        G4double sm_dx = bar_dx;
        G4double sm_dy = 25.6 * mm;
        G4double sm_dz = 1.885 * mm;

        G4VSolid *sm_box = new G4Box("sm_box",
                                     sm_dx,  // halfX
                                     sm_dy,  // halfY
                                     sm_dz); // halfZ

        G4LogicalVolume *sm_logical;

        sm_logical = new G4LogicalVolume(sm_box, // its solid
                                         air,    // its material
                                         "sm_logical");
        sm_logical->SetVisAttributes(vis_wireframe);

        // G4ThreeVector pos_sm(
        //     0, 0, 0);

        // G4RotationMatrix *rot = new G4RotationMatrix();
        // rot->rotateX(90. * deg);

        // sm_physical = new G4PVPlacement(rot, // no rotation
        //                                 pos_sm,
        //                                 sm_logical,    // its logical volume
        //                                 "sm_physical", // its name
        //                                 // ru_logical,    // its mother  volume
        //                                 logicWorld, // its mother  volume
        //                                 false,      // no boolean operation
        //                                 1,
        //                                 true); // copy number

        // G4ThreeVector pos_sm2(
        //     61.0, 0, 0);

        // sm_physical = new G4PVPlacement(rot, // no rotation
        //                                 pos_sm2,
        //                                 sm_logical,    // its logical volume
        //                                 "sm_physical", // its name
        //                                 // ru_logical,    // its mother  volume
        //                                 logicWorld, // its mother  volume
        //                                 false,      // no boolean operation
        //                                 2,
        //                                 true); // copy number

        double sm_x_position[] = {
            -61.0, 0.0, 61.0,
            -61.0, 0.0, 61.0,
            -61.0, 0.0, 61.0,
            -61.0, 0.0, 61.0,
            -61.0, 0.0, 61.0,
            -61.0, 0.0, 61.0,
            -61.0, 0.0, 61.0,
            -61.0, 0.0, 61.0};

        double sm_y_position[] = {
            4.225, 4.225, 4.225,
            4.225, 4.225, 4.225,
            4.225, 4.225, 4.225,
            4.225, 4.225, 4.225,
            4.225, 4.225, 4.225,
            4.225, 4.225, 4.225,
            4.225, 4.225, 4.225,
            4.225, 4.225, 4.225};

        double sm_z_position[] = {
            -180.6, -180.6, -180.6,
            -129.0, -129.0, -129.0,
            -77.4, -77.4, -77.4,
            -25.8, -25.8, -25.8,
            25.8, 25.8, 25.8,
            77.4, 77.4, 77.4,
            129.0, 129.0, 129.0,
            180.6, 180.6, 180.6};

        for (auto i_sm = 0; i_sm < 24; i_sm++)
        {
            G4ThreeVector pos(
                sm_x_position[i_sm] * mm,
                sm_y_position[i_sm] * mm,
                sm_z_position[i_sm] * mm);
            G4RotationMatrix *rot = new G4RotationMatrix();
            rot->rotateX(90. * deg);

            sm_physical = new G4PVPlacement(rot, // no rotation
                                            pos,
                                            sm_logical,    // its logical volume
                                            "sm_physical", // its name
                                            ru_logical,    // its mother  volume
                                            // logicWorld, // its mother  volume
                                            false, // no boolean operation
                                            i_sm,
                                            true); // copy number
        }

        G4VSolid *bar_box = new G4Box("bar_box",
                                      bar_dx,  // halfX
                                      bar_dy,  // halfY
                                      bar_dz); // halfZ

        G4LogicalVolume *bar_logical = new G4LogicalVolume(bar_box, // its solid
                                                           air,     // its material
                                                           "bar_logical");

        bar_logical->SetVisAttributes(vis_wireframe);

        for (auto i_bar = 0; i_bar < 16; i_bar++)
        {

            G4double y_pos = -24.0 * mm + i_bar * 3.2 * mm;
            G4ThreeVector pos(
                0,
                y_pos,
                0);

            new G4PVPlacement(0, // no rotation
                              pos,
                              bar_logical,    // its logical volume
                              "bar_physical", // its name
                              // sm_logical,      // its mother  volume
                              sm_logical, // its mother  volume
                              false,      // no boolean operation
                              i_bar,
                              true); // copy number
        }

        G4VSolid *lyso_box = new G4Box("lyso_box",
                                       lyso_dx,  // halfX
                                       lyso_dy,  // halfY
                                       lyso_dz); // halfZ

        lyso_logical = new G4LogicalVolume(lyso_box, // its solid
                                           LYSOCe,   // its material
                                           "lyso_logical");

        G4Colour color(0, 0, 1);
        // lyso_logical->SetVisAttributes(new G4VisAttributes(color));
        lyso_logical->SetVisAttributes(vis_wireframe);

        G4ThreeVector pos_lyso(
            0,
            0,
            0);

        lyso_physical = new G4PVPlacement(0, // no rotation
                                          pos_lyso,
                                          lyso_logical,    // its logical volume
                                          "lyso_physical", // its name
                                          // sm_logical,      // its mother  volume
                                          // logicWorld,  // its mother  volume
                                          bar_logical, // its mother  volume
                                          false,       // no boolean operation
                                          0,
                                          true); // copy number

        G4VSolid *sipm_box = new G4Box("sipm_box",
                                       sipm_dx,  // halfX
                                       sipm_dy,  // halfY
                                       sipm_dz); // halfZ

        sipm_logical = new G4LogicalVolume(sipm_box, // its solid
                                           FR4,      // its material
                                           "sipm_logical");
        G4ThreeVector pos_sipm_bottom(
            -lyso_dx - sipm_dx,
            0,
            0);

        new G4PVPlacement(0, // no rotation
                          pos_sipm_bottom,
                          sipm_logical,    // its logical volume
                          "sipm_physical", // its name
                          bar_logical,     // its mother  volume
                          false,           // no boolean operation
                          0,
                          true); // copy number

        G4ThreeVector pos_sipm_top(
            +lyso_dx + sipm_dx,
            0,
            0);

        new G4PVPlacement(0, // no rotation
                          pos_sipm_top,
                          sipm_logical,    // its logical volume
                          "sipm_physical", // its name
                          bar_logical,     // its mother  volume
                          false,           // no boolean operation
                          1,
                          true); // copy number

        // // FE

        // G4double fe_dx = 26.0 * mm;
        // G4double fe_dy = 0.8 * mm;
        // G4double fe_dz = 206.45 * mm;
        // G4VSolid *fe_box = new G4Box("fe_box",
        //                              fe_dx,  // halfX
        //                              fe_dy,  // halfY
        //                              fe_dz); // halfZ

        // G4LogicalVolume *fe_logical = new G4LogicalVolume(fe_box, // its solid
        //                                                   FR4,    // its material
        //                                                   "fe_logical");
        // G4Colour color2(0, 0.5, 0);
        // fe_logical->SetVisAttributes(new G4VisAttributes(color2));

        // for (auto i_row = 0; i_row < 3; i_row++)
        // {

        //   G4double x_pos = -61 * mm + 61 * mm * i_row;
        //   G4ThreeVector pos(
        //       x_pos,
        //       -0.25 * mm,
        //       0);

        //   // G4RotationMatrix *rotationMatrix = new G4RotationMatrix();
        //   // rotationMatrix->rotateY(90. * deg);

        //   G4VPhysicalVolume *fe_physical = new G4PVPlacement(0, // no rotation
        //                                                      pos,
        //                                                      fe_logical,    // its logical volume
        //                                                      "fe_physical", // its name
        //                                                      ru_logical,    // its mother  volume
        //                                                      false,         // no boolean operation
        //                                                      i_row,
        //                                                      true); // copy number
        // }
        // // CC

        // G4double cc_dx = 75.0 * mm;
        // G4double cc_dy = 0.808 * mm;
        // G4double cc_dz = 140.0 * mm;
        // G4VSolid *cc_box = new G4Box("fe_box",
        //                              cc_dx,  // halfX
        //                              cc_dy,  // halfY
        //                              cc_dz); // halfZ

        // G4LogicalVolume *cc_logical = new G4LogicalVolume(cc_box, // its solid
        //                                                   FR4,    // its material
        //                                                   "cc_logical");
        // cc_logical->SetVisAttributes(new G4VisAttributes(color2));

        // G4ThreeVector pos_cc(
        //     0,
        //     -8.9584058 * mm,
        //     0);

        // // G4RotationMatrix *rotationMatrix = new G4RotationMatrix();
        // // rotationMatrix->rotateY(90. * deg);

        // G4VPhysicalVolume *cc_physical = new G4PVPlacement(0, // no rotation
        //                                                    pos_cc,
        //                                                    cc_logical,    // its logical volume
        //                                                    "cc_physical", // its name
        //                                                    ru_logical,    // its mother  volume
        //                                                    false,         // no boolean operation
        //                                                    1,
        //                                                    true); // copy number
    }

    void DetectorConstruction::ConstructRUPhi()
    {

        auto vis_wireframe = new G4VisAttributes();
        vis_wireframe->SetForceWireframe(true);

        //     <Box name="TrayZpos" dx="92.01*mm" dy="10.26*mm" dz="1240.41*mm"/>

        // <Numeric name="StartAngle" value="9.4736842*deg"/>
        // <Numeric name="RangeAngle" value="161.05263*deg"/>
        // <Numeric name="RadiusIn" value="1160.25*mm"/>
        // <Numeric name="RadiusOut" value="1160.25*mm"/>
        // <Numeric name="ZPosition" value="1240.41*mm"/>

        G4int nTray = 18;
        G4double startAngle = 9.4736842 * deg;
        G4double rangeAngle = 161.05263 * deg;
        rangeAngle /= (nTray);

        G4double tray_dx = 92.01 * mm;
        G4double tray_dy = 10.26 * mm;
        G4double tray_dz = 1240.41 * mm;

        G4VSolid *tray_box = new G4Box("tray_box",
                                       tray_dx,  // halfX
                                       tray_dy,  // halfY
                                       tray_dz); // halfZ

        G4LogicalVolume *tray_logical = new G4LogicalVolume(tray_box, // its solid
                                                            air,      // its material
                                                            "tray_logical");
        tray_logical->SetVisAttributes(vis_wireframe);

        {
            for (auto i = 0; i < nTray; i++)
            {
                G4double angle = startAngle + rangeAngle * i;
                G4cout << "i = " << i << " angle " << angle / deg << G4endl;
                G4double radius = 1160.25 * mm;
                G4ThreeVector pos(
                    radius * cos(angle),
                    radius * sin(angle),
                    0 * mm);

                G4RotationMatrix *rot_tray = new G4RotationMatrix();
                // rot_tray->rotateZ(angle + 90. * deg);
                rot_tray->rotateZ(-angle + 90. * deg);
                new G4PVPlacement(rot_tray, // no rotation
                                  pos,
                                  tray_logical,    // its logical volume
                                  "tray_physical", // its name
                                  logicWorld,      // its mother  volume
                                  false,           // no boolean operation
                                  i,
                                  true); // copy number
            }
        }

        {
            // <Numeric name="StartAngle" value="189.47400*deg"/>
            G4double startAngle = 189.47400 * deg;
            for (auto i = 0; i < nTray; i++)
            {
                G4double angle = startAngle + rangeAngle * i;
                G4cout << "i = " << i << " angle " << angle / deg << G4endl;
                G4double radius = 1160.25 * mm;
                G4ThreeVector pos(
                    radius * cos(angle),
                    radius * sin(angle),
                    0 * mm);

                G4RotationMatrix *rot_tray = new G4RotationMatrix();
                // rot_tray->rotateZ(angle + 90. * deg);
                rot_tray->rotateZ(-angle - 90. * deg);
                new G4PVPlacement(rot_tray, // no rotation
                                  pos,
                                  tray_logical,    // its logical volume
                                  "tray_physical", // its name
                                  logicWorld,      // its mother  volume
                                  false,           // no boolean operation
                                  i+ nTray,
                                  true); // copy number
            }
        }

        G4double ru_dx = 92.0 * mm;
        G4double ru_dy = 10.25 * mm;
        G4double ru_dz = 206.65 * mm;

        G4VSolid *ru_box = new G4Box("ru_box",
                                     ru_dx,  // halfX
                                     ru_dy,  // halfY
                                     ru_dz); // halfZ

        G4LogicalVolume *ru_logical = new G4LogicalVolume(ru_box, // its solid
                                                          air,    // its material
                                                          "ru_logical");

        ru_logical->SetVisAttributes(vis_wireframe);

        {
            G4ThreeVector pos(
                0 * mm,
                0 * mm,
                0 * mm);

            G4RotationMatrix *rot_ru = new G4RotationMatrix();
            rot_ru->rotateX(180. * deg);
            new G4PVPlacement(rot_ru, // no rotation
                              pos,
                              ru_logical,    // its logical volume
                              "ru_physical", // its name
                              tray_logical,  // its mother  volume
                              false,         // no boolean operation
                              0,
                              true); // copy number
        }

        G4double lyso_dx = 27.35 * mm;
        G4double lyso_dy = 1.56 * mm;
        G4double lyso_dz = 1.875 * mm;

        G4double sipm_dx = 0.6 * mm;
        G4double sipm_dy = lyso_dy;
        G4double sipm_dz = lyso_dz;

        G4double bar_dx = lyso_dx + sipm_dx * 2;
        G4double bar_dy = 1.56 * mm;
        G4double bar_dz = 1.875 * mm;

        G4double sm_dx = bar_dx;
        G4double sm_dy = 25.6 * mm;
        G4double sm_dz = 1.885 * mm;

        G4VSolid *sm_box = new G4Box("sm_box",
                                     sm_dx,  // halfX
                                     sm_dy,  // halfY
                                     sm_dz); // halfZ

        G4LogicalVolume *sm_logical;

        sm_logical = new G4LogicalVolume(sm_box, // its solid
                                         air,    // its material
                                         "sm_logical");
        sm_logical->SetVisAttributes(vis_wireframe);

        // G4ThreeVector pos_sm(
        //     0, 0, 0);

        // G4RotationMatrix *rot = new G4RotationMatrix();
        // rot->rotateX(90. * deg);

        // sm_physical = new G4PVPlacement(rot, // no rotation
        //                                 pos_sm,
        //                                 sm_logical,    // its logical volume
        //                                 "sm_physical", // its name
        //                                 // ru_logical,    // its mother  volume
        //                                 logicWorld, // its mother  volume
        //                                 false,      // no boolean operation
        //                                 1,
        //                                 true); // copy number

        // G4ThreeVector pos_sm2(
        //     61.0, 0, 0);

        // sm_physical = new G4PVPlacement(rot, // no rotation
        //                                 pos_sm2,
        //                                 sm_logical,    // its logical volume
        //                                 "sm_physical", // its name
        //                                 // ru_logical,    // its mother  volume
        //                                 logicWorld, // its mother  volume
        //                                 false,      // no boolean operation
        //                                 2,
        //                                 true); // copy number

        double sm_x_position[] = {
            -61.0, 0.0, 61.0,
            -61.0, 0.0, 61.0,
            -61.0, 0.0, 61.0,
            -61.0, 0.0, 61.0,
            -61.0, 0.0, 61.0,
            -61.0, 0.0, 61.0,
            -61.0, 0.0, 61.0,
            -61.0, 0.0, 61.0};

        double sm_y_position[] = {
            4.225, 4.225, 4.225,
            4.225, 4.225, 4.225,
            4.225, 4.225, 4.225,
            4.225, 4.225, 4.225,
            4.225, 4.225, 4.225,
            4.225, 4.225, 4.225,
            4.225, 4.225, 4.225,
            4.225, 4.225, 4.225};

        double sm_z_position[] = {
            -180.6, -180.6, -180.6,
            -129.0, -129.0, -129.0,
            -77.4, -77.4, -77.4,
            -25.8, -25.8, -25.8,
            25.8, 25.8, 25.8,
            77.4, 77.4, 77.4,
            129.0, 129.0, 129.0,
            180.6, 180.6, 180.6};

        for (auto i_sm = 0; i_sm < 24; i_sm++)
        {
            G4ThreeVector pos(
                sm_x_position[i_sm] * mm,
                sm_y_position[i_sm] * mm,
                sm_z_position[i_sm] * mm);
            G4RotationMatrix *rot = new G4RotationMatrix();
            rot->rotateX(90. * deg);

            sm_physical = new G4PVPlacement(rot, // no rotation
                                            pos,
                                            sm_logical,    // its logical volume
                                            "sm_physical", // its name
                                            ru_logical,    // its mother  volume
                                            // logicWorld, // its mother  volume
                                            false, // no boolean operation
                                            i_sm,
                                            true); // copy number
        }

        G4VSolid *bar_box = new G4Box("bar_box",
                                      bar_dx,  // halfX
                                      bar_dy,  // halfY
                                      bar_dz); // halfZ

        G4LogicalVolume *bar_logical = new G4LogicalVolume(bar_box, // its solid
                                                           air,     // its material
                                                           "bar_logical");

        bar_logical->SetVisAttributes(vis_wireframe);

        for (auto i_bar = 0; i_bar < 16; i_bar++)
        {

            G4double y_pos = -24.0 * mm + i_bar * 3.2 * mm;
            G4ThreeVector pos(
                0,
                y_pos,
                0);

            new G4PVPlacement(0, // no rotation
                              pos,
                              bar_logical,    // its logical volume
                              "bar_physical", // its name
                              // sm_logical,      // its mother  volume
                              sm_logical, // its mother  volume
                              false,      // no boolean operation
                              i_bar,
                              true); // copy number
        }

        G4VSolid *lyso_box = new G4Box("lyso_box",
                                       lyso_dx,  // halfX
                                       lyso_dy,  // halfY
                                       lyso_dz); // halfZ

        lyso_logical = new G4LogicalVolume(lyso_box, // its solid
                                           LYSOCe,   // its material
                                           "lyso_logical");

        G4Colour color(0, 0, 1);
        // lyso_logical->SetVisAttributes(new G4VisAttributes(color));
        lyso_logical->SetVisAttributes(vis_wireframe);

        G4ThreeVector pos_lyso(
            0,
            0,
            0);

        lyso_physical = new G4PVPlacement(0, // no rotation
                                          pos_lyso,
                                          lyso_logical,    // its logical volume
                                          "lyso_physical", // its name
                                          // sm_logical,      // its mother  volume
                                          // logicWorld,  // its mother  volume
                                          bar_logical, // its mother  volume
                                          false,       // no boolean operation
                                          0,
                                          true); // copy number

        G4VSolid *sipm_box = new G4Box("sipm_box",
                                       sipm_dx,  // halfX
                                       sipm_dy,  // halfY
                                       sipm_dz); // halfZ

        sipm_logical = new G4LogicalVolume(sipm_box, // its solid
                                           FR4,      // its material
                                           "sipm_logical");
        G4ThreeVector pos_sipm_bottom(
            -lyso_dx - sipm_dx,
            0,
            0);

        new G4PVPlacement(0, // no rotation
                          pos_sipm_bottom,
                          sipm_logical,    // its logical volume
                          "sipm_physical", // its name
                          bar_logical,     // its mother  volume
                          false,           // no boolean operation
                          0,
                          true); // copy number

        G4ThreeVector pos_sipm_top(
            +lyso_dx + sipm_dx,
            0,
            0);

        new G4PVPlacement(0, // no rotation
                          pos_sipm_top,
                          sipm_logical,    // its logical volume
                          "sipm_physical", // its name
                          bar_logical,     // its mother  volume
                          false,           // no boolean operation
                          1,
                          true); // copy number

        // // FE

        // G4double fe_dx = 26.0 * mm;
        // G4double fe_dy = 0.8 * mm;
        // G4double fe_dz = 206.45 * mm;
        // G4VSolid *fe_box = new G4Box("fe_box",
        //                              fe_dx,  // halfX
        //                              fe_dy,  // halfY
        //                              fe_dz); // halfZ

        // G4LogicalVolume *fe_logical = new G4LogicalVolume(fe_box, // its solid
        //                                                   FR4,    // its material
        //                                                   "fe_logical");
        // G4Colour color2(0, 0.5, 0);
        // fe_logical->SetVisAttributes(new G4VisAttributes(color2));

        // for (auto i_row = 0; i_row < 3; i_row++)
        // {

        //   G4double x_pos = -61 * mm + 61 * mm * i_row;
        //   G4ThreeVector pos(
        //       x_pos,
        //       -0.25 * mm,
        //       0);

        //   // G4RotationMatrix *rotationMatrix = new G4RotationMatrix();
        //   // rotationMatrix->rotateY(90. * deg);

        //   G4VPhysicalVolume *fe_physical = new G4PVPlacement(0, // no rotation
        //                                                      pos,
        //                                                      fe_logical,    // its logical volume
        //                                                      "fe_physical", // its name
        //                                                      ru_logical,    // its mother  volume
        //                                                      false,         // no boolean operation
        //                                                      i_row,
        //                                                      true); // copy number
        // }
        // // CC

        // G4double cc_dx = 75.0 * mm;
        // G4double cc_dy = 0.808 * mm;
        // G4double cc_dz = 140.0 * mm;
        // G4VSolid *cc_box = new G4Box("fe_box",
        //                              cc_dx,  // halfX
        //                              cc_dy,  // halfY
        //                              cc_dz); // halfZ

        // G4LogicalVolume *cc_logical = new G4LogicalVolume(cc_box, // its solid
        //                                                   FR4,    // its material
        //                                                   "cc_logical");
        // cc_logical->SetVisAttributes(new G4VisAttributes(color2));

        // G4ThreeVector pos_cc(
        //     0,
        //     -8.9584058 * mm,
        //     0);

        // // G4RotationMatrix *rotationMatrix = new G4RotationMatrix();
        // // rotationMatrix->rotateY(90. * deg);

        // G4VPhysicalVolume *cc_physical = new G4PVPlacement(0, // no rotation
        //                                                    pos_cc,
        //                                                    cc_logical,    // its logical volume
        //                                                    "cc_physical", // its name
        //                                                    ru_logical,    // its mother  volume
        //                                                    false,         // no boolean operation
        //                                                    1,
        //                                                    true); // copy number
    }

    void DetectorConstruction::ConstructSDandField()
    {
        G4String sipmChamberSDname = "/SipmChamberSD";

        auto sipmSD = new SipmSD(sipmChamberSDname, "SipmHitsCollection");

        G4SDManager::GetSDMpointer()->AddNewDetector(sipmSD);
        // Setting trackerSD to all logical volumes with the same name
        // of "Chamber_LV".
        SetSensitiveDetector("lyso_logical", sipmSD, true);
    }
}