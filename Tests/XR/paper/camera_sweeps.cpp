// Used by ../test_camera_sweeps.py. Only the room identifiers come from
// the map catalog. All memory, motion, timing and camera samples are synthetic.
#include "RMGXRSceneCameraLock.h"
#include "RMGXRPaperRoomCamera.h"
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace rmgxr;
using camera::Matrix;
using camera_lock::Tracker;
using Room = paper_tabletop::RoomCamera;
using Point = std::array<float, 3>;

void check(bool ok, const char* what) {
    if (!ok) throw std::runtime_error(what);
}

void same(const Matrix& got, const Matrix& expected, const char* what) {
    for (unsigned i = 0; i < got.size(); ++i)
        check(std::abs(got[i] - expected[i]) < (i < 12 ? .0001f : .002f), what);
}

// Construct an independent look-at view with a chosen focus distance.
// Rotating the camera about the optical axis leaves its target fixed.
Matrix view(float heading, float pitch, float roll, Point target, float distance) {
    const float x = std::sin(heading), z = std::cos(heading);
    const float s = std::sin(pitch), c = std::cos(pitch);
    const Point right{z, 0, -x}, up{-s*x, c, -s*z}, back{c*x, s, c*z};
    Matrix m{};
    for (int i = 0; i < 3; ++i) {
        m[4*i] = std::cos(roll)*right[i] + std::sin(roll)*up[i];
        m[4*i+1] = std::cos(roll)*up[i] - std::sin(roll)*right[i];
        m[4*i+2] = back[i];
        for (int j = 0; j < 3; ++j) m[12+j] -= m[4*i+j]*target[i];
    }
    m[14] -= distance;
    m[15] = 1;
    return m;
}

// Feed consecutive entries through a single room state machine. This catches
// failures to release the old anchor, including changes to the entry ID alone.
struct Paper {
    std::vector<std::uint8_t> bytes = std::vector<std::uint8_t>(0x400000);
    paper_dialogue::Memory ram{bytes.data(), unsigned(bytes.size())};
    Room room;
    Tracker camera;

    void byte(unsigned address, int value) {
        bytes.at((address - 0x80000000u) ^ 3) = std::uint8_t(value);
    }
    void mode(int value) { byte(paper_dialogue::CurrentGameMode + 1, value); }
    void script(bool enabled) { byte(paper_dialogue::PlayerStatus + 2, enabled ? 0x20 : 0); }
    void progress(float value) {
        std::memcpy(bytes.data() + (Room::WorldCamera + 0x484 - 0x80000000u), &value, 4);
    }
    void poll(bool release = false) {
        const bool changed = room.Update(ram);
        check(changed == release, "unexpected room release count");
        if (changed) camera.Reset();
        camera.Policy(tabletop::CameraLock(tabletop::Hybrid), paper_dialogue::UsRom);
        camera.SetBattleScene(paper_dialogue::BattleScene(ram), paper_tabletop::BattleView);
    }
    void draw(const Matrix& live, const Matrix& expected, bool locked) {
        poll();
        for (int i = 0; i < 8; ++i) camera.Observe(live.data());
        same(camera::Multiply(camera.Correction(), live), expected, "incorrect world transform");
        camera.EndFrame([&](const Matrix& m){ return room.Accept(m); }, true);
        check(camera.Locked() == locked, "early or missing room lock");
        Matrix speech{};
        check(camera.DialogueView(speech), "missing dialogue pose");
        same(speech, expected, "dialogue detached from world");
    }
    void entry(int area, int map, int door, bool opening) {
        const int seed = (area*53 + map)*17 + door;
        const float yaw = seed * .013f;
        const auto end = view(yaw, .2f, 0, {float(map), 12, float(door)}, 320);
        const auto move = view(yaw+.15f, .1f, 0, {float(map+15), 9, float(door)}, 290);
        byte(Room::GameStatus + 0x87, area);
        byte(Room::GameStatus + 0x8d, map);
        byte(Room::GameStatus + 0x8f, door);
        script(true);
        progress(.5f);
        // Half of the entries jump straight to World, like loading a state.
        if (seed % 2) {
            mode(Room::ChangeMap);
            byte(Room::TransitionStage + 1, 1);
            poll();
            byte(Room::TransitionStage + 1, 4);
            poll(true);
            mode(Room::World);
            poll();
        } else {
            mode(Room::World);
            poll(true);
        }
        check(room.area == area && room.map == map && room.entry == door, "stale route IDs");
        check((room.phase == Room::Phase::Opening) == opening, "wrong opening exception");
        // Long still sequences must not trip a timeout before the final pan.
        progress(1);
        for (int i = 0; i < 3 + seed % 103; ++i) draw(move, move, false);
        script(false);
        progress(.75f);
        const int tail = seed % 23;
        for (int i = 0; i < tail; ++i) draw(move, move, false);
        progress(1);
        // A long free-camera move may settle on the first non-interpolating
        // sample. Shorter moves need three steady samples or 18 free ones.
        draw(end, end, !opening && tail + 1 >= 18);
        for (int i = 0; i < 6; ++i) { poll(); camera.EndFrame(); }
        draw(end, end, !opening && tail + 2 >= 18);
        draw(end, end, !opening);
        draw(move, opening ? move : end, !opening);
        Matrix current{}, anchor{};
        check(camera.InputFrame(current.data(), anchor.data()) != opening, "wrong steering lock");
        if (opening) return;
        same(current, move, "wrong live camera");
        same(anchor, end, "wrong input anchor");
        // Inject a battle context to check restoration independently of which
        // maps would actually support battles in gameplay.
        mode(paper_dialogue::BattleGameMode);
        byte(paper_dialogue::GameContext, 1);
        draw(move, paper_tabletop::BattleView, true);
        byte(paper_dialogue::GameContext, 0);
        mode(Room::World);
        draw(move, end, true);
    }
};

