#ifndef MYTRACKINGACTION_HH
#define MYTRACKINGACTION_HH

#include "G4UserTrackingAction.hh"
#include "globals.hh"
#include "G4ThreeVector.hh"
#include <map>

struct TrackInfo
{
    G4ThreeVector vertexPosition;
    G4double vertexTime;
    G4int parentID;
};

extern G4ThreadLocal std::map<G4int, TrackInfo>* trackInfoMap;

namespace B1
{
    class TrackingAction : public G4UserTrackingAction
    {
    public:
        TrackingAction();
        virtual ~TrackingAction() = default;

        virtual void PreUserTrackingAction(const G4Track *track) override;
    };
}

#endif