#pragma once
// Original RDP source rectangles from the partial high-resolution settings task.
// This task alone does NOT prove the earlier retained pixels were raster-only.
namespace resident_raster_fixture {
struct Row{float r[4];bool textured;};
inline constexpr Row updates[]={
 {{275.f,352.f,291.f,368.f},true},
 {{275.f,317.f,291.f,333.f},true},
 {{210.f,233.f,392.f,244.f},false},
 {{206.f,233.f,222.f,249.f},true},
 {{387.f,233.f,403.f,249.f},true},
 {{210.f,233.f,226.f,249.f},true},
 {{300.f,233.f,316.f,249.f},true},
 {{210.f,233.f,301.f,243.f},true},
 {{275.f,352.f,291.f,368.f},true},
 {{279.f,352.f,295.f,368.f},true},
 {{428.f,90.f,440.f,103.f},true},
 {{442.f,93.f,450.f,103.f},true},
 {{452.f,93.f,460.f,103.f},true},
 {{468.f,93.f,482.f,103.f},true},
 {{484.f,93.f,492.f,103.f},true},
 {{494.f,94.f,504.f,107.f},true},
 {{512.f,90.f,516.f,103.f},true},
 {{518.f,93.f,526.f,103.f},true},
 {{528.f,93.f,536.f,103.f},true},
 {{538.f,93.f,546.f,103.f},true},
 {{548.f,93.f,554.f,103.f},true},
 {{556.f,91.f,562.f,103.f},true},
 {{570.f,93.f,578.f,103.f},true},
 {{434.f,110.f,446.f,123.f},true},
 {{448.f,113.f,456.f,123.f},true},
 {{458.f,113.f,472.f,123.f},true},
 {{474.f,110.f,482.f,123.f},true},
 {{484.f,110.f,488.f,123.f},true},
 {{490.f,113.f,498.f,123.f},true},
 {{506.f,110.f,516.f,123.f},true},
 {{518.f,113.f,526.f,123.f},true},
 {{528.f,110.f,536.f,123.f},true},
 {{544.f,113.f,552.f,123.f},true},
 {{554.f,113.f,562.f,123.f},true},
 {{564.f,113.f,578.f,123.f},true},
};
}
