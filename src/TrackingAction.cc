#include "TrackingAction.hh"
#include "G4Track.hh"
#include "G4Threading.hh"

G4ThreadLocal std::map<G4int, TrackInfo> *trackInfoMap = nullptr; // define the global map

namespace B1
{
    TrackingAction::TrackingAction() {
        if (!trackInfoMap)
        {
            trackInfoMap = new std::map<G4int, TrackInfo>();
        }
    }

    void TrackingAction::PreUserTrackingAction(const G4Track *track)
    {
        G4int trackID = track->GetTrackID();
        G4ThreeVector vertexPos = track->GetVertexPosition();
        G4double vertexTime = track->GetGlobalTime() - track->GetLocalTime();
        G4int parentID = track->GetParentID();

        TrackInfo info;
        info.vertexPosition = vertexPos;
        info.vertexTime = vertexTime;
        info.parentID = parentID;

        (*trackInfoMap)[trackID] = info;
    }
}