// Stage IDs vary the generated path. No level-specific camera data is loaded.
void mario(int seed, unsigned mode) {
    Tracker tracker;
    const float pitch = (seed % 11 - 5) * .08f;
    const float yaw = 3.05f + (seed % 7) * .01f;
    const auto initial = view(yaw, pitch, 0, {}, 280);
    tracker.Policy(mode, camera_lock::Sm64Us);
    tracker.ObserveDisplayListView(initial.data());
    tracker.EndFrame();
    for (int i = 1; i <= 36; ++i) {
        const Point target{float(i*3), float(i-seed), float(-2*i)};
        const float heading = yaw + .06f*i, distance = 240.f + i*seed;
        const auto live = view(heading, pitch+.6f*std::sin(i*.3f), .3f*std::cos(i*.2f), target, distance);
        Point eye{};
        for (int j = 0; j < 3; ++j) eye[j] = target[j] + live[4*j+2]*distance;
        tracker.Policy(mode, camera_lock::Sm64Us, false, {target, eye, true});
        tracker.ObserveDisplayListView(live.data());
        const auto expected = mode == camera_lock::FollowYaw ? view(heading, pitch, 0, target, distance)
                             : mode == 1 ? view(yaw, pitch, 0, eye, 0) : initial;
        same(camera::Multiply(tracker.Correction(), live), expected, "camera or focus drift");
        tracker.EndFrame();
        Matrix input{}, reference{};
        check(tracker.InputFrame(input.data(), reference.data()), "missing stage steering");
        same(input, live, "stale stage pose");
        same(reference, mode == camera_lock::FollowYaw ? expected : initial, "wrong steering reference");
    }
}

void interactive(int seed) {
    Tracker tracker;
    tracker.Policy(tabletop::Hybrid);
    const float yaw = seed * .2f;
    const auto first = view(yaw, .15f, 0, {}, 420);
    const auto next = view(yaw+1.5f, .25f, 0, {}, 420);
    auto frame = [&](const Matrix& live, const Matrix& expected, bool ready) {
        for (int n = 0; n < 12; ++n) {
            if (seed % 2) tracker.ObserveLens(live);
            else tracker.ObserveModel(live.data(), live.data(), false, false, true);
        }
        same(camera::Multiply(tracker.Correction(), live), expected, "bad Interactive correction");
        tracker.EndFrame();
        Matrix pose{}, ref{};
        check(tracker.InputFrame(pose.data(), ref.data()) == ready, "unexpected Interactive input");
        if (ready) same(ref, expected, "Interactive steering differs from view");
    };
    for (int i = 0; i < 4; ++i) frame(first, first, false);
    frame(first, first, true);
    frame(next, next, false); // One-frame effect must leave the anchor intact.
    frame(first, first, true);
    for (int i = 0; i < 5; ++i) frame(next, next, false);
    frame(view(yaw+1.6f, .18f, 0, {2, 1, 0}, 420), next, true);
}
} // namespace

int main() {
    std::string name;
    int id = 0, rooms = 0, stages = 0;
    Paper paper;
    try {
        while (std::cin >> name >> id) {
            if (name == "stage") {
                for (unsigned mode : {1u, 2u, unsigned(camera_lock::FollowYaw)}) mario(id, mode);
                interactive(id);
                ++stages;
            } else {
                int map, door;
                check(bool(std::cin >> map >> door), "incomplete route");
                paper.entry(id, map, door, name == "intro");
                ++rooms;
            }
        }
        check(rooms == 1272 && stages == 30, "incomplete manifest");
    } catch (const std::exception& e) {
        std::cerr << name << " (" << id << ") " << e.what() << '\n';
        return 1;
    }
    std::cout << "Synthetic CPU checks: " << rooms << " Paper Mario entrance IDs, "
              << stages << " SM64 path seeds (rotation, full, yaw) and "
              << stages << " generic Interactive cuts.\n";
}
