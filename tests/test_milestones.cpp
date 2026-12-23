// The play milestones the browser game announces: each one once, in order, at
// the step the autopilot's game first reaches it.
#include <cstdio>
#include <string>
#include <vector>

#include "sim/autopilot.h"
#include "sim/milestones.h"

using namespace gl;

static int failures = 0;
#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            ++failures;                                                      \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
        }                                                                    \
    } while (0)

int main() {
    World w = start(0);
    Milestones milestones;
    CHECK(milestonesReached(w) == 0);
    std::vector<std::string> said;
    std::vector<World> at;
    const auto announce = [&](const char* id) {
        said.push_back(id);
        at.push_back(w);
        std::printf("%s on level %d at %.0f s\n", id, w.level + 1, static_cast<double>(w.time));
    };
    const int count = static_cast<int>(levels().size());
    for (int level = 0; level < count; ++level) {
        if (level) w = start(level, &w.events);
        milestones.watch(milestonesReached(w), announce);
        for (int i = 0; i < 1200 * 60 && !levelDone(w); ++i) {
            step(w, autopilot(w));
            milestones.watch(milestonesReached(w), announce);
        }
        CHECK(levelDone(w));
    }
    const std::vector<std::string> all(std::begin(kMilestoneIds), std::end(kMilestoneIds));
    CHECK(said == all);
    if (said == all) {
        // Each at its own moment, and not before.
        CHECK(at[0].level == 0 && at[0].events.joined >= 1 && at[0].events.home == 0);
        CHECK(at[1].level == 0 && at[1].events.home == 1);
        CHECK(at[2].level == 1 && at[2].time == 0);
        CHECK(at[3].level == 3 && at[3].time == 0);
        CHECK(at[4].level == count - 1 && levelDone(at[4]));
    }
    // A new game in the same sitting says nothing twice.
    milestones.watch(milestonesReached(start(0)), announce);
    milestones.watch(milestonesReached(w), announce);
    CHECK(said.size() == all.size());
    return failures == 0 ? 0 : 1;
}
