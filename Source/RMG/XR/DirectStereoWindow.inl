// Keep OpenXR's saved window setting separate from desktop SBS. A verified
// source-framing compatibility path can use the same renderer with SBS targets.
using SetWindowPresentation=int(*)(unsigned,float);
SetWindowPresentation directSetWindowPresentation=nullptr;
bool directStereoWindow=false;
bool standaloneSourceFraming=false;
float directStereoWindowDepth=2.f;
void SyncStereoWindowPresentation(){
 const bool nextWindow=standaloneSbs ? standaloneSourceFraming : g_liveStereoWindow.load()!=0;
 if(nextWindow!=directStereoWindow)directLastPairValid=false;
 directStereoWindow=nextWindow;
 directStereoWindowDepth=standaloneSbs ? g_liveSbsDepth.load() : g_liveStereoWindowDepth.load();
 if(directSetWindowPresentation)directSetWindowPresentation(directStereoWindow?1U:0U,directStereoWindowDepth);
}
void ResetStereoWindowPresentation(){
 if(directSetWindowPresentation)directSetWindowPresentation(0,2.f);
 directStereoWindow=false;directStereoWindowDepth=2.f;
}
