// objwmo_test — 6.59: a game object whose model is a building, end to end on the PC (stubbed libctru): the converter's OWMO entry
// (converter/tests/run_worldobj_tests.sh: gen_wmo_data.py's house as GameObjectDisplayInfo 4009) read by the streamer, its parts'
// models loaded, the object placed turned and moved, and the walker's queries against it:
//   floor  - inside the room the room's floor (z 0.2 in the house), under the eaves nothing of the room, far away nothing;
//   walls  - a walk from the middle of the room towards its wall stops in front of it (the turn applied both ways);
//   ceiling- the room's ceiling (z 6) over the feet;
//   scale  - the same at scale 2 (the floor 0.4 over the origin);
//   placed - nothing once the frame forgets the object.
//   objwmo_test <pack.w3dp>
#include "../source/objcoll.hpp"
#include "../source/world.h"
#include "w3d_format.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <thread>

void pcTestIoDelay(int, uint32_t, uint32_t) {}

static int g_fail = 0, g_checks = 0;
#define CHECK(c, ...) do { ++g_checks; if (!(c)) { ++g_fail; std::printf("FAIL %d: ", __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

int main(int argc, char** argv) {
    if (argc < 2) { std::puts("usage: objwmo_test <pack.w3dp>"); return 2; }
    PackIndex index;
    char err[160];
    if (!index.open(argv[1], err, sizeof err) || !streamerInit(&index, err, sizeof err)) { std::printf("init: %s\n", err); return 2; }
    const uint32_t did = 0x80000000u | 4009u;
    CHECK(streamerHasObjWmo(did) && !streamerHasDisplay(did), "the house object: OWMO, no CDSP");
    CHECK(!streamerHasObjWmo(0x80000000u | 4001u), "the elevator is no building");
    // far from every tile of the pack (no terrain, no tile collision): only the object answers
    const float P[3] = {-3000.0f, 2500.0f, 50.0f};
    const float yaw = 0.5236f;   // 30 degrees
    const ObjWmo* w = streamerObjWmo(did, P, 1000);
    CHECK(w && w->parts.size() == 3 && !w->collBlob.empty(), "parts %zu, collision %zu bytes", w ? w->parts.size() : 0,
          w ? w->collBlob.size() : 0);
    if (!w) { std::printf("OBJECT WMO: FAIL\n"); return 1; }
    CHECK(streamerObjWmo(did, P, 1100) == w, "cached");
    // the parts' models come in through the reader as any model
    float cam[3] = {P[0], P[1], P[2]};
    bool ready = false;
    for (int f = 0; f < 3000 && !ready; ++f) {
        streamerUpdate(cam, 300.0f, true);
        streamerUploadTextures();
        ready = true;
        for (const ObjWmoPart& p : w->parts) ready = ready && p.model->state == AssetState::Ready;
        streamerEndFrame();
        std::this_thread::sleep_for(std::chrono::microseconds(300));
    }
    CHECK(ready, "the parts' models loaded");
    const float c = cosf(yaw), s = sinf(yaw);
    auto world = [&](float lx, float ly, float sc, float out[2]) { out[0] = P[0] + (c * lx - s * ly) * sc; out[1] = P[1] + (s * lx + c * ly) * sc; };
    for (float sc : {1.0f, 2.0f}) {
        streamerObjWmoTick(2000);
        streamerObjWmoPlace(w, P, yaw, sc);
        float at[2], z = 0;
        bool onFloor = false;
        world(0, 0, sc, at);
        CHECK(streamerFloorHeight(at[0], at[1], P[2] + 1.0f * sc, &z, &onFloor) && std::fabs(z - (P[2] + 0.2f * sc)) < 0.02f * sc && onFloor,
              "scale %.0f: the room's floor %.3f (want %.3f)", sc, z, P[2] + 0.2f * sc);
        float ceil = 0;
        CHECK(streamerCeilingAbove(at[0], at[1], P[2] + 0.7f * sc, &ceil) && std::fabs(ceil - (P[2] + 6.0f * sc)) < 0.02f * sc,
              "scale %.0f: the room's ceiling %.3f", sc, ceil);
        float far[2];
        world(40, 40, sc, far);
        CHECK(!streamerFloorHeight(far[0], far[1], P[2] + 1.0f, &z), "scale %.0f: nothing far from the house", sc);
        // walk from the middle towards the wall at local y = -4 (the room box): stopped in front of it
        float to[2];
        world(0.5f, -7.0f, sc, to);
        float tx = to[0], ty = to[1];
        const bool hit = streamerCollideMove(at[0], at[1], P[2] + 0.2f * sc, &tx, &ty);
        const float lx = (c * (tx - P[0]) + s * (ty - P[1])) / sc, ly = (-s * (tx - P[0]) + c * (ty - P[1])) / sc;
        CHECK(hit && ly > -4.0f && ly < -3.3f && std::fabs(lx - 0.5f) < 0.3f, "scale %.0f: the wall stops the walk at local (%.2f, %.2f)", sc,
              lx, ly);
    }
    {   // 7.08: whose floor holds the feet (a ship's own floor boards the walker)
        const uint64_t ship = 0xF120000000000ABCull;
        streamerObjWmoTick(2500);
        streamerObjWmoPlace(w, P, yaw, 1.0f, ship);
        float at[2], z = 0;
        world(0, 0, 1, at);
        CHECK(streamerObjFloorOwner(at[0], at[1], P[2] + 0.2f) == ship, "standing on its floor: the owner");
        CHECK(streamerObjFloorOwner(at[0], at[1], P[2] + 3.0f) == 0, "3 yd above it (a jump): not standing on it");
        CHECK(streamerObjFloorOf(ship, at[0], at[1], P[2] + 3.0f, 12.0f, &z) && std::fabs(z - (P[2] + 0.2f)) < 0.02f, "in the air: its floor below");
        CHECK(!streamerObjFloorOf(ship + 1, at[0], at[1], P[2] + 0.2f, 12.0f, &z), "another object's floor is not it");
        float far[2];
        world(40, 40, 1, far);
        CHECK(streamerObjFloorOwner(far[0], far[1], P[2] + 0.2f) == 0, "far away: nobody's");
    }
    // the next frame without the object: nothing
    streamerObjWmoTick(3000);
    {
        float z = 0, at[2];
        world(0, 0, 1, at);
        CHECK(!streamerFloorHeight(at[0], at[1], P[2] + 1.0f, &z), "forgotten with the frame");
    }
    {   // an M2 game object's solid shape (the fence, GameObjectDisplayInfo 4012): a walk across it stops
        const uint32_t sid = W3D_OBJSHAPE_ID | 4012u;
        CHECK(streamerHasObjWmo(sid) && streamerHasDisplay(0x80000000u | 4012u), "the fence: a solid shape and a display");
        const ObjWmo* f = streamerObjWmo(sid, P, 3100);
        CHECK(f && f->parts.empty() && !f->collBlob.empty(), "the fence's shape loads, with no parts");
        for (float a : {0.0f, 1.5708f, 0.7f}) {
            streamerObjWmoTick(3200);
            streamerObjWmoPlace(f, P, a, 1.0f);
            const float ca = cosf(a), sa = sinf(a);
            float fx = P[0] + sa * 3.0f, fy = P[1] - ca * 3.0f;   // local (0, -3)
            float tx = P[0] - sa * 3.0f, ty = P[1] + ca * 3.0f;   // local (0, 3)
            const bool hit = streamerCollideMove(fx, fy, P[2], &tx, &ty);
            const float ly = -sa * (tx - P[0]) + ca * (ty - P[1]);
            CHECK(hit && ly < -0.1f && ly > -0.8f, "fence turned %.2f: the walk stops at local y %.2f", a, ly);
        }
        streamerObjWmoTick(3300);   // not placed (an open door): the same walk goes through
        float tx = P[0], ty = P[1] + 3.0f;
        CHECK(!streamerCollideMove(P[0], P[1] - 3.0f, P[2], &tx, &ty), "not placed: nothing stops the walk");
    }
    {   // a leaning face too flat to be a wall (45 degrees, rising along +x from the ground): from under it the walker is
        // stopped before going in, and slides along it; from the foot it is a ramp to walk up
        const float q[18] = {0, -4, 0,  6, -4, 6,  6, 4, 6,   0, -4, 0,  6, 4, 6,  0, 4, 0};
        for (bool model : {true, false}) {
            std::vector<uint8_t> blob;
            CHECK(objcoll::build(q, 2, blob, model), "the leaning face builds");
            objcoll::Placed pl{};
            pl.coll = blob.data();
            pl.scale = 1.0f;
            pl.radius = 12.0f;
            float x = 5.0f, y = 0.0f;
            for (int i = 0; i < 60; ++i) {   // walking -x, under the face
                float tx = x - 0.2f, ty = y;
                objcoll::collideMove(pl, x, y, 0.0f, 0.35f, &tx, &ty);
                x = tx; y = ty;
            }
            CHECK(model ? x > 1.9f && x < 2.3f : x < 0.0f, "model %d: under the leaning face the walk ends at x %.2f", (int)model, x);
            float z = 0;
            x = -1.0f;
            for (int i = 0; i < 25; ++i) {   // walking +x, up it
                float tx = x + 0.2f, ty = 0, fz;
                objcoll::collideMove(pl, x, 0.0f, z, 0.35f, &tx, &ty);
                x = tx;
                if (objcoll::floorAt(pl, x, 0.0f, z, 1.5f, &fz)) z = fz;
            }
            CHECK(x > 3.9f && std::fabs(z - x) < 0.3f, "model %d: up the face to x %.2f z %.2f", (int)model, x, z);
        }
    }
    CHECK(objcoll::shapeIsSolid(0, 1) && !objcoll::shapeIsSolid(0, 0) && !objcoll::shapeIsSolid(0, 2), "a door: solid only closed");
    CHECK(objcoll::shapeIsSolid(10, 0) && objcoll::shapeIsSolid(3, 1) && !objcoll::shapeIsSolid(7, 1) && !objcoll::shapeIsSolid(11, 1),
          "crystals and chests solid; chairs and lifts not");
    // let go after 30 s unused
    streamerObjWmoTick(40000);
    for (int f = 0; f < 10; ++f) { streamerUpdate(cam, 300.0f, true); streamerEndFrame(); }
    streamerShutdown();
    std::printf("OBJECT WMO: %d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
