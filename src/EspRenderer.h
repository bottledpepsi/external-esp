// EspRenderer.h - draws the ESP (boxes / skeletons / tracers / labels / health / items) and the minimap.
// Port of the drawing half of EspOverlay.cs; the projection comes from Camera.h instead of GL matrices.
#pragma once
#include "Camera.h"
#include "EspConfig.h"
#include "Canvas.h"
#include "ItemFilter.h"
#include "LabelLayout.h"
#include "PerfStats.h"
#include "Types.h"
#include <array>
#include <vector>

class EspRenderer
{
public:
    void DrawWorld(Canvas& g, const Settings& s, const Camera& cam, const WorldSnapshot& snap);
    // What the radar shows besides the players: the entities (when shown) and where the local player died (when there is a marker).
    struct MinimapExtras
    {
        const std::vector<EntityState>* entities = nullptr;
        bool hasDeath = false;
        Vec3 death;
    };
    void DrawMinimap(Canvas& g, const Settings& s, const Camera& cam, const WorldSnapshot& snap, int winW, int winH, const MinimapExtras& extra);
    void DrawMinimap(Canvas& g, const Settings& s, const Camera& cam, const WorldSnapshot& snap, int winW, int winH) { DrawMinimap(g, s, cam, snap, winW, winH, MinimapExtras()); }
    // The death marker in the world: a red diamond over the spot with "Death  87m" (clamped to the screen edge when it is off to the side).
    void DrawDeathMarker(Canvas& g, const Settings& s, const Camera& cam, const Vec3& where, int winW, int winH);
    // The "Both" view: the agent's samples exactly as they arrived, as thin magenta outlines (players) and small squares (items), drawn under
    // the normal picture. No labels, tracers or health. `cam` belongs to the same raw snapshot (CameraFromSnapshot).
    // The entity whose box centre is nearest the middle of the screen, within `maxPx` pixels, drawn on this frame's terms (in front of the camera, inside
    // the entity distance, its category shown). Null when nothing qualifies. What the inspector selects.
    const EntityState* PickNearestCrosshair(const Settings& s, const Camera& cam, const std::vector<EntityState>& list, float maxPx = 220.f) const;
    // The inspector's panel (right edge, below the radar) and a bright frame round the inspected entity. `title`: what is inspected; `rows` null while the
    // agent has not answered yet (`note` says what is awaited).
    struct InspectView
    {
        std::string title, note;
        const std::vector<InspectRow>* rows = nullptr;
        const EntityState* entity = nullptr; // framed in the world when set
    };
    void DrawInspector(Canvas& g, const Settings& s, const Camera& cam, int winW, int winH, const InspectView& v);
    void DrawGhosts(Canvas& g, const Settings& s, const Camera& cam, const WorldSnapshot& raw);
    // Mobs, projectiles and experience orbs (wire v6): a box per entity in its category's color, a health bar for living ones, a name and distance
    // for mobs (through the same declutter pass as the players'). Call after DrawWorld() with the entities to show - the tracker's predictions, or the
    // raw list. Nothing is drawn unless Settings::showEntities is on.
    void DrawEntities(Canvas& g, const Settings& s, const Camera& cam, const std::vector<EntityState>& list);
    int EntitiesShown() const { return entShown_; } // of the last DrawEntities(): drawn
    int EntitiesSeen() const { return entSeen_; } // ... and in the list
    int EntityKindShown(int kind) const { return kind < 0 || kind >= kEntityKindCount ? 0 : entKindShown_[kind]; }
    // The performance graphs (bottom-left): frame time and data age as 240-frame line graphs with their summary text, and the jitter line.
    // A replay's progress bar at the bottom: elapsed / total time, speed, a mark for every bookmark. `marks` are 0..1 positions along the bar.
    struct ReplayBar
    {
        double elapsedSec = 0, totalSec = 0, speed = 1;
        bool paused = false;
        const float* marks = nullptr;
        int nMarks = 0;
    };
    void DrawReplayBar(Canvas& g, int winW, int winH, const ReplayBar& bar);
    // With `s` the entity histogram uses the category colors; without it (or with the entity display off) the histogram is left out.
    void DrawPerfPanel(Canvas& g, int winH, const perf::PerfHistory& h, const Settings* s = nullptr);
    // Where the nearest player's box centre is on the screen, for the jitter meter (the golden tests' "player" probe: in front by 1.5 m or more,
    // inside the viewport plus 10 %). False when no player qualifies.
    bool ProbeNearestPlayer(const Settings& s, const Camera& cam, const WorldSnapshot& snap, double& x, double& y) const;
    // Labels of the last DrawWorld() that found no free place (declutter on) - for the status text and the tests.
    int LabelsDropped() const { return placer_.Dropped(); }
    // Items of the last DrawWorld(): how many were drawn and how many the junk / tier / name filters hid (the HUD shows both).
    int ItemsShown() const { return itemsShown_; }
    int ItemsFiltered() const { return itemsFiltered_; }

private:
    void DrawGraph(Canvas& g, float x, float y, float w, float h, const perf::Ring<perf::PerfHistory::kN>& r, const std::string& caption, const char* unit = "ms");
    // `fixed` = a category color (entities); null = the players' own colors (friend / near-red to far-green / white).
    // A line from the screen origin (bottom / center / top) to `target`, clamped to the screen edge when it is off to the side. `fixed`: a category
    // color (entities); null = the players' own colors (friend / near-red to far-green / white). Nothing beyond the tracer distance.
    void DrawTracer(Canvas& g, const Settings& s, const Camera& cam, const Vec3& target, float dist, bool isFriend, const Col* fixed = nullptr);
    void DrawPlayer(Canvas& g, const Settings& s, const Camera& cam, const PlayerState& p, float dist, bool isFriend);
    void DrawSkeleton(Canvas& g, const Settings& s, const Camera& cam, const PlayerState& p, float dist, bool isFriend);
    void DrawItem(Canvas& g, const Settings& s, const Camera& cam, const ItemState& it, float dist);
    // A player's name/distance are not drawn where the box is drawn: the box code queues them and FlushLabels() draws them once every box is
    // down, nearest first, so that a far label gives way to a near one (LabelLayout.h).
    struct LabelReq
    {
        const PlayerState* p;
        float dist, cx, top, bottom;
        bool isFriend;
    };
    void QueueLabels(const PlayerState& p, float dist, bool isFriend, float cx, float top, float bottom);
    void FlushLabels(Canvas& g, const Settings& s);
    void DrawLabels(Canvas& g, const Settings& s, const LabelReq& r);

    struct Seen // a player in range this frame, for DrawWorld()'s far-to-near order
    {
        const PlayerState* p;
        float dist;
        bool fr;
    };
    std::vector<Seen> drawList_;

    labels::Placer placer_;
    std::array<LabelReq, labels::Placer::kCapacity / 2> reqs_{}; // the queue is filled far -> near, like the boxes
    int nReq_ = 0;

    struct EntReq
    {
        const EntityState* e;
        float dist, cx, top, bottom;
    };
    std::array<EntReq, 128> entReq_{};
    int entShown_ = 0, entSeen_ = 0;
    int entKindShown_[kEntityKindCount] = {};

    itemfilter::Rules itemRules_; // ItemFilterList, parsed again only when the text changes
    std::string itemRulesSrc_;
    int itemsShown_ = 0, itemsFiltered_ = 0;
};
