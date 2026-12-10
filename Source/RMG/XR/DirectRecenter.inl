// Included inside Impl, after direct presentation state. All pose/GL changes
// occur on the render thread, with views located at predictedDisplayTime.
std::vector<XrTime> directOriginChanges;
std::uint64_t directRecenterSeen=g_recenterRequests.load(std::memory_order_relaxed);
void QueueDirectOriginChange(const XrEventDataReferenceSpaceChangePending&event){
    if(event.session!=session||event.referenceSpaceType!=XR_REFERENCE_SPACE_TYPE_LOCAL)return;
    directOriginChanges.push_back(event.changeTime);
    LogInfo("0.20A RECENTER queued LOCAL reference change at="+std::to_string(event.changeTime));
}
void ApplyDirectRecenter(){
    bool due=false;
    for(auto i=directOriginChanges.begin();i!=directOriginChanges.end();){
        if(directState.predictedDisplayTime>=*i){due=true;i=directOriginChanges.erase(i);}else ++i;
    }
    const auto requested=g_recenterRequests.load(std::memory_order_relaxed);
    if(requested!=directRecenterSeen){due=true;directRecenterSeen=requested;}
    if(!due)return;
    // Explicit recenter establishes the current gaze/position as game origin.
    // Do not transform a stale anchor into the new space or reuse old images.
    nativeAnchorValid=false;nativeAnchor={};
    directHudLastValid=false;directLastPairValid=false;directDesktopMirror.Invalidate();
    LogInfo("0.20A RECENTER applied at="+std::to_string(directState.predictedDisplayTime)+"; world and HUD anchors reset to current predicted head");
}
void ResetDirectRecenter(){
    directOriginChanges.clear();directRecenterSeen=g_recenterRequests.load(std::memory_order_relaxed);
}
