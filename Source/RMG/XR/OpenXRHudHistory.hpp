#pragma once
namespace rmgxr::hud_history {
// Session-boundary invalidation is metadata only; app-owned storage and the
// runtime's image ownership are handled by their existing lifecycle paths.
template<class Mirror>
inline void InvalidateSession(bool& pair,bool& valid,bool& only,bool& menu,Mirror& mirror){
 pair=valid=only=menu=false;
 mirror.Invalidate();
}
inline bool CanSubmit(bool allowLayer,bool fatal,bool shouldRender,bool valid,
                      bool fresh,bool acquired,bool heldWorld,bool lastOnly){
 const bool hudOnlyHold=!fresh&&!acquired&&valid&&lastOnly;
 return allowLayer&&!fatal&&shouldRender&&valid&&(fresh||(!acquired&&heldWorld)||hudOnlyHold);
}
}